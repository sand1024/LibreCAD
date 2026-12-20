/*******************************************************************************
 *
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
 ******************************************************************************/

#ifndef LC_ACTION_HELP_H
#define LC_ACTION_HELP_H
#include <QStringList>

#include "lc_msg_text.h"

struct LC_ActionDescriptorAbout {
    LC_CompoundString goal;
    LC_CompoundString usedFor;
    LC_CompoundString results;
};

/*
 * Plain data holders matching the JSON action-descriptor schema
 * (docs/actions/**\/*.json). Field order matches the JSON field order, so a
 * descriptor can be assembled with braced initializers, e.g.:
 *
 *     LC_ActionDescriptorUi{tr("Snake"), tr("Snake"), ":/icons/line_rel.lci", tr("Draws ...")}
 *
 * These types carry no serialization logic (see LC_ActionDescriptorJsonWriter)
 * and are not QObjects; translatable strings are wrapped in tr() at the call
 * site and stored here as plain QStrings. Identifiers (ids, rtti, command
 * keywords, icon paths, default values) stay untranslated.
 */
enum class LC_ActionDescriptorOptionType {
    Text,    // fallback for unknown / future types
    Boolean,
    Integer,
    Double,
    Choice,
    Point,
    Button,
};

using Opt = LC_ActionDescriptorOptionType;

inline QString lcActionDescriptorOptionTypeToString(LC_ActionDescriptorOptionType type) {
    switch (type) {
        case LC_ActionDescriptorOptionType::Boolean:
            return QStringLiteral("boolean");
        case LC_ActionDescriptorOptionType::Integer:
            return QStringLiteral("integer");
        case LC_ActionDescriptorOptionType::Double:
            return QStringLiteral("double");
        case LC_ActionDescriptorOptionType::Choice:
            return QStringLiteral("choice");
        case LC_ActionDescriptorOptionType::Point:
            return QStringLiteral("point");
        case LC_ActionDescriptorOptionType::Button:
            return QStringLiteral("button");
        case LC_ActionDescriptorOptionType::Text:
        default:
            return QStringLiteral("text");
    }
}

/*
 * One state of an action. The four fields that the schema has always carried come
 * first, in their original order, so existing aggregate initializers keep their
 * meaning:
 *
 *     {tr("First point"), tr("waits for ..."), tr("you see ..."), {tr("do this")}}
 *
 * statusDescription -- what the state means for the user, as opposed to whatYouSee
 * (what changes on screen) -- is appended last for the same reason: adding it at
 * its JSON position would silently shift every existing initializer by one field.
 * The JSON writer emits by name, so file order here does not matter.
 */
struct LC_ActionDescriptorStatus {
    QString status;
    LC_CompoundString programWaitsFor;
    LC_CompoundString whatYouSee;
    LC_CompoundStringsList whatYouCanDo;
    LC_CompoundString statusDescription;
};

struct LC_ActionDescriptorCommand {
    QString command;   // command-line keyword, not translated
    QString state;
    LC_CompoundString availableWhen;
    LC_CompoundString description;
};

struct LC_ActionDescriptorResults {
    LC_CompoundString description;
    LC_CompoundString feedback;
};

/*
 * Uses explicit initializing constructors (rather than a pure aggregate) so that
 * an argument cannot silently shift into the wrong field: field order is
 * {label, type, choices, description}. `choices` belongs to Choice controls only
 * and is always passed through the dedicated 4-arg constructor.
 *
 * There is no `default` field: the value a control starts with is prose, so it
 * belongs in `description` (see docs/actions/prompt_options_single_action.md).
 */
struct LC_ActionDescriptorOption {
    QString label;
    LC_ActionDescriptorOptionType type = LC_ActionDescriptorOptionType::Text;
    QStringList choices;
    LC_CompoundString description;

    LC_ActionDescriptorOption() = default;
    LC_ActionDescriptorOption(const QString &label, LC_ActionDescriptorOptionType type,
                              const LC_CompoundString &description)
        : label(label), type(type), description(description) {}
    LC_ActionDescriptorOption(const QString &label, LC_ActionDescriptorOptionType type,
                              const QStringList &choices,
                              const LC_CompoundString &description)
        : label(label), type(type), choices(choices), description(description) {}
};



class LC_ActionDescriptorHelp {
public:
    QStringList validate(const QString& actionId) const {
        QStringList errors;
        QStringList labels;
        QStringList choices;
        for (const LC_ActionDescriptorOption &option : m_options) {
            labels.append(option.label);
            if (option.type != LC_ActionDescriptorOptionType::Choice) {
                continue;
            }
            for (const QString &choice : option.choices) {
                choices.append(choice);
            }
        }
        auto check = [&errors, &labels, &choices](const QString &where,
                                                 const LC_CompoundString &text) {
            const QStringList issues = text.validate();
            for (const QString &issue : issues) {
                errors.append(where + QStringLiteral(": ") + issue);
            }
            const QList<LC_CompoundStringPlaceholder> &placeholders = text.placeholders();
            for (int i = 0; i < static_cast<int>(placeholders.size()); ++i) {
                const LC_CompoundStringPlaceholder &placeholder = placeholders.at(i);
                /*
                 * Cross-references belong to the manual pages, not to a descriptor: the
                 * JSON schema has no link field, so a link placeholder here would be
                 * silently dropped by the writer and render as a dead term.
                 */
               /* if (placeholder.isLink()) {
                    errors.append(where + QStringLiteral(": placeholder ") + QString::number(i + 1)
                                  + QStringLiteral(" is a documentation link to \"")
                                  + placeholder.targetId + placeholder.targetAnchor
                                  + QStringLiteral("\"; action descriptors must not carry links"));
                    continue;
                }
                */
                if (placeholder.type == LC_CompoundStringPlaceholderType::Option
                    && !labels.contains(placeholder.text)) {
                    errors.append(where + QStringLiteral(": placeholder ") + QString::number(i + 1)
                                  + QStringLiteral(" is an 'option' but \"") + placeholder.text
                                  + QStringLiteral("\" is not an 'options.items[].label' of "
                                                   "this descriptor"));
                } else if (placeholder.type == LC_CompoundStringPlaceholderType::Choice
                           && !choices.contains(placeholder.text)) {
                    errors.append(where + QStringLiteral(": placeholder ") + QString::number(i + 1)
                                  + QStringLiteral(" is a 'choice' but \"") + placeholder.text
                                  + QStringLiteral("\" is not a value of a 'choice' option of "
                                                   "this descriptor"));
                }
            }
        };
        check(QStringLiteral("about.goal"), m_about.goal);
        check(QStringLiteral("about.usedFor"), m_about.usedFor);
        check(QStringLiteral("about.results"), m_about.results);
        for (int i = 0; i < static_cast<int>(m_howToUse.size()); ++i) {
            check(QStringLiteral("howToUse[%1].description").arg(i),
                  m_howToUse.at(i).description);
        }
        for (int i = 0; i < static_cast<int>(m_statuses.size()); ++i) {
            const LC_ActionDescriptorStatus &status = m_statuses.at(i);
            check(QStringLiteral("statuses[%1].statusDescription").arg(i),
                  status.statusDescription);
            check(QStringLiteral("statuses[%1].programWaitsFor").arg(i),
                  status.programWaitsFor);
            check(QStringLiteral("statuses[%1].whatYouSee").arg(i), status.whatYouSee);
            for (int j = 0; j < static_cast<int>(status.whatYouCanDo.size()); ++j) {
                check(QStringLiteral("statuses[%1].whatYouCanDo[%2]").arg(i).arg(j),
                      status.whatYouCanDo.at(j));
            }
        }
        for (int i = 0; i < static_cast<int>(m_commands.size()); ++i) {
            const LC_ActionDescriptorCommand &command = m_commands.at(i);
            check(QStringLiteral("commands[%1].availableWhen").arg(i), command.availableWhen);
            check(QStringLiteral("commands[%1].description").arg(i), command.description);
        }
        for (int i = 0; i < static_cast<int>(m_options.size()); ++i) {
            check(QStringLiteral("options.items[%1].description").arg(i),
                  m_options.at(i).description);
        }
        check(QStringLiteral("results.description"), m_results.description);
        check(QStringLiteral("results.feedback"), m_results.feedback);
        for (int i = 0; i < static_cast<int>(m_tips.size()); ++i) {
            check(QStringLiteral("tips[%1]").arg(i), m_tips.at(i));
        }
        /*
         * Related actions are structure, not prose. An empty id, a repeat and a
         * self-reference are all decidable from this descriptor alone; whether an id
         * names a registered action - and whether that action names this one back -
         * needs the whole set, so it is checked one level up by
         * LC_ActionDescriptorRegistryBase::validate().
         */
        for (int i = 0; i < static_cast<int>(m_relatedActions.size()); ++i) {
            const QString &related = m_relatedActions.at(i);
            if (related.isEmpty()) {
                errors.append(QStringLiteral("related_actions[%1]: empty id").arg(i));
            } else if (related == actionId) {
                errors.append(QStringLiteral("related_actions[%1]: names the action itself").arg(i));
            } else if (m_relatedActions.indexOf(related) != i) {
                errors.append(QStringLiteral("related_actions[%1]: duplicate of an earlier entry").arg(i));
            }
        }
        return errors;
    }

    bool isInitialized() const {
        return m_initialized;
    }

    void setInitialized(bool initialized) {
        m_initialized = initialized;
    }

    void setRelatedActions(const QStringList& relatedActions) {
        m_relatedActions = relatedActions;
    }

    void setAbout(const LC_ActionDescriptorAbout& about) {
        m_about = about;
    }

    void setHowToUse(const QList<LC_NamedDescription>& howToUse) {
        m_howToUse = howToUse;
    }

    void setStatuses(const QList<LC_ActionDescriptorStatus>& statuses) {
        m_statuses = statuses;
    }

    void setCommands(const QList<LC_ActionDescriptorCommand>& commands) {
        m_commands = commands;
    }

    void setOptions(const QList<LC_ActionDescriptorOption>& options) {
        m_options = options;
    }

    void setResults(const LC_ActionDescriptorResults& results) {
        m_results = results;
    }

    void setTips(const QList<LC_CompoundString>& tips) {
        m_tips = tips;
    }

    LC_ActionDescriptorHelp &about(const LC_ActionDescriptorAbout &value) {
        m_about = value;
        return *this;
    }
    LC_ActionDescriptorHelp &results(const LC_ActionDescriptorResults &value) {
        m_results  = value;
        return *this;
    }

    // "howToUse" entries.
    LC_ActionDescriptorHelp &howTo(const LC_NamedDescription &step) {
        m_howToUse.append(step);
        return *this;
    }
    LC_ActionDescriptorHelp &howTo(const QString &name, const QString &description) {
        m_howToUse.append(LC_NamedDescription{name, description});
        return *this;
    }
    LC_ActionDescriptorHelp &howTo(std::initializer_list<LC_NamedDescription> steps) {
        for (const auto &step : steps) {
            m_howToUse.append(step);
        }
        return *this;
    }

    // Status nodes.
    LC_ActionDescriptorHelp &status(const LC_ActionDescriptorStatus &status) {
        m_statuses.append(status);
        return *this;
    }
    LC_ActionDescriptorHelp &statuses(std::initializer_list<LC_ActionDescriptorStatus> statuses) {
        for (const auto &status : statuses) {
            m_statuses.append(status);
        }
        return *this;
    }

    // Command nodes.
    LC_ActionDescriptorHelp &command(const LC_ActionDescriptorCommand &command) {
        m_commands.append(command);
        return *this;
    }
    LC_ActionDescriptorHelp &command(const QString &keyword, const QString &state,
                                 const QString &availableWhen, const QString &description) {
        m_commands.append(LC_ActionDescriptorCommand{
            keyword, state, availableWhen, description});
        return *this;
    }
    LC_ActionDescriptorHelp &commands(std::initializer_list<LC_ActionDescriptorCommand> commands) {
        for (const auto &command : commands) {
            m_commands.append(command);
        }
        return *this;
    }
    // Option nodes.
    LC_ActionDescriptorHelp &option(const LC_ActionDescriptorOption &option) {
        m_options.append(option);
        return *this;
    }
    LC_ActionDescriptorHelp &option(const QString &label, LC_ActionDescriptorOptionType type,
                                const QString &description) {
        m_options.append(LC_ActionDescriptorOption{label, type, description});
        return *this;
    }
    LC_ActionDescriptorHelp &option(const QString &label, LC_ActionDescriptorOptionType type,
                                const QStringList &choices,
                                const LC_CompoundString &description) {
        m_options.append(LC_ActionDescriptorOption{label, type, choices, description});
        return *this;
    }
    LC_ActionDescriptorHelp &options(std::initializer_list<LC_ActionDescriptorOption> options) {
        for (const auto &option : options) {
            m_options.append(option);
        }
        return *this;
    }

    // Tip strings.
    LC_ActionDescriptorHelp &tip(const LC_CompoundString &tip) {
        m_tips.append(tip);
        return *this;
    }
    LC_ActionDescriptorHelp &tips(std::initializer_list<LC_CompoundString> tips) {
        for (const auto &tip : tips) {
            m_tips.append(tip);
        }
        return *this;
    }

    const QStringList& getRelatedActions() const {
        return m_relatedActions;
    }

    const LC_ActionDescriptorAbout& getAbout() const {
        return m_about;
    }

    const QList<LC_NamedDescription>& getHowToUse()  const{
        return m_howToUse;
    }

    const QList<LC_ActionDescriptorStatus>& getStatuses() const {
        return m_statuses;
    }

    const QList<LC_ActionDescriptorCommand>& getCommands() const {
        return m_commands;
    }

    const QList<LC_ActionDescriptorOption>& getOptions() const {
        return m_options;
    }

    const LC_ActionDescriptorResults& getResults() const {
        return m_results;
    }

    const QList<LC_CompoundString> &getTips() const {
        return m_tips;
    }

    /*
   * The ids of the actions a reader is likely to want next, strongest first. The
   * order is data, not sorting convenience: a consumer shows the head, so a
   * reordered list means something different. An empty list is a valid record - the
   * action simply has no neighbour worth offering - and never "not filled in".
   */
    LC_ActionDescriptorHelp &relatedActions(const QStringList &ids) {
        m_relatedActions = ids;
        return *this;
    }
    LC_ActionDescriptorHelp &relatedActions(std::initializer_list<QString> ids) {
        m_relatedActions.clear();
        for (const QString &id : ids) {
            m_relatedActions.append(id);
        }
        return *this;
    }
    // Appends one id to the ranking; use relatedActions() to replace the whole list.
    LC_ActionDescriptorHelp &related(const QString &id) {
        m_relatedActions.append(id);
        return *this;
    }


protected:
    QStringList m_relatedActions;
    bool m_initialized{false};
    LC_ActionDescriptorAbout m_about;
    QList<LC_NamedDescription> m_howToUse;
    QList<LC_ActionDescriptorStatus> m_statuses;
    QList<LC_ActionDescriptorCommand> m_commands;
    QList<LC_ActionDescriptorOption> m_options;
    LC_ActionDescriptorResults m_results;
    QList<LC_CompoundString> m_tips;
};
#endif
