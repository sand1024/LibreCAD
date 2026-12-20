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

#ifndef LC_ACTIONDESCRIPTOR_REGISTRY_DUMPER_H
#define LC_ACTIONDESCRIPTOR_REGISTRY_DUMPER_H

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QList>
#include <QPair>
#include <QSaveFile>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QtGlobal>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif

#include "lc_action_descriptor_registry_base.h"

/*
 * Renders the action descriptor registry as one Markdown document: the group tree, the
 * descriptors of every group with one column per capability flag, the command-line
 * spellings the descriptors record - grouped by action group and again as one flat table
 * of the invocable ids - the faults the registry reports about itself, and the same list of
 * flags asked the other way round, one index section per capability with `checkable`
 * answered in both directions.
 *
 * A reading aid, never a second source of truth: every value is read from the registry or
 * from a descriptor it owns, so the dump cannot disagree with the running process. It works
 * without a window, a factory or an action group manager, which is also why the action type
 * is printed as `tool`/`application` instead of an RS2::ActionType name - the name only
 * exists once LC_ActionTypeMapper has seen the QActions.
 *
 * Stateless and header-only, like the other headers of this directory: the build files list
 * translation units explicitly and lib/actions/meta holds none.
 */
class LC_DebugActionDescriptorRegistryDumper {
public:
    /*
     * The whole document, one string. The registry has to be populated - the caller creates
     * it and calls populate() before the factory, exactly as LC_ApplicationWindowInitializer
     * does - because this writer only reads: it never registers a descriptor and never
     * creates an action.
     */
    QString toMarkdown(const LC_ActionDescriptorRegistryBase& registry) const {
        QStringList lines;
        appendSummary(lines, registry);
        appendGroups(lines, registry);
        appendActions(lines, registry);
        appendInvocationDefaults(lines, registry);
        appendCommands(lines, registry);
        appendDiagnostics(lines, registry);
        appendCapabilityIndex(lines, registry);
        appendAdditionalCapabilityIndex(lines, registry);
        return lines.join(QStringLiteral("\n")) + QStringLiteral("\n");
    }

    /*
     * Writes an already rendered document, so a caller can inspect or transform the text
     * before it reaches the disk. QSaveFile keeps a half-written dump from replacing a good
     * one; the parent directory is created when it is missing. Every failure - an empty path,
     * an unwritable directory, a commit that did not happen - comes back as false plus a
     * message in \a error when the caller passed one.
     */
    bool saveToFile(const QString& markdown, const QString& filePath, QString* error = nullptr) const {
        if (filePath.isEmpty()) {
            return fail(error, QStringLiteral("the output path is empty"));
        }
        const QString directory = QFileInfo(filePath).absolutePath();
        if (!directory.isEmpty() && !QDir().mkpath(directory)) {
            return fail(error, QStringLiteral("cannot create the directory \"%1\"").arg(directory));
        }
        QSaveFile file(filePath);
        if (!file.open(QIODevice::WriteOnly)) {
            return fail(error, QStringLiteral("cannot write \"%1\": %2").arg(filePath, file.errorString()));
        }
        QTextStream stream(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        stream.setEncoding(QStringConverter::Utf8);
#else
        stream.setCodec("UTF-8");
#endif
        // The document ends with '\n' and QTextStream does not translate on its own, so the
        // file is the same byte sequence on every platform.
        stream << markdown;
        stream.flush();
        if (stream.status() != QTextStream::Ok) {
            return fail(error, QStringLiteral("cannot write \"%1\"").arg(filePath));
        }
        if (!file.commit()) {
            return fail(error, QStringLiteral("cannot commit \"%1\": %2").arg(filePath, file.errorString()));
        }
        return true;
    }

    /*
     * Documents/librecad_action_registry.md, or the same file name in the home directory on
     * a machine that has no Documents location configured.
     */
    static QString defaultFilePath() {
        QString directory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        if (directory.isEmpty()) {
            directory = QDir::homePath();
        }
        return QDir(directory).filePath(QStringLiteral("librecad_action_registry.md"));
    }

private:
    /*
     * The cells share three rules: an empty value is an em dash rather than an empty cell
     * (so "not recorded" is visible in the raw text), a '|' is escaped because it would end
     * the cell, and a line break becomes <br> because a table row is one line. Identifiers
     * and command spellings travel in code spans, prose does not: a reader can copy an id
     * or a keyword without the emphasis a description may carry.
     */
    static QString emDash() {
        return QString(QChar(0x2014));
    }

    static QString checkMark() {
        return QString(QChar(0x2713));
    }

    static QString emptyCell() {
        return emDash();
    }

    static QString prose(const QString& value) {
        if (value.isEmpty()) {
            return emptyCell();
        }
        QString text = value;
        text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
        text.replace(QStringLiteral("\n"), QStringLiteral("<br>"));
        text.replace(QStringLiteral("|"), QStringLiteral("\\|"));
        return text;
    }

    static QString code(const QString& value) {
        if (value.isEmpty()) {
            return emptyCell();
        }
        QString text = value;
        text.replace(QStringLiteral("|"), QStringLiteral("\\|"));
        text.replace(QStringLiteral("`"), QStringLiteral("\\`"));
        return QStringLiteral("`") + text + QStringLiteral("`");
    }

    static QString listCell(const QStringList& values) {
        if (values.isEmpty()) {
            return emptyCell();
        }
        QStringList cells;
        cells.reserve(values.size());
        for (const QString& value : values) {
            cells.append(code(value));
        }
        return cells.join(QStringLiteral(", "));
    }

    static QString flag(const bool value) {
        return value ? checkMark() : emptyCell();
    }

    static QString number(const qsizetype value) {
        return QString::number(value);
    }

    static bool fail(QString* error, const QString& message) {
        if (error != nullptr) {
            *error = message;
        }
        return false;
    }

    static void appendTable(QStringList& lines, const QStringList& headers, const QStringList& alignments, const QList<QStringList>& rows) {
        lines.append(QString());
        lines.append(QStringLiteral("| ") + headers.join(QStringLiteral(" | ")) + QStringLiteral(" |"));
        lines.append(QStringLiteral("|") + alignments.join(QStringLiteral("|")) + QStringLiteral("|"));
        for (const QStringList& row : rows) {
            lines.append(QStringLiteral("| ") + row.join(QStringLiteral(" | ")) + QStringLiteral(" |"));
        }
    }

    /*
     * `capabilities` in the spelling of docs/actions/PROMPT_action_docs_pipeline.md 5.12, so
     * a column header is the key a generated document carries; the capability index at the end
     * of the dump reuses the list, so a section title reads exactly like a column header. The
     * table is stated here instead of being taken from lc_action_descriptor_json_writer.h: that
     * header still reads a `rtti()` accessor the descriptor does not have and therefore does
     * not compile, so including it would break every translation unit that includes this one.
     */
    static QList<QPair<QString, LC_ActionCapabilityFlag>> capabilityNames() {
        return {
            {QStringLiteral("checkable"), ActionCheckable},
            {QStringLiteral("toggled"), ActionToggled},
            {QStringLiteral("cmdLineInvocable"), ActionInvocableViaCommandLine},
            {QStringLiteral("shortcutNonEditable"), ActionShortcutNonEditable},
            {QStringLiteral("prohibitedInMainMenu"), ActionProhibitedInMainMenu},
            {QStringLiteral("prohibitedInContextMenu"), ActionProhibitedInContextMenu},
            {QStringLiteral("excludedFromRecentMenu"), ActionExcludedFromRecentMenu},
            {QStringLiteral("prohibitedInToolbar"), ActionProhibitedInToolbar},
        };
    }

    static void appendSummary(QStringList& lines, const LC_ActionDescriptorRegistryBase& registry) {
        const QStringList keys = registry.keys();
        int tools = 0;
        qsizetype descriptorErrors = 0;
        for (const QString& key : keys) {
            const LC_ActionDescriptor* descriptor = registry.find(key);
            if (descriptor == nullptr) {
                continue;
            }
            if (descriptor->isToolDescriptor()) {
                ++tools;
            }
            descriptorErrors += registry.validate(key).size();
        }
        int groups = 0;
        int containers = 0;
        for (const LC_ActionGroupDescriptor* group : registry.groupDescriptors()) {
            if (group->isContainer()) {
                ++containers;
            }
            else {
                ++groups;
            }
        }
        const qsizetype groupErrors = registry.validateGroups().size();

        lines.append(QStringLiteral("# Action registry dump"));
        appendTable(lines, {QStringLiteral("Item"), QStringLiteral("Value")}, {QStringLiteral("---"), QStringLiteral("---")}, {
                        {QStringLiteral("Generated"), prose(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")))},
                        {QStringLiteral("Application"), applicationLabel()},
                        {QStringLiteral("Registry"), code(QStringLiteral("LC_ActionDescriptorRegistryBase"))},
                        {
                            QStringLiteral("Descriptors"),
                            number(keys.size()) + QStringLiteral(" (") + number(tools) + QStringLiteral(" tool, ") +
                            number(keys.size() - tools) + QStringLiteral(" application)")
                        },
                        {
                            QStringLiteral("Group nodes"),
                            number(groups + containers) + QStringLiteral(" (") + number(groups) + QStringLiteral(" groups, ") +
                            number(containers) + QStringLiteral(" containers)")
                        },
                        {
                            QStringLiteral("Validation"),
                            number(groupErrors) + QStringLiteral(" group errors, ") + number(descriptorErrors) + QStringLiteral(
                                " descriptor errors")
                        },
                    });
        lines.append(QString());
        lines.append(QStringLiteral("Texts are the strings the running process holds, so the active translation applies."));
    }

    static QString applicationLabel() {
        const QString name = QCoreApplication::applicationName();
        if (name.isEmpty()) {
            return emptyCell();
        }
        const QString version = QCoreApplication::applicationVersion();
        return version.isEmpty() ? prose(name) : prose(name + QStringLiteral(" ") + version);
    }

    static void appendGroupHeading(QStringList& lines, const LC_ActionDescriptorRegistryBase& registry,
                                   const LC_ActionGroupDescriptor* group, const qsizetype count) {
        const QString path = code(registry.groupPath(group->id()).join(QStringLiteral(" / ")));
        lines.append(QString());
        lines.append(QStringLiteral("### ") + path + QStringLiteral(" ") + emDash() + QStringLiteral(" ")
            + prose(group->title()) + QStringLiteral(" (") + number(count) + QStringLiteral(")"));
    }

    static void appendGroups(QStringList& lines, const LC_ActionDescriptorRegistryBase& registry) {
        lines.append(QString());
        lines.append(QStringLiteral("## Groups"));
        lines.append(QString());
        lines.append(QStringLiteral("Tree order (declaration order). ") + checkMark()
            + QStringLiteral(" = flag set, ") + emDash() + QStringLiteral(" = not set."));

        const QStringList headers{
            QStringLiteral("#"),
            QStringLiteral("Path"),
            QStringLiteral("Id"),
            QStringLiteral("Token"),
            QStringLiteral("Title"),
            QStringLiteral("Icon"),
            QStringLiteral("toolGroup"),
            QStringLiteral("shortcutConfigurable"),
            QStringLiteral("toolbarMenuConfigurable"),
            QStringLiteral("Menu key"),
            QStringLiteral("Actions (own)"),
            QStringLiteral("Actions (subtree)"),
            QStringLiteral("Description")
        };
        const QStringList alignments{
            QStringLiteral("---:"),
            QStringLiteral("---"),
            QStringLiteral("---"),
            QStringLiteral("---"),
            QStringLiteral("---"),
            QStringLiteral("---"),
            QStringLiteral(":--:"),
            QStringLiteral(":--:"),
            QStringLiteral(":--:"),
            QStringLiteral("---"),
            QStringLiteral("---:"),
            QStringLiteral("---:"),
            QStringLiteral("---")
        };
        const QList<const LC_ActionGroupDescriptor*> groups = registry.groupDescriptors();
        QList<QStringList> rows;
        rows.reserve(groups.size());
        int index = 0;
        for (const LC_ActionGroupDescriptor* group : groups) {
            ++index;
            QStringList row;
            row << number(index) << code(registry.groupPath(group->id()).join(QStringLiteral(" / "))) << code(group->id()) <<
                code(group->token()) << prose(group->title()) << code(group->icon()) << flag(group->isToolGroup()) <<
                flag(group->isShortcutConfigurable()) << flag(group->isToolbarMenuConfigurable()) << code(group->menuToken()) <<
                number(registry.actionsOfGroup(group->id()).size()) << number(registry.actionsOfGroupTree(group->id()).size()) << prose(
                    group->description());
            rows.append(row);
        }
        appendTable(lines, headers, alignments, rows);
    }

    /*
     * `tool` or `application` and nothing else: the printable RS2::ActionType name belongs to
     * LC_ActionTypeMapper, which fills it from the QActions at runtime, so a dump taken
     * before the window exists has no enum name to print - and the table only needs the two
     * kinds anyway.
     */
    static QString actionTypeCell(const LC_ActionDescriptor& descriptor) {
        return descriptor.isToolDescriptor() ? QStringLiteral("tool") : QStringLiteral("application");
    }

    static void appendActions(QStringList& lines, const LC_ActionDescriptorRegistryBase& registry) {
        const QList<QPair<QString, LC_ActionCapabilityFlag>> capabilities = capabilityNames();
        QStringList headers{QStringLiteral("Id"), QStringLiteral("Display name"), QStringLiteral("Icon"), QStringLiteral("Action type")};
        QStringList alignments{QStringLiteral("---"), QStringLiteral("---"), QStringLiteral("---"), QStringLiteral("---")};
        for (const QPair<QString, LC_ActionCapabilityFlag>& capability : capabilities) {
            headers.append(capability.first);
            alignments.append(QStringLiteral(":--:"));
        }
        headers.append(QStringLiteral("Description"));
        alignments.append(QStringLiteral("---"));

        lines.append(QString());
        lines.append(QStringLiteral("## Actions"));
        lines.append(QString());
        lines.append(QStringLiteral("One table per group, in tree order; containers and groups without descriptors ")
            + QStringLiteral("have no table. `Action type` is `tool` or `application`, the capability ") +
            QStringLiteral("columns are the `capabilities` set (") + checkMark() + QStringLiteral(" = set)."));

        for (const LC_ActionGroupDescriptor* group : registry.leafGroups()) {
            const QStringList ids = registry.actionsOfGroup(group->id());
            if (ids.isEmpty()) {
                continue;
            }
            QList<QStringList> rows;
            rows.reserve(ids.size());
            for (const QString& id : ids) {
                const LC_ActionDescriptor* descriptor = registry.find(id);
                if (descriptor == nullptr) {
                    // Cannot happen - the ids come from the same map - but a dump must not
                    // crash on the impossible case either.
                    continue;
                }
                const LC_ActionCapabilities flags = descriptor->capabilities();
                QStringList row;
                row << code(descriptor->id()) << prose(descriptor->ui().displayName) << code(descriptor->ui().icon) << actionTypeCell(
                    *descriptor);
                for (const QPair<QString, LC_ActionCapabilityFlag>& capability : capabilities) {
                    row << flag(flags.testFlag(capability.second));
                }
                row << prose(descriptor->ui().description);
                rows.append(row);
            }
            appendGroupHeading(lines, registry, group, rows.size());
            appendTable(lines, headers, alignments, rows);
        }
    }

    static QString triggerText(const LC_CommandTrigger& trigger) {
        return trigger.isEmpty() ? QString() : QString::fromLatin1(trigger.text());
    }

    /*
     * The recorded spellings, not the ones an alias file may add: defaultCommands() is what
     * LC_ActionFactory::fillActionContainer() registers, so this section answers "what will
     * the factory accept" rather than "what did the user configure". ## Commands below is the
     * same data as one flat table, cut down to the descriptors that declare `cmdLineInvocable`.
     */
    static void appendInvocationDefaults(QStringList& lines, const LC_ActionDescriptorRegistryBase& registry) {
        const QStringList headers{
            QStringLiteral("Id"),
            QStringLiteral("Display name"),
            QStringLiteral("Primary"),
            QStringLiteral("Keycode"),
            QStringLiteral("Aliases")
        };
        const QStringList alignments{
            QStringLiteral("---"),
            QStringLiteral("---"),
            QStringLiteral("---"),
            QStringLiteral("---"),
            QStringLiteral("---")
        };

        lines.append(QString());
        lines.append(QStringLiteral("## Invocation defaults"));
        lines.append(QString());
        lines.append(QStringLiteral("`defaultCommands()` of each tool descriptor: the keyword it is started by, ")
            + QStringLiteral("the short keycode and the accepted aliases, as ") + QStringLiteral(
                "LC_ActionFactory registers them. An application descriptor carries no ") + QStringLiteral(
                "`LC_CommandItem`, so its group has no table here."));

        for (const LC_ActionGroupDescriptor* group : registry.leafGroups()) {
            QList<QStringList> rows;
            for (const QString& id : registry.actionsOfGroup(group->id())) {
                const LC_ActionDescriptor* descriptor = registry.find(id);
                if (descriptor == nullptr || !descriptor->isToolDescriptor()) {
                    continue;
                }
                const auto* tool = dynamic_cast<const LC_ToolActionDescriptor*>(descriptor);
                if (tool == nullptr) {
                    continue;
                }
                const LC_CommandItem& commands = tool->defaultCommands();
                QStringList aliases;
                aliases.reserve(static_cast<int>(commands.aliases().size()));
                for (const LC_CommandTrigger& alias : commands.aliases()) {
                    aliases.append(triggerText(alias));
                }
                QStringList row;
                row << code(descriptor->id()) << prose(descriptor->ui().displayName) << code(triggerText(commands.primary())) << code(
                    triggerText(commands.keycode())) << listCell(aliases);
                rows.append(row);
            }
            if (rows.isEmpty()) {
                continue;
            }
            appendGroupHeading(lines, registry, group, rows.size());
            appendTable(lines, headers, alignments, rows);
        }
    }

    /*
     * The command line as one table: the ids the registry declares invocable
     * (`cmdLineInvocable`) joined with the spellings defaultCommands() recorded. The flag is
     * what LC_ActionInvocationResolver reads for supportsCommand, and an application
     * descriptor can never carry a command, so the tool check belongs to the filter rather
     * than to a later branch. The grouped tables above stay unfiltered: "what the factory
     * registers" and "what the user can type" are two questions.
     */
    static void appendCommands(QStringList& lines, const LC_ActionDescriptorRegistryBase& registry) {
        const QStringList headers{
            QStringLiteral("actionId"),
            QStringLiteral("keycode"),
            QStringLiteral("command"),
            QStringLiteral("aliases")
        };
        const QStringList alignments{QStringLiteral("---"), QStringLiteral("---"), QStringLiteral("---"), QStringLiteral("---")};
        const QStringList keys = registry.keys();
        QList<QStringList> rows;
        rows.reserve(keys.size());
        for (const QString& key : keys) {
            const LC_ActionDescriptor* descriptor = registry.find(key);
            if (descriptor == nullptr || !descriptor->isToolDescriptor()) {
                continue;
            }
            if (!descriptor->capabilities().testFlag(ActionInvocableViaCommandLine)) {
                continue;
            }
            const auto* tool = dynamic_cast<const LC_ToolActionDescriptor*>(descriptor);
            if (tool == nullptr) {
                continue;
            }
            const LC_CommandItem& commands = tool->defaultCommands();
            QStringList aliases;
            aliases.reserve(static_cast<int>(commands.aliases().size()));
            for (const LC_CommandTrigger& alias : commands.aliases()) {
                aliases.append(triggerText(alias));
            }
            QStringList row;
            row << code(descriptor->id()) << code(triggerText(commands.keycode())) << code(triggerText(commands.primary())) <<
                listCell(aliases);
            rows.append(row);
        }

        lines.append(QString());
        lines.append(QStringLiteral("## Commands"));
        lines.append(QString());
        lines.append(QStringLiteral("The ids that declare `cmdLineInvocable`, in id order, joined with the ")
            + QStringLiteral("spellings `defaultCommands()` records for them: `actionId` is the ") +
            QStringLiteral("descriptor id, `keycode` the short trigger, `command` the keyword the ") +
            QStringLiteral("action is started by, `aliases` every other accepted trigger. Only tool ") + QStringLiteral(
                "descriptors can appear - an application descriptor carries no command. ") + emDash() + QStringLiteral(" = not recorded."));
        if (rows.isEmpty()) {
            lines.append(QString());
            lines.append(QStringLiteral("_None: no descriptor declares `cmdLineInvocable`._"));
            return;
        }
        appendTable(lines, headers, alignments, rows);
    }

    /*
     * What the registry says about itself, in the order a reader wants it: hard faults first,
     * then the softer gaps - a descriptor no node can own, a node that owns nothing, a text
     * that is still empty. The messages are the registry's own strings, not a second opinion.
     */
    static void appendDiagnostics(QStringList& lines, const LC_ActionDescriptorRegistryBase& registry) {
        lines.append(QString());
        lines.append(QStringLiteral("## Diagnostics"));

        QStringList errors = registry.validateGroups();
        const QStringList keys = registry.keys();
        for (const QString& key : keys) {
            errors.append(registry.validate(key));
        }

        lines.append(QString());
        lines.append(QStringLiteral("### Validation errors"));
        lines.append(QString());
        if (errors.isEmpty()) {
            lines.append(QStringLiteral("_None: every node and every descriptor is valid._"));
        }
        else {
            for (const QString& error : errors) {
                lines.append(QStringLiteral("- ") + prose(error));
            }
        }

        int toolsWithoutCommands = 0;
        int withoutDisplayName = 0;
        int withoutDescription = 0;
        int withoutIcon = 0;
        QStringList unowned;
        QStringList noIcon;
        QStringList missingText;
        for (const QString& key : keys) {
            const LC_ActionDescriptor* descriptor = registry.find(key);
            if (descriptor == nullptr) {
                continue;
            }
            const QString groupToken = descriptor->getGroup();
            if (groupToken.isEmpty()) {
                unowned.append(code(key) + QStringLiteral(" ") + emDash() + QStringLiteral(" `group()` is empty"));
            }
            else if (registry.findGroupByToken(groupToken) == nullptr) {
                unowned.append(
                    code(key) + QStringLiteral(" ") + emDash() + QStringLiteral(" token ") + code(groupToken) + QStringLiteral(
                        " is not a declared group"));
            }
            const bool nameMissing = descriptor->ui().displayName.isEmpty();
            const bool descriptionMissing = descriptor->ui().description.isEmpty();
            if (nameMissing) {
                ++withoutDisplayName;
            }
            if (descriptionMissing) {
                ++withoutDescription;
            }
            // One row per id and both gaps in one list: an action that lacks either text is
            // one entry a reader has to fill in, not two.
            if (nameMissing || descriptionMissing) {
                missingText.append(code(key));
            }
            if (descriptor->ui().icon.isEmpty()) {
                ++withoutIcon;
                noIcon.append(code(key));
            }
            const auto* tool = dynamic_cast<const LC_ToolActionDescriptor*>(descriptor);
            if (tool != nullptr && tool->defaultCommands().primary().isEmpty() && tool->defaultCommands().keycode().isEmpty() && tool->
                defaultCommands().aliases().empty()) {
                ++toolsWithoutCommands;
            }
        }

        lines.append(QString());
        lines.append(QStringLiteral("### Descriptors without a group node"));
        lines.append(QString());
        if (unowned.isEmpty()) {
            lines.append(QStringLiteral("_None: every descriptor names a declared group._"));
        }
        else {
            for (const QString& entry : unowned) {
                lines.append(QStringLiteral("- ") + entry);
            }
        }

        QList<QStringList> emptyGroups;
        const QList<const LC_ActionGroupDescriptor*> groups = registry.groupDescriptors();
        for (const LC_ActionGroupDescriptor* group : groups) {
            if (!registry.isGroupEmpty(group->id())) {
                continue;
            }
            emptyGroups.append(
                {code(registry.groupPath(group->id()).join(QStringLiteral(" / "))), code(group->id()), prose(group->title())});
        }
        lines.append(QString());
        lines.append(QStringLiteral("### Groups without descriptors"));
        if (emptyGroups.isEmpty()) {
            lines.append(QString());
            lines.append(QStringLiteral("_None: every node owns at least one descriptor._"));
        }
        else {
            appendTable(lines, {QStringLiteral("Path"), QStringLiteral("Id"), QStringLiteral("Title")},
                        {QStringLiteral("---"), QStringLiteral("---"), QStringLiteral("---")}, emptyGroups);
        }

        lines.append(QString());
        lines.append(QStringLiteral("### Text coverage"));
        appendTable(lines, {QStringLiteral("Text"), QStringLiteral("Empty")}, {QStringLiteral("---"), QStringLiteral("---:")}, {
                        {code(QStringLiteral("displayName")), number(withoutDisplayName)},
                        {code(QStringLiteral("description")), number(withoutDescription)},
                        {code(QStringLiteral("icon")), number(withoutIcon)},
                        {code(QStringLiteral("defaultCommands()")) + QStringLiteral(" of tool descriptors"), number(toolsWithoutCommands)},
                    });

        appendIdListSection(lines, QStringLiteral("Actions without an icon"), noIcon);
        appendIdListSection(lines, QStringLiteral("Actions without a display name or a description"), missingText);
    }

    /*
     * One heading and one line of ids: an index section carries the set and nothing else -
     * the per-descriptor tables above already hold the rest. The heading keeps the count,
     * like the group headings, so a section that grew is visible without reading its ids.
     */
    static void appendIdListSection(QStringList& lines, const QString& title, const QStringList& ids) {
        lines.append(QString());
        lines.append(QStringLiteral("### ") + title + QStringLiteral(" (") + number(ids.size()) + QStringLiteral(")"));
        lines.append(QString());
        lines.append(ids.isEmpty() ? QStringLiteral("_None._") : ids.join(QStringLiteral(", ")));
    }

    /*
     * The same flags asked the other way round: not "what may this action do" but "which
     * actions may do this". `checkable` is split in two - an action that cannot be checked is
     * what a reader hunts when a menu entry refuses to keep a state, so its complement is a
     * section of its own rather than the absence of one. Ids come from keys(), so the order is
     * id order and two dumps diff only where something changed.
     */
    static void appendCapabilityIndex(QStringList& lines, const LC_ActionDescriptorRegistryBase& registry) {
        lines.append(QString());
        lines.append(QStringLiteral("## Capabilities"));
        lines.append(QString());
        lines.append(QStringLiteral("Descriptors grouped by the `capabilities` flag they carry; an action appears ")
            + QStringLiteral("once per flag it has, and `toggled` is a subset of `checkable`. ") + QStringLiteral(
                "`checkable` is answered in both directions: `uncheckable` is its complement, ") + QStringLiteral(
                "so an application descriptor without `ActionCheckable` lands there too."));
        const QStringList keys = registry.keys();
        for (const QPair<QString, LC_ActionCapabilityFlag>& capability : capabilityNames()) {
            if (capability.second == ActionCheckable) {
                appendCapabilitySection(lines, registry, keys, QStringLiteral("checkable"), capability.second, true);
                appendCapabilitySection(lines, registry, keys, QStringLiteral("uncheckable"), capability.second, false);
                continue;
            }
            appendCapabilitySection(lines, registry, keys, capability.first, capability.second, true);
        }
    }

    /*
     * The two flags added after the original capability index keep their own sections at the
     * very end of the dump. They are deliberately not added to capabilityNames(), which also
     * drives the per-action table and the older index sections, so the existing output stays
     * byte-for-byte unchanged and these append-only sections carry the new information.
     */
    static void appendAdditionalCapabilityIndex(QStringList& lines, const LC_ActionDescriptorRegistryBase& registry) {
        const QStringList keys = registry.keys();
        appendCapabilitySection(lines, registry, keys, QStringLiteral("availableInPrintPreview"), ActionAvailableInPrintPreview, true);
        appendCapabilitySection(lines, registry, keys, QStringLiteral("notVisibleInHelp"), ActionNotVisibleInHelp, true);
    }

    static void appendCapabilitySection(QStringList& lines, const LC_ActionDescriptorRegistryBase& registry, const QStringList& keys,
                                        const QString& title, const LC_ActionCapabilityFlag flag, const bool expected) {
        QStringList ids;
        ids.reserve(keys.size());
        for (const QString& key : keys) {
            const LC_ActionDescriptor* descriptor = registry.find(key);
            if (descriptor != nullptr && descriptor->capabilities().testFlag(flag) == expected) {
                ids.append(code(key));
            }
        }
        appendIdListSection(lines, title, ids);
    }
};

#endif
