/*
 * ********************************************************************************
 * This file is part of the LibreCAD project, a 2D CAD program
 *
 * Copyright (C) 2026 LibreCAD.org
 * Copyright (C) 2026 sand1024
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 * ********************************************************************************
 */

#ifndef LC_ACTIONDESCRIPTOR_H
#define LC_ACTIONDESCRIPTOR_H

#include <QList>
#include <QMap>
#include <QString>
#include <QCoreApplication>
#include <functional>
#include <initializer_list>
#include <utility>

#include "lc_action_help.h"
#include "rs.h"

class RS_ActionInterface;
class LC_ActionContext;
class QAction;
class QC_ApplicationWindow;

#include "lc_msg_text.h"


struct actions {
    Q_DECLARE_TR_FUNCTIONS(actions)
};

/*
 * Documentation text and its placeholders are provider-neutral (see
 * lc_docs_text.h): an action descriptor, a tool-window descriptor and a
 * structured manual page all describe their prose with the same types. These
 * aliases keep every action-descriptor call site and the JSON writer unchanged --
 * `Msg{tr("Hold %1."), {{Msg::Key, tr("Shift")}}}` still names the action
 * spellings -- while the implementation lives in the shared header.
 *
 * The placeholder vocabulary itself (key, action, prompt, command, uiElement,
 * option, choice) is documented in lc_docs_text.h and in
 * docs/actions/PROMPT_action_docs_pipeline.md, sections 7.1.1 and 7.3.
 */
using LC_ActionDescriptorPlaceholderType = LC_CompoundStringPlaceholderType;
using LC_ActionDescriptorPlaceholder = LC_CompoundStringPlaceholder;

inline QString lcActionDescriptorPlaceholderTypeToString(LC_ActionDescriptorPlaceholderType type) {
    return lcDocsPlaceholderTypeToString(type);
}

/*
 * Collects the %N indices of a format string, in order of appearance, and
 * reports every violation of the %1..%99 contract to \a errors (optional).
 */
inline QList<int> lcActionDescriptorTokens(const QString &text, QStringList *errors = nullptr) {
    return lcDocsTokens(text, errors);
}

struct LC_ActionDescriptorUi {
    QString displayName;
    QString uiName;
    QString icon;
    QString description;

    LC_ActionDescriptorUi() = default;

    LC_ActionDescriptorUi(const QString& displayName, const QString& icon, const QString& description)
        : displayName(displayName), icon(icon), description(description) {}

    LC_ActionDescriptorUi(const QString& displayName, const QString& uiName, const QString& icon, const QString& description)
        : displayName(displayName), uiName(uiName), icon(icon), description(description) {}

    bool isEmpty() const {
        return displayName.isEmpty() && uiName.isEmpty()
            && icon.isEmpty() && description.isEmpty();
    }
};

using Msg = LC_CompoundString;

class LC_CommandTrigger {
public:
    constexpr LC_CommandTrigger() = default;
    constexpr LC_CommandTrigger(const char* t, const char* d = nullptr)
        : m_text(t), m_disambiguation(d) {
    }
    bool isEmpty() const {
        return m_text == nullptr || *m_text == '\0';
    }
    const char* text() const {return m_text;}
    const char* disambiguation() const {return m_disambiguation;}
private:
    const char* m_text{nullptr};
    const char* m_disambiguation{nullptr};
};

class LC_CommandItem {
public:
    LC_CommandItem(const LC_CommandTrigger& primary, const LC_CommandTrigger& keycode, const std::vector<LC_CommandTrigger>& aliases)
        : m_primary(primary), m_keycode(keycode), m_aliases(aliases) {}

    // fixme - remove later
    LC_CommandItem(RS2::ActionType actionType, const LC_CommandTrigger& primary, const LC_CommandTrigger& keycode, const std::vector<LC_CommandTrigger>& aliases)
        : m_actionType(actionType), m_primary(primary), m_keycode(keycode), m_aliases(aliases) {}

    LC_CommandItem() = default;

    RS2::ActionType actionType() const {
        return m_actionType;
    }

    const LC_CommandTrigger& primary() const {
        return m_primary;
    }

    const LC_CommandTrigger& keycode() const {
        return m_keycode;
    }

    const std::vector<LC_CommandTrigger>& aliases() const {
        return m_aliases;
    }

private:
    RS2::ActionType m_actionType{RS2::ActionNone};
    LC_CommandTrigger m_primary{};
    LC_CommandTrigger m_keycode{};
    std::vector<LC_CommandTrigger> m_aliases{};

    friend class LC_ToolActionDescriptor;
};

struct LC_KeywordItem {
    LC_CommandTrigger primary{};
    std::vector<LC_CommandTrigger> aliases{};
};


enum LC_ActionCapabilityFlag {
    ActionShortcutNonEditable                 = 1,
    ActionProhibitedInMainMenu                = 2,
    ActionProhibitedInContextMenu             = 4,
    ActionExcludedFromRecentMenu              = 8,
    ActionProhibitedInToolbar                 = 16,
    ActionCheckable                           = 32,
    ActionInvocableViaCommandLine             = 64,
    // The entry keeps a state the user sets: the QAction is wired to `toggled` instead of
    // `triggered`, so the menu item shows a check mark. Only the main-window rows carry it,
    // taken from the `useToggled` argument of their creation call
    ActionToggled                             = 128,
    // Opt-in flag: the action stays enabled while a print preview is active. Actions whose
    // descriptor does not carry it are added to the print-preview disable list by the factory.
    ActionAvailableInPrintPreview             = 256,
    // Opt-in flag: the action keeps its descriptor but is left out of the generated help pages,
    // group listings and help search index.
    ActionNotVisibleInHelp                    = 512,
};

Q_DECLARE_FLAGS(LC_ActionCapabilities, LC_ActionCapabilityFlag)
Q_DECLARE_OPERATORS_FOR_FLAGS(LC_ActionCapabilities)

class LC_ActionDescriptor {
public:
    LC_ActionDescriptor(const QString &id)
        : m_id(id) {}

    LC_ActionDescriptor(const QString& group, const QString& id,
                        LC_ActionCapabilities capabilities = LC_ActionCapabilities()) : m_id(id), m_group(group), m_actionCapabilities(capabilities) {}

    LC_ActionDescriptor(const LC_ActionDescriptor &) = delete;
    LC_ActionDescriptor &operator=(const LC_ActionDescriptor &) = delete;

    virtual ~LC_ActionDescriptor() = default;

    LC_ActionDescriptor &ui(const QString& displayName, const QString& icon, const QString& description) {
        m_ui.displayName = displayName;
        m_ui.icon = icon;
        m_ui.description = description;
        return *this;
    }

    LC_ActionDescriptor &about(const LC_ActionDescriptorAbout &value) {
        m_help.setAbout(value);
        return *this;
    }
    LC_ActionDescriptor &results(const LC_ActionDescriptorResults &value) {
        m_help.setResults(value);
        return *this;
    }

    // "howToUse" entries.
    LC_ActionDescriptor &howTo(const LC_NamedDescription &step) {
        m_help.howTo(step);
        return *this;
    }
    LC_ActionDescriptor &howTo(const QString &name, const QString &description) {
        m_help.howTo(name, description);
        return *this;
    }
    LC_ActionDescriptor &howTo(std::initializer_list<LC_NamedDescription> steps) {
        m_help.howTo(steps);
        return *this;
    }

    // Status nodes.
    LC_ActionDescriptor &status(const LC_ActionDescriptorStatus &status) {
        m_help.status(status);
        return *this;
    }
    LC_ActionDescriptor &statuses(std::initializer_list<LC_ActionDescriptorStatus> statuses) {
        m_help.statuses(statuses);
        return *this;
    }

    // Command nodes.
    LC_ActionDescriptor &command(const LC_ActionDescriptorCommand &command) {
        m_help.command(command);
        return *this;
    }
    LC_ActionDescriptor &command(const QString &keyword, const QString &state,
                                 const QString &availableWhen, const QString &description) {
        m_help.command(keyword, state, availableWhen, description);
        return *this;
    }

    LC_ActionDescriptor &commands(std::initializer_list<LC_ActionDescriptorCommand> commands) {
        m_help.commands(commands);
        return *this;
    }
    // Option nodes.
    LC_ActionDescriptor &option(const LC_ActionDescriptorOption &option) {
        m_help.option(option);
        return *this;
    }
    LC_ActionDescriptor &option(const QString &label, LC_ActionDescriptorOptionType type,
                                const QString &description) {
        m_help.option(LC_ActionDescriptorOption{label, type, description});
        return *this;
    }
    LC_ActionDescriptor &option(const QString &label, LC_ActionDescriptorOptionType type,
                                const QStringList &choices,
                                const LC_CompoundString &description) {
        m_help.option(LC_ActionDescriptorOption{label, type, choices, description});
        return *this;
    }
    LC_ActionDescriptor &options(std::initializer_list<LC_ActionDescriptorOption> options) {
        m_help.options(options);
        return *this;
    }

    // Tip strings.
    LC_ActionDescriptor &tip(const LC_CompoundString &tip) {
        m_help.tip(tip);
        return *this;
    }
    LC_ActionDescriptor &tips(std::initializer_list<LC_CompoundString> tips) {
        m_help.tips(tips);
        return *this;
    }

    /*
     * Identity and behaviour, all of it serialized by LC_ActionDescriptorJsonWriter:
     *
     * - `group` is the only value the generator copies from
     *   LC_ActionFactory::fillActionContainer() rather than from the document, and the
     *   base constructor records it, so a descriptor normally never calls this setter;
     * - `relatedActions` is the ranked list the document carries, written by
     *   tools/migrate_docs_schema.py --add-relationships, never typed into C++.
     */
    LC_ActionDescriptor &group(const QString &group) {
        m_group = group;
        return *this;
    }

    /*
     * The ids of the actions a reader is likely to want next, strongest first. The
     * order is data, not sorting convenience: a consumer shows the head, so a
     * reordered list means something different. An empty list is a valid record - the
     * action simply has no neighbour worth offering - and never "not filled in".
     */
    LC_ActionDescriptor &relatedActions(const QStringList &ids) {
        m_help.relatedActions(ids);
        return *this;
    }
    LC_ActionDescriptor &relatedActions(std::initializer_list<QString> ids) {
        m_help.relatedActions(ids);
        return *this;
    }
    // Appends one id to the ranking; use relatedActions() to replace the whole list.
    LC_ActionDescriptor &related(const QString &id) {
        m_help.related(id);
        return *this;
    }


    const QString &id() const { return m_id; }

    QString getIcon() const {return m_ui.icon;}
    QString getDisplayName() const {return m_ui.displayName;}
    QString getGroup() const { return m_group; }
    QString getDescription() const {return m_ui.description;}

    const LC_ActionDescriptorUi &ui() const { return m_ui; }

    const LC_ActionDescriptorAbout &about() const { return m_help.getAbout(); }
    const LC_ActionDescriptorResults &results() const { return m_help.getResults(); }
    const QList<LC_NamedDescription> &howTo() const { return m_help.getHowToUse(); }
    const QList<LC_ActionDescriptorStatus> &statuses() const { return m_help.getStatuses(); }
    const QList<LC_ActionDescriptorCommand> &commands() const { return m_help.getCommands(); }
    const QList<LC_ActionDescriptorOption> &options() const { return m_help.getOptions(); }
    const QList<LC_CompoundString> &tips() const { return m_help.getTips(); }
    const QStringList &relatedActions() const { return m_help.getRelatedActions(); }

    void setHelp(const LC_ActionDescriptorHelp& help) {
        m_help = help;
    }

    void clearHelp() {
        m_help = LC_ActionDescriptorHelp{};
    }

    bool isHelpInitialized() const {
        return m_help.isInitialized();
    }

    /*
     * Every placeholder-contract violation of this descriptor, prefixed with the
     * field it was found in, plus the structural faults of `related_actions`; empty
     * when the descriptor is valid on its own.
     */
    QStringList validate() const {
        return m_help.validate(m_id);
    }

    /*
     * What the QAction created for this type is allowed to do: the LC_ActionCapabilityFlag
     * set the documents record as `capabilities` (5.12), serialized by
     * LC_ActionDescriptorJsonWriter. The set is the only home of ActionCheckable: the
     * generator derives it from the factory and records it here, so a reader asking
     * whether the action can be checked tests that flag. ActionToggled is its companion
     * for the entries wired to `toggled` instead of `triggered`, where the check mark is a
     * state the user sets and keeps.
     */
    LC_ActionDescriptor &capabilities(LC_ActionCapabilities capabilities) {
        m_actionCapabilities = capabilities;
        return *this;
    }
    LC_ActionCapabilities capabilities() const { return m_actionCapabilities; }

    /*
     * The wiring a family cannot express with a handler: the QAction is created, its
     * capabilities are applied and its handler is connected by LC_ActionFactory, and then
     * this hook runs once with the window the set is built for, the action itself and the
     * complete action map. It covers three cases the older factory code spelled by name:
     * an entry whose checked state mirrors a setting or a window signal, an entry that
     * drives a sibling entry, and a data model entry that carries properties of its own.
     * `window` may be nullptr when the set is built without one; the hook then has to do
     * nothing that needs it.
     *
     * Setting a hook twice keeps both: the one added first runs first, so a family can
     * attach the wiring of a row in the place that reads best and add the one that needs
     * a sibling entry afterwards.
     */
    using ActionSetup = std::function<void(QC_ApplicationWindow* window, QAction* action,
                                           const QMap<QString, QAction*>& actions)>;

    LC_ActionDescriptor &actionSetup(ActionSetup setup) {
        if (!setup) {
            return *this;
        }
        if (m_actionSetup) {
            ActionSetup first = std::move(m_actionSetup);
            m_actionSetup = [first = std::move(first), setup = std::move(setup)](
                                QC_ApplicationWindow* window, QAction* action,
                                const QMap<QString, QAction*>& actions) {
                first(window, action, actions);
                setup(window, action, actions);
            };
        }
        else {
            m_actionSetup = std::move(setup);
        }
        return *this;
    }
    const ActionSetup &actionSetup() const { return m_actionSetup; }

    virtual bool isToolDescriptor() const {return false;}

    virtual RS2::ActionType actionType() const {return RS2::ActionNone;}

private:
    QString m_id;
    LC_ActionDescriptorHelp m_help;
    LC_CommandItem m_defaultCommands;
    LC_ActionCapabilities m_actionCapabilities;
    QString m_group;
    LC_ActionDescriptorUi m_ui;
    ActionSetup m_actionSetup;
};

class LC_ToolActionDescriptor: public LC_ActionDescriptor {
public:
    using ActionFactory = std::function<RS_ActionInterface*(LC_ActionContext*, void*)>;

    LC_ToolActionDescriptor(const QString &id, RS2::ActionType actionType = RS2::ActionNone)
        : LC_ActionDescriptor(id),
          m_actionType(actionType) {}



    LC_ToolActionDescriptor(const QString& group, const QString& id, RS2::ActionType actionType,
                            LC_ActionCapabilities capabilities = LC_ActionCapabilities()) :
        LC_ActionDescriptor(group, id, capabilities), m_actionType(actionType) {}


    LC_ToolActionDescriptor(const LC_ToolActionDescriptor &) = delete;
    LC_ToolActionDescriptor &operator=(const LC_ToolActionDescriptor &) = delete;

    ~LC_ToolActionDescriptor() override = default;

    RS2::ActionType actionType() const override { return m_actionType; }

    /*
     * Creates the action described by this descriptor. Virtual dispatch: the
     * subclass installed by build*() decides what is constructed, so a breakpoint
     * lands in that override and the object shown by the debugger is the real
     * descriptor type.
     */
    RS_ActionInterface* createActionInstance(LC_ActionContext* ctx, void* data = nullptr) const {
        if (m_factory != nullptr) {
            return m_factory(ctx, data);
        }
        return doCreateActionInstance(ctx, data);
    }

    /*
     * The command-line spellings of this type: the keyword typed to start it, the short
     * keycode, and the accepted aliases. The records are the ones
     * LC_ActionFactory::fillActionContainer() registers - a type absent from
     * lc_default_command_aliases.h keeps an empty item and is not invocable from the
     * command line. Empty is a valid record, never "not filled in".
     */
    LC_ActionDescriptor &defaultCommands(const LC_CommandTrigger &primary,
                                         const LC_CommandTrigger &keycode,
                                         const std::initializer_list<LC_CommandTrigger> &aliases) {
        m_defaultCommands.m_actionType = m_actionType;
        m_defaultCommands.m_primary = primary;
        m_defaultCommands.m_keycode = keycode;
        m_defaultCommands.m_aliases = aliases;
        return *this;
    }
    const LC_CommandItem &defaultCommands() const { return m_defaultCommands; }
    bool isToolDescriptor() const override {return true;}
    LC_ToolActionDescriptor& factory(ActionFactory fn) {
        m_factory = std::move(fn);
        return *this;
    }
protected:
    /*
     * The single instance-factory extension point. A descriptor whose builder knows
     * no action class keeps this default, and instantiate() then returns nullptr.
     */
    virtual RS_ActionInterface *doCreateActionInstance(LC_ActionContext *, void *) const {
        return nullptr;
    }
    RS2::ActionType m_actionType = RS2::ActionNone;
private:
    LC_CommandItem m_defaultCommands;
    ActionFactory m_factory;
};

class LC_ApplicationActionDescriptor: public LC_ActionDescriptor {
  public:
    /*
     * What the QAction created for this descriptor does. The handler receives the checked
     * state carried by the signal that fired - toggled or triggered, chosen from the
     * ActionToggled capability exactly as createAction_MW applied useToggled - and it is
     * connected with the application window as the context object, so the connection ends
     * with the window. A descriptor is built before any window exists, which is why the
     * window is handed to the handler when it runs rather than captured by it.
     */
    using ApplicationHandler = std::function<void(QC_ApplicationWindow*, bool checked)>;

    /*
     * A handler that depends on no window at all: it takes only the signal's checked state
     * and is connected with the action itself as the context object, so the connection ends
     * with the action. Since no window is passed, such a handler cannot reach one.
     */
    using StandaloneHandler = std::function<void(bool checked)>;

    explicit LC_ApplicationActionDescriptor(const QString& id)
        : LC_ActionDescriptor(id) {}

    LC_ApplicationActionDescriptor(const QString& group, const QString& id, const LC_ActionCapabilities& capabilities = LC_ActionCapabilities())
        : LC_ActionDescriptor(group, id, capabilities) {}

    LC_ApplicationActionDescriptor(const LC_ApplicationActionDescriptor &) = delete;
    LC_ApplicationActionDescriptor &operator=(const LC_ApplicationActionDescriptor &) = delete;

    ~LC_ApplicationActionDescriptor() override = default;

    // An action has exactly one handler: setting either variant clears the other.
    LC_ApplicationActionDescriptor &applicationHandler(ApplicationHandler handler) {
        m_applicationHandler = std::move(handler);
        m_standaloneHandler = {};
        return *this;
    }

    LC_ApplicationActionDescriptor &standaloneHandler(StandaloneHandler handler) {
        m_standaloneHandler = std::move(handler);
        m_applicationHandler = {};
        return *this;
    }

    const ApplicationHandler &applicationHandler() const { return m_applicationHandler; }
    const StandaloneHandler &standaloneHandler() const { return m_standaloneHandler; }

  private:
    ApplicationHandler m_applicationHandler;
    StandaloneHandler m_standaloneHandler;
};

#endif
