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

#include "lc_help_html_formatter_actions.h"

#include <QCollator>
#include <algorithm>
#include "lc_action_descriptor.h"
#include "lc_action_descriptor_registry_base.h"
#include "lc_action_group_descriptor.h"
#include "lc_help_pdf_generator.h"
#include "rs_debug.h"

namespace {
    const LC_ActionGroupDescriptor* findParentGroupRecursive(const LC_ActionDescriptorRegistryBase& registry,
                                                             const LC_ActionGroupDescriptor* currentGroup, const QString& targetGroupId) {
        if (currentGroup == nullptr) {
            return nullptr;
        }
        for (const LC_ActionGroupDescriptor* child : registry.childGroups(currentGroup->id())) {
            if (child == nullptr) {
                continue;
            }
            if (child->id() == targetGroupId) {
                return currentGroup;
            }
            if (const LC_ActionGroupDescriptor* found = findParentGroupRecursive(registry, child, targetGroupId); found != nullptr) {
                return found;
            }
        }
        return nullptr;
    }

    const LC_ActionGroupDescriptor* findParentGroup(const LC_ActionDescriptorRegistryBase& registry, const QString& groupId) {
        for (const LC_ActionGroupDescriptor* rootGroup : registry.rootGroups()) {
            if (const LC_ActionGroupDescriptor* parent = findParentGroupRecursive(registry, rootGroup, groupId); parent != nullptr) {
                return parent;
            }
        }
        return nullptr;
    }

    /*
     * The page header backlink ("Up to <target>") is shared with every other page kind,
     * so the markup lives in LC_DocsHtmlRenderer::renderBacklinkHtml().
     */
    QString buildBacklinkHtml(const QString& href, const QString& targetTitle) {
        return LC_HelpHtmlRenderer::renderBacklinkHtml(href, targetTitle);
    }

    QString renderGroupSubcategoriesSection(const QList<const LC_ActionGroupDescriptor*>& visibleChildren,
                                            const LC_HelpHtmlOptions& htmlOptions) {
        if (visibleChildren.isEmpty()) {
            return QString();
        }

        const bool hierarchicalLinks = htmlOptions.usesHierarchicalLinks();
        const int iconPx = LC_HelpHtmlRenderer::inlineIconSizePx(htmlOptions);
        QString html = LC_HelpHtmlRenderer::renderSectionStart(
            QStringLiteral("group-subcategories"), LC_HelpHtmlFormatterActions::tr("Subcategories"),
            LC_HelpHtmlFormatterActions::tr("Nested categories contained within this section."));

        QList<LC_HelpIconListItem> items;
        items.reserve(visibleChildren.size());
        for (const LC_ActionGroupDescriptor* child : visibleChildren) {
            QString href;
            if (hierarchicalLinks) {
                href = QStringLiteral("group:") + child->id();
            }
            else {
                href = QStringLiteral("#group-") + child->id();
            }
            QString content = QStringLiteral("<a href=\"%1\"><strong>%2</strong></a>").arg(
                href.toHtmlEscaped(), child->title().toHtmlEscaped());
            if (!child->description().isEmpty()) {
                content += QStringLiteral(" &mdash; %1").arg(child->description().toHtmlEscaped());
            }
            items.append({child->icon(), iconPx, content});
        }

        html += LC_HelpHtmlRenderer::renderIconList(items);
        return html;
    }

    QString renderGroupToolsSection(const QList<const LC_ActionDescriptor*>& directActions, const LC_HelpHtmlOptions& htmlOptions,
                                    const LC_HelpHtmlFormatterActions::InvocationResolverFn& invocationResolver,
                                    const std::function<QString(const LC_ActionInvocationDescriptor&)>& shortcutFormatter,
                                    const std::function<QString(const LC_ActionInvocationDescriptor&)>& commandFormatter) {
        if (directActions.isEmpty()) {
            return QString();
        }

        struct ToolRow {
            QString m_id;
            QString m_title;
            QString m_description;
            QString m_iconPath;
            LC_ActionInvocationDescriptor m_invocation;
        };

        const int iconPx = LC_HelpHtmlRenderer::inlineIconSizePx(htmlOptions);
        QList<ToolRow> rows;
        rows.reserve(directActions.size());
        for (const LC_ActionDescriptor* desc : directActions) {
            ToolRow row;
            row.m_id = desc->id();
            row.m_title = desc->ui().displayName.isEmpty() ? desc->id() : desc->ui().displayName;
            row.m_description = desc->ui().description;
            row.m_iconPath = desc->ui().icon;
            if (invocationResolver != nullptr) {
                row.m_invocation = invocationResolver(*desc);
            }
            rows.append(std::move(row));
        }

        const bool hierarchicalLinks = htmlOptions.usesHierarchicalLinks();

        QString html = LC_HelpHtmlRenderer::renderSectionStart(
            QStringLiteral("group-tools"), LC_HelpHtmlFormatterActions::tr("Tools"),
            LC_HelpHtmlFormatterActions::tr("Actions belonging directly to this category."));

        if (htmlOptions.m_compactLayout) {
            QList<LC_HelpIconListItem> items;
            items.reserve(rows.size());
            for (const ToolRow& row : rows) {
                QString href;
                if (hierarchicalLinks) {
                    href = QStringLiteral("action-help:") + row.m_id;
                }
                else {
                    href = QStringLiteral("#") + row.m_id;
                }
                QString content = QStringLiteral("<a href=\"%1\"><strong>%2</strong></a>").arg(
                    href.toHtmlEscaped(), row.m_title.toHtmlEscaped());

                if (row.m_invocation.hasShortcut() || row.m_invocation.hasCommand()) {
                    content += QStringLiteral("<div class=\"stacked-meta\">%1: %2 | %3: %4</div>").arg(
                        LC_HelpHtmlFormatterActions::tr("Shortcut").toHtmlEscaped(), shortcutFormatter(row.m_invocation),
                        LC_HelpHtmlFormatterActions::tr("Command").toHtmlEscaped(), commandFormatter(row.m_invocation));
                }
                if (!row.m_description.isEmpty()) {
                    content += QStringLiteral("<div class=\"stacked-block\">%1</div>").arg(row.m_description.toHtmlEscaped());
                }
                items.append({row.m_iconPath, iconPx, content});
            }
            html += LC_HelpHtmlRenderer::renderIconList(items, true);
            return html;
        }

        html += QStringLiteral("<table class=\"data-table\" width=\"100%\"><thead><tr>");
        html += QStringLiteral("<th class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%1</th>").arg(
            LC_HelpHtmlFormatterActions::tr("Tool").toHtmlEscaped());
        html += QStringLiteral("<th class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%1</th>").arg(
            LC_HelpHtmlFormatterActions::tr("Shortcut").toHtmlEscaped());
        html += QStringLiteral("<th class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%1</th>").arg(
            LC_HelpHtmlFormatterActions::tr("Command line").toHtmlEscaped());
        html += QStringLiteral("<th align=\"left\" valign=\"top\">%1</th>").arg(
            LC_HelpHtmlFormatterActions::tr("Description").toHtmlEscaped());
        html += QStringLiteral("</tr></thead><tbody>");

        for (const ToolRow& row : rows) {
            const QString iconHtml = LC_HelpHtmlRenderer::renderInlineIcon(row.m_iconPath, iconPx);
            html += QStringLiteral("<tr>");
            html += QStringLiteral(
                    "<td class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%1<a href=\"action-help:%2\"><strong>%3</strong></a></td>")
               .arg(iconHtml, row.m_id.toHtmlEscaped(), row.m_title.toHtmlEscaped());
            html += QStringLiteral("<td class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%1</td>").arg(
                shortcutFormatter(row.m_invocation));
            html += QStringLiteral("<td class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%1</td>").arg(
                commandFormatter(row.m_invocation));
            html += QStringLiteral("<td align=\"left\" valign=\"top\">%1</td>").arg(row.m_description.toHtmlEscaped());
            html += QStringLiteral("</tr>");
        }
        html += QStringLiteral("</tbody></table>");
        return html;
    }

    QString buildStylesheet(const QPalette& palette, const LC_HelpHtmlOptions& htmlOptions) {
        if (htmlOptions.m_mode == LC_HelpRenderMode::Pdf) {
            return LC_HelpHtmlRenderer::buildPdfStylesheet(htmlOptions.m_bodyFontPt, htmlOptions.m_primaryFontFamily,
                                                           htmlOptions.m_monospaceFontFamily);
        }
        return LC_HelpHtmlRenderer::buildInAppStylesheet(palette, htmlOptions);
    }

    QString formatTagList(const QStringList& items, const QString& tagName, const QString& cssClass, const QString& emptyLabel) {
        QStringList formatted;
        for (const QString& item : items) {
            const QString trimmed = item.trimmed();
            if (!trimmed.isEmpty()) {
                formatted.append(QStringLiteral("<%1 class=\"%2\">%3</%1>").arg(tagName, cssClass, trimmed.toHtmlEscaped()));
            }
        }
        if (formatted.isEmpty()) {
            return QStringLiteral("<span class=\"ph-none\">%1</span>").arg(emptyLabel.toHtmlEscaped());
        }
        return formatted.join(QStringLiteral(", "));
    }

    QList<const LC_ActionDescriptor*> collectRelatedDescriptors(const LC_ActionDescriptor& descriptor,
                                                                const LC_ActionDescriptorRegistryBase& registry) {
        QList<const LC_ActionDescriptor*> relatedDescriptors;
        const QString& actionId = descriptor.id();
        for (const QString& relId : descriptor.relatedActions()) {
            if (relId == actionId) {
                continue;
            }
            const LC_ActionDescriptor* relDesc = registry.find(relId);
            if (relDesc != nullptr && LC_HelpHtmlFormatterActions::isActionVisibleInHelp(*relDesc)) {
                relatedDescriptors.append(relDesc);
            }
        }
        return relatedDescriptors;
    }
}

QString LC_HelpHtmlFormatterActions::renderActionDocument(const LC_ActionDescriptor& descriptor,
                                                          const LC_ActionInvocationDescriptor& invocation,
                                                          const LC_ActionDescriptorRegistryBase& registry,
                                                          const QSet<int>& collapsedStatusIndices, const QPalette& palette,
                                                          const LC_HelpHtmlOptions& htmlOptions,
                                                          const LC_HelpBrowserWidgetOptions& actionOptions, bool canTriggerAction,
                                                          const LC_HelpNavLinks& navLinks) {
    const QString title = descriptor.ui().displayName.isEmpty() ? descriptor.id() : descriptor.ui().displayName;
    const QString body = renderActionBodyFragment(descriptor, invocation, registry, collapsedStatusIndices, htmlOptions, actionOptions,
                                                  QString(), canTriggerAction, navLinks);
    const QString css = buildStylesheet(palette, htmlOptions);
    return LC_HelpHtmlRenderer::wrapHtmlDocument(title, css, QStringLiteral("action-doc"), body);
}

QString LC_HelpHtmlFormatterActions::optionTypeLabel(LC_ActionDescriptorOptionType type) {
    switch (type) {
        case LC_ActionDescriptorOptionType::Button: {
            return tr("Button");
        }
        case LC_ActionDescriptorOptionType::Boolean: {
            return tr("Checkbox");
        }
        case LC_ActionDescriptorOptionType::Integer: {
            return tr("Integer");
        }
        case LC_ActionDescriptorOptionType::Double: {
            return tr("Decimal");
        }
        case LC_ActionDescriptorOptionType::Choice: {
            return tr("Choice");
        }
        case LC_ActionDescriptorOptionType::Point: {
            return tr("Coordinates");
        }
        case LC_ActionDescriptorOptionType::Text: {
            return tr("Text");
        }
    }
    return tr("Text");
}

QString LC_HelpHtmlFormatterActions::formatInvocationBox(const QString& actionId, const LC_ActionInvocationDescriptor& invocation,
                                                         const LC_HelpHtmlOptions& htmlOptions) {
    const bool inApp = (htmlOptions.m_mode == LC_HelpRenderMode::InApp);

    QString shortcutTrailing;
    if (inApp && !invocation.shortcutIsReadOnly) {
        const QString shortcutHint = tr("Click to assign keyboard shortcut");
        shortcutTrailing = QStringLiteral("<a href=\"customize://shortcut/%1\" title=\"%2\">%3</a>").arg(
            actionId.toHtmlEscaped(), shortcutHint.toHtmlEscaped(), tr("Assign...").toHtmlEscaped());
    }

    QString commandValueHtml;
    QString commandTrailing;
    if (!invocation.supportsCommand) {
        commandValueHtml = QStringLiteral("<span class=\"ph-none\">%1</span>").arg(tr("Not supported").toHtmlEscaped());
    }
    else {
        commandValueHtml = formatCommandsHtml(invocation);
        if (inApp) {
            const QString commandHint = tr("Click to configure command line aliases");
            commandTrailing = QStringLiteral("<a href=\"customize://command/%1\" title=\"%2\">%3</a>").arg(
                actionId.toHtmlEscaped(), commandHint.toHtmlEscaped(), tr("Configure...").toHtmlEscaped());
        }
    }

    const QList<LC_HelpKeyValueRow> rows = {
        {tr("Shortcut").toHtmlEscaped(), formatShortcutsHtml(invocation), shortcutTrailing},
        {tr("Command line").toHtmlEscaped(), commandValueHtml, commandTrailing}
    };

    return LC_HelpHtmlRenderer::renderKeyValueBox(QStringLiteral("doc-invocation"), rows, htmlOptions.m_compactLayout);
}

QString LC_HelpHtmlFormatterActions::formatStatusesSection(const LC_ActionDescriptor& descriptor, const QSet<int>& collapsedStatusIndices,
                                                           const LC_HelpHtmlOptions& htmlOptions) {
    const QList<LC_ActionDescriptorStatus>& statuses = descriptor.statuses();
    if (statuses.isEmpty()) {
        return QString();
    }

    const QString& actionId = descriptor.id();
    const bool inApp = (htmlOptions.m_mode == LC_HelpRenderMode::InApp);

    QString html = LC_HelpHtmlRenderer::renderSectionStart(
        QStringLiteral("%1-sec-statuses").arg(actionId), tr("Statuses"),
        tr("Interactive states the tool transitions through while active, with prompts and available actions in each state."));

    if (inApp && statuses.size() >= 2) {
        html += QStringLiteral(
            "<p class=\"status-controls\">" "<a href=\"toggle://statuses-expand-all\">%1</a> | "
            "<a href=\"toggle://statuses-collapse-all\">%2</a>" "</p>").arg(tr("Expand all").toHtmlEscaped(),
                                                                            tr("Collapse all").toHtmlEscaped());
    }

    html += QStringLiteral("<ul class=\"statuses-list\">");

    for (int i = 0; i < static_cast<int>(statuses.size()); ++i) {
        const LC_ActionDescriptorStatus& st = statuses.at(i);
        const bool isCollapsed = inApp && collapsedStatusIndices.contains(i);

        html += QStringLiteral("<li class=\"status-item\">");
        html += QStringLiteral("<a name=\"%1-sec-status-%2\"></a>").arg(actionId.toHtmlEscaped()).arg(i);

        if (inApp) {
            const QString toggleText = isCollapsed ? QStringLiteral("[+]") : QStringLiteral("[-]");
            html += QStringLiteral("<a class=\"status-toggle\" href=\"toggle://status-%1\">%2</a> ").arg(i).arg(toggleText.toHtmlEscaped());
        }

        html += QStringLiteral("<span class=\"status-name\">%1</span>").arg(st.status.toHtmlEscaped());

        const QString statusDescHtml = formatText(st.statusDescription);
        if (!statusDescHtml.isEmpty()) {
            html += QStringLiteral("<div class=\"status-description\">%1</div>").arg(statusDescHtml);
        }

        if (!isCollapsed) {
            const QString waitsForHtml = formatText(st.programWaitsFor);
            const QString whatYouSeeHtml = formatText(st.whatYouSee);

            QString canDoHtml;
            if (!st.whatYouCanDo.isEmpty()) {
                canDoHtml += QStringLiteral("<ul class=\"cell-list\">");
                for (const LC_CompoundString& item : st.whatYouCanDo) {
                    const QString itemHtml = formatText(item);
                    if (!itemHtml.isEmpty()) {
                        canDoHtml += QStringLiteral("<li>%1</li>").arg(itemHtml);
                    }
                }
                canDoHtml += QStringLiteral("</ul>");
            }

            if (htmlOptions.m_compactLayout) {
                html += QStringLiteral("<ul class=\"stacked-list\">");
                if (!waitsForHtml.isEmpty()) {
                    html += QStringLiteral("<li><strong>%1</strong><div class=\"stacked-block\">%2</div></li>").arg(
                        tr("Program waits for").toHtmlEscaped(), waitsForHtml);
                }
                if (!whatYouSeeHtml.isEmpty()) {
                    html += QStringLiteral("<li><strong>%1</strong><div class=\"stacked-block\">%2</div></li>").arg(
                        tr("What you see").toHtmlEscaped(), whatYouSeeHtml);
                }
                if (!canDoHtml.isEmpty()) {
                    html += QStringLiteral("<li><strong>%1</strong>%2</li>").arg(tr("What you can do").toHtmlEscaped(), canDoHtml);
                }
                html += QStringLiteral("</ul>");
            }
            else {
                html += QStringLiteral("<table class=\"data-table status-detail-table\" width=\"100%\"><tbody>");
                html += QStringLiteral(
                    "<tr><th class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%1</th>"
                    "<td align=\"left\" valign=\"top\">%2</td></tr>").arg(tr("Program waits for").toHtmlEscaped(), waitsForHtml);
                html += QStringLiteral(
                    "<tr><th class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%1</th>"
                    "<td align=\"left\" valign=\"top\">%2</td></tr>").arg(tr("What you see").toHtmlEscaped(), whatYouSeeHtml);
                html += QStringLiteral(
                    "<tr><th class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%1</th>"
                    "<td align=\"left\" valign=\"top\">%2</td></tr>").arg(tr("What you can do").toHtmlEscaped(), canDoHtml);
                html += QStringLiteral("</tbody></table>");
            }
        }

        html += QStringLiteral("</li>");
    }

    html += QStringLiteral("</ul>");
    return html;
}

QString LC_HelpHtmlFormatterActions::formatCommandsSection(const LC_ActionDescriptor& descriptor, const LC_HelpHtmlOptions& htmlOptions) {
    const QList<LC_ActionDescriptorCommand>& commands = descriptor.commands();
    if (commands.isEmpty()) {
        return QString();
    }

    const QString& actionId = descriptor.id();
    QString html = LC_HelpHtmlRenderer::renderSectionStart(
        QStringLiteral("%1-sec-commands").arg(actionId), tr("Commands"),
        tr("Keywords that can be typed in the command line while the tool is active."));

    if (htmlOptions.m_compactLayout) {
        QList<LC_HelpTableRow> rows;
        rows.reserve(commands.size());
        for (const LC_ActionDescriptorCommand& cmd : commands) {
            LC_HelpTableRow row;
            row.m_stackedTitleHtml = QStringLiteral("<code class=\"ph-command\">%1</code>").arg(cmd.command.toHtmlEscaped());
            if (!cmd.state.isEmpty()) {
                row.m_stackedTitleSuffixHtml = QStringLiteral(" <span class=\"stacked-meta\">(%1)</span>").arg(cmd.state.toHtmlEscaped());
            }
            const QString availableHtml = formatText(cmd.availableWhen);
            if (!availableHtml.isEmpty()) {
                row.m_stackedMetaHtml = QStringLiteral("<div class=\"stacked-meta\"><strong>%1:</strong> %2</div>").arg(
                    tr("Available when").toHtmlEscaped(), availableHtml);
            }
            const QString descHtml = formatText(cmd.description);
            if (!descHtml.isEmpty()) {
                row.m_stackedBodyHtml = QStringLiteral("<div class=\"stacked-block\">%1</div>").arg(descHtml);
            }
            rows.append(row);
        }
        html += LC_HelpHtmlRenderer::renderDataTable(QString(), {}, rows, true);
        return html;
    }

    const QList<LC_HelpTableColumn> columns = {
        {tr("Command").toHtmlEscaped(), true, 0},
        {tr("State").toHtmlEscaped(), false, 0},
        {tr("Available When").toHtmlEscaped(), false, 22},
        {tr("Description").toHtmlEscaped(), false, 0},
    };

    QList<LC_HelpTableRow> rows;
    rows.reserve(commands.size());
    for (const LC_ActionDescriptorCommand& cmd : commands) {
        LC_HelpTableRow row;
        row.m_cellsHtml = {
            QStringLiteral("<code class=\"ph-command\">%1</code>").arg(cmd.command.toHtmlEscaped()),
            cmd.state.toHtmlEscaped(),
            formatText(cmd.availableWhen),
            formatText(cmd.description),
        };
        rows.append(row);
    }

    html += LC_HelpHtmlRenderer::renderDataTable(QStringLiteral("data-table commands-table"), columns, rows, false);
    return html;
}

QString LC_HelpHtmlFormatterActions::formatOptionsSection(const LC_ActionDescriptor& descriptor, const LC_HelpHtmlOptions& htmlOptions) {
    const QList<LC_ActionDescriptorOption>& options = descriptor.options();
    if (options.isEmpty()) {
        return QString();
    }

    const QString& actionId = descriptor.id();
    QString html = LC_HelpHtmlRenderer::renderSectionStart(
        QStringLiteral("%1-sec-options").arg(actionId), tr("Tool Options"),
        tr("Interactive controls displayed in the Tool Options bar while the tool is active."));

    auto buildChoicesHtml = [](const LC_ActionDescriptorOption& opt) -> QString {
        if (opt.choices.isEmpty()) {
            return QString();
        }
        QStringList formatted;
        for (const QString& choice : opt.choices) {
            formatted.append(QStringLiteral("<span class=\"ph-choice\">%1</span>").arg(choice.toHtmlEscaped()));
        }
        return QStringLiteral("<div class=\"option-choices\"><strong>%1:</strong> %2</div>").arg(
            tr("Choices").toHtmlEscaped(), formatted.join(QStringLiteral(", ")));
    };

    if (htmlOptions.m_compactLayout) {
        QList<LC_HelpTableRow> rows;
        rows.reserve(options.size());
        for (const LC_ActionDescriptorOption& opt : options) {
            LC_HelpTableRow row;
            row.m_stackedTitleHtml = QStringLiteral("<span class=\"ph-option\">%1</span>").arg(opt.label.toHtmlEscaped());
            row.m_stackedTitleSuffixHtml = QStringLiteral(" <span class=\"stacked-meta\">(%1)</span>").arg(
                optionTypeLabel(opt.type).toHtmlEscaped());
            const QString descHtml = formatText(opt.description);
            if (!descHtml.isEmpty()) {
                row.m_stackedBodyHtml = QStringLiteral("<div class=\"stacked-block\">%1</div>").arg(descHtml);
            }
            row.m_stackedBodyHtml += buildChoicesHtml(opt);
            rows.append(row);
        }
        html += LC_HelpHtmlRenderer::renderDataTable(QString(), {}, rows, true);
        return html;
    }

    const QList<LC_HelpTableColumn> columns = {
        {tr("Option").toHtmlEscaped(), true, 0},
        {tr("Type").toHtmlEscaped(), true, 0},
        {tr("Description").toHtmlEscaped(), false, 0},
    };

    QList<LC_HelpTableRow> rows;
    rows.reserve(options.size());
    for (const LC_ActionDescriptorOption& opt : options) {
        LC_HelpTableRow row;
        row.m_cellsHtml = {
            QStringLiteral("<span class=\"ph-option\">%1</span>").arg(opt.label.toHtmlEscaped()),
            optionTypeLabel(opt.type).toHtmlEscaped(),
            formatText(opt.description) + buildChoicesHtml(opt),
        };
        rows.append(row);
    }

    html += LC_HelpHtmlRenderer::renderDataTable(QStringLiteral("data-table options-table"), columns, rows, false);
    return html;
}

bool LC_HelpHtmlFormatterActions::isActionVisibleInHelp(const LC_ActionDescriptor& descriptor) {
    return !descriptor.capabilities().testFlag(ActionNotVisibleInHelp);
}

int LC_HelpHtmlFormatterActions::visibleActionsInGroupTreeCount(const LC_ActionDescriptorRegistryBase& registry,
                                                                const QString& groupId) {
    int count = 0;
    for (const QString& actionId : registry.actionsOfGroupTree(groupId)) {
        const LC_ActionDescriptor* desc = registry.find(actionId);
        if (desc != nullptr && isActionVisibleInHelp(*desc)) {
            ++count;
        }
    }
    return count;
}

bool LC_HelpHtmlFormatterActions::hasVisibleActionsInGroupTree(const LC_ActionDescriptorRegistryBase& registry,
                                                               const QString& groupId) {
    for (const QString& actionId : registry.actionsOfGroupTree(groupId)) {
        const LC_ActionDescriptor* desc = registry.find(actionId);
        if (desc != nullptr && isActionVisibleInHelp(*desc)) {
            return true;
        }
    }
    return false;
}

bool LC_HelpHtmlFormatterActions::isGroupVisible(const LC_ActionDescriptorRegistryBase& registry, const LC_ActionGroupDescriptor* group,
                                                 bool showEmptyGroups) {
    if (group == nullptr) {
        return false;
    }
    return showEmptyGroups || hasVisibleActionsInGroupTree(registry, group->id());
}

QList<const LC_ActionGroupDescriptor*> LC_HelpHtmlFormatterActions::visibleChildGroups(
    const LC_ActionDescriptorRegistryBase& registry, const QString& groupId, bool showEmptyGroups) {
    QList<const LC_ActionGroupDescriptor*> visible;
    for (const LC_ActionGroupDescriptor* child : registry.childGroups(groupId)) {
        if (isGroupVisible(registry, child, showEmptyGroups)) {
            visible.append(child);
        }
    }
    return visible;
}

QList<const LC_ActionDescriptor*> LC_HelpHtmlFormatterActions::sortedActionsInGroup(const LC_ActionDescriptorRegistryBase& registry,
                                                                                    const QString& groupId) {
    QList<const LC_ActionDescriptor*> actions;
    for (const QString& actionId : registry.actionsOfGroup(groupId)) {
        const LC_ActionDescriptor* desc = registry.find(actionId);
        if (desc != nullptr && isActionVisibleInHelp(*desc)) {
            actions.append(desc);
        }
    }

    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(actions.begin(), actions.end(), [&collator](const LC_ActionDescriptor* a, const LC_ActionDescriptor* b) {
        const QString nameA = a->ui().displayName.isEmpty() ? a->id() : a->ui().displayName;
        const QString nameB = b->ui().displayName.isEmpty() ? b->id() : b->ui().displayName;
        const int cmp = collator.compare(nameA, nameB);
        if (cmp != 0) {
            return cmp < 0;
        }
        return a->id() < b->id();
    });
    return actions;
}

QString LC_HelpHtmlFormatterActions::renderUndocumentedActionDocument(RS2::ActionType actionType, const QString& displayName,
                                                                      const QString& iconPath,
                                                                      const LC_ActionInvocationDescriptor& invocation,
                                                                      const QPalette& palette, const LC_HelpHtmlOptions& htmlOptions,
                                                                      const LC_HelpNavLinks& navLinks) {
    const QString resolvedTitle = displayName.isEmpty() ? tr("Tool (%1)").arg(static_cast<int>(actionType)) : displayName;
    const QString idText = invocation.actionId.isEmpty() ? QString::number(static_cast<int>(actionType)) : invocation.actionId;

    auto subtitleHtml = QStringLiteral("<div class=\"doc-action-id\">%1: <code>%2</code></div>").arg(
        tr("Action").toHtmlEscaped(), idText.toHtmlEscaped());

    QString body = LC_HelpHtmlRenderer::renderHeader(iconPath, LC_HelpHtmlRenderer::titleIconSizePx(htmlOptions), resolvedTitle,
                                                     subtitleHtml, QString(),
                                                     (htmlOptions.m_mode == LC_HelpRenderMode::InApp)
                                                         ? buildBacklinkHtml(QStringLiteral("home"), tr("Home"))
                                                         : QString());

    body += formatInvocationBox(idText, invocation, htmlOptions);
    body += LC_HelpHtmlRenderer::renderNotice(tr("Detailed documentation is not yet available for this tool."));
    if (htmlOptions.m_mode == LC_HelpRenderMode::InApp) {
        body += LC_HelpHtmlRenderer::renderBottomNav(navLinks);
    }

    const QString css = buildStylesheet(palette, htmlOptions);
    return LC_HelpHtmlRenderer::wrapHtmlDocument(resolvedTitle, css, QStringLiteral("action-doc"), body);
}

QString LC_HelpHtmlFormatterActions::formatText(const LC_CompoundString& text) {
    /*
     * Action descriptors never carry links (LC_ActionDescriptor::validate() rejects
     * them), so the in-app link mode is the only one that can be reached here.
     */
    return LC_HelpHtmlRenderer::formatRichText(text, LC_HelpRenderMode::InApp);
}

QString LC_HelpHtmlFormatterActions::formatShortcutsHtml(const LC_ActionInvocationDescriptor& invocation) {
    if (!invocation.hasShortcut()) {
        return LC_HelpHtmlRenderer::formatShortcutHtml(QString(), tr("Not Assigned"));
    }
    return LC_HelpHtmlRenderer::formatShortcutHtml(invocation.shortcutText, tr("Not Assigned"));
}

QString LC_HelpHtmlFormatterActions::formatCommandsHtml(const LC_ActionInvocationDescriptor& invocation) {
    QStringList triggers = invocation.commandAliases;
    if (triggers.isEmpty() && invocation.hasCommand()) {
        triggers.append(invocation.command);
    }
    if (invocation.hasKeycode() && !triggers.contains(invocation.keycode, Qt::CaseInsensitive)) {
        triggers.append(invocation.keycode);
    }
    return formatTagList(triggers, QStringLiteral("code"), QStringLiteral("ph-command"), tr("None"));
}

QString LC_HelpHtmlFormatterActions::renderGroupDocument(const LC_ActionDescriptorRegistryBase& registry,
                                                         const LC_ActionGroupDescriptor& group, const QPalette& palette,
                                                         const LC_HelpHtmlOptions& htmlOptions,
                                                         const LC_HelpBrowserWidgetOptions& actionOptions,
                                                         const InvocationResolverFn& invocationResolver, const LC_HelpNavLinks& navLinks) {
    const QString body = renderGroupBodyFragment(registry, group, htmlOptions, invocationResolver, navLinks);
    return LC_HelpHtmlRenderer::wrapStyledInAppDocument(group.title(), body, palette, htmlOptions);
}

QString LC_HelpHtmlFormatterActions::renderGroupBodyFragment(const LC_ActionDescriptorRegistryBase& registry,
                                                             const LC_ActionGroupDescriptor& group, const LC_HelpHtmlOptions& htmlOptions,
                                                             const InvocationResolverFn& invocationResolver,
                                                             const LC_HelpNavLinks& navLinks) {
    /*
     * One body for both the docked browser and the PDF chunks. headerIconSizePx()
     * equals titleIconSizePx() in-app and switches to the print icon size for PDF,
     * so neither page kind changes its header by sharing this code.
     */
    const bool inApp = (htmlOptions.m_mode == LC_HelpRenderMode::InApp);
    const bool hierarchicalLinks = htmlOptions.usesHierarchicalLinks();
    QString body;
    body += QStringLiteral("<a name=\"group-%1\"></a>").arg(group.id().toHtmlEscaped());

    QString backlinkHtml;
    if (inApp || (hierarchicalLinks && htmlOptions.m_includePdfNavLinks)) {
        const LC_ActionGroupDescriptor* parentGroup = findParentGroup(registry, group.id());
        if (parentGroup != nullptr) {
            backlinkHtml = buildBacklinkHtml(QStringLiteral("group:%1").arg(parentGroup->id()), parentGroup->title());
        }
        else {
            backlinkHtml = buildBacklinkHtml(QStringLiteral("home"), tr("Home"));
        }
    }

    const int treeCount = visibleActionsInGroupTreeCount(registry, group.id());
    auto subtitleHtml = QStringLiteral("<div class=\"doc-action-id\">%1</div>").arg(
        tr("%1 documented tools").arg(treeCount).toHtmlEscaped());

    body += LC_HelpHtmlRenderer::renderHeader(group.icon(), LC_HelpHtmlRenderer::headerIconSizePx(htmlOptions), group.title(), subtitleHtml,
                                              QString(), backlinkHtml);

    if (!group.description().isEmpty()) {
        body += QStringLiteral("<p class=\"doc-summary\">%1</p>").arg(group.description().toHtmlEscaped());
    }

    if (treeCount == 0) {
        body += LC_HelpHtmlRenderer::renderNotice(tr("No actions are documented in this category yet."));
    }

    const QList<const LC_ActionGroupDescriptor*> visibleChildren = visibleChildGroups(
        registry, group.id(), LC_HelpBrowserWidgetOptions::SHOW_EMPTY_GROUPS);
    body += renderGroupSubcategoriesSection(visibleChildren, htmlOptions);

    const QList<const LC_ActionDescriptor*> directActions = sortedActionsInGroup(registry, group.id());
    body += renderGroupToolsSection(directActions, htmlOptions, invocationResolver, [](const LC_ActionInvocationDescriptor& inv) {
                                        return formatShortcutsHtml(inv);
                                    }, [](const LC_ActionInvocationDescriptor& inv) {
                                        return formatCommandsHtml(inv);
                                    });

    if (inApp || (hierarchicalLinks && htmlOptions.m_includePdfNavLinks)) {
        body += LC_HelpHtmlRenderer::renderBottomNav(navLinks);
    }

    return body;
}

QString LC_HelpHtmlFormatterActions::formatAboutSection(const QString& actionId, const QString& aboutGoal, const QString& aboutUsedFor,
                                                        const QString& aboutResults) {
    if (aboutGoal.isEmpty() && aboutUsedFor.isEmpty() && aboutResults.isEmpty()) {
        return QString();
    }

    QString html = LC_HelpHtmlRenderer::renderSectionStart(
        QStringLiteral("%1-sec-about").arg(actionId), tr("About"),
        tr("Overview of what the tool does, its typical use cases, and expected outcome."));
    html += QStringLiteral("<div class=\"about-list\">");
    if (!aboutGoal.isEmpty()) {
        html += QStringLiteral("<div class=\"about-item\"><strong>%1:</strong> %2</div>").arg(tr("Goal").toHtmlEscaped(), aboutGoal);
    }
    if (!aboutUsedFor.isEmpty()) {
        html += QStringLiteral("<div class=\"about-item\"><strong>%1:</strong> %2</div>").arg(tr("Used for").toHtmlEscaped(), aboutUsedFor);
    }
    if (!aboutResults.isEmpty()) {
        html += QStringLiteral("<div class=\"about-item\"><strong>%1:</strong> %2</div>").arg(tr("Results").toHtmlEscaped(), aboutResults);
    }
    html += QStringLiteral("</div>");
    return html;
}

QString LC_HelpHtmlFormatterActions::formatHowToSection(const LC_ActionDescriptor& descriptor) {
    if (descriptor.howTo().isEmpty()) {
        return QString();
    }

    QString html = LC_HelpHtmlRenderer::renderSectionStart(
        QStringLiteral("%1-sec-how-to-use").arg(descriptor.id()), tr("How to Use"),
        tr("Step-by-step workflow from activating the tool to completing or canceling the operation."));
    html += QStringLiteral("<ol class=\"howto-list\">");
    for (const LC_NamedDescription& step : descriptor.howTo()) {
        const QString stepDesc = formatText(step.description);
        html += QStringLiteral("<li><strong>%1</strong>").arg(step.name.toHtmlEscaped());
        if (!stepDesc.isEmpty()) {
            html += QStringLiteral(" &mdash; %1").arg(stepDesc);
        }
        html += QStringLiteral("</li>");
    }
    html += QStringLiteral("</ol>");
    return html;
}

QString LC_HelpHtmlFormatterActions::formatResultsSection(const QString& actionId, const QString& resultsDesc,
                                                          const QString& resultsFeedback) {
    if (resultsDesc.isEmpty() && resultsFeedback.isEmpty()) {
        return QString();
    }

    QString html = LC_HelpHtmlRenderer::renderSectionStart(
        QStringLiteral("%1-sec-results").arg(actionId), tr("Results"),
        tr("Entities created in the drawing and feedback displayed by the user interface."));

    if (!resultsDesc.isEmpty()) {
        html += QStringLiteral("<p class=\"results-description\">%1</p>").arg(resultsDesc);
    }
    if (!resultsFeedback.isEmpty()) {
        html += QStringLiteral("<p class=\"results-feedback\"><strong>%1:</strong> %2</p>").arg(
            tr("Feedback").toHtmlEscaped(), resultsFeedback);
    }
    return html;
}

QString LC_HelpHtmlFormatterActions::formatTipsSection(const LC_ActionDescriptor& descriptor) {
    if (descriptor.tips().isEmpty()) {
        return QString();
    }

    QString html = LC_HelpHtmlRenderer::renderSectionStart(
        QStringLiteral("%1-sec-tips").arg(descriptor.id()), tr("Tips"),
        tr("Helpful shortcuts, constraints, and behavior nuances for efficient use."));

    html += QStringLiteral("<ul class=\"tips-list\">");
    for (const LC_CompoundString& tip : descriptor.tips()) {
        const QString tipHtml = formatText(tip);
        if (!tipHtml.isEmpty()) {
            html += QStringLiteral("<li>%1</li>").arg(tipHtml);
        }
    }
    html += QStringLiteral("</ul>");
    return html;
}

QString LC_HelpHtmlFormatterActions::formatRelatedSection(const QString& actionId,
                                                          const QList<const LC_ActionDescriptor*>& relatedDescriptors,
                                                          const LC_HelpHtmlOptions& htmlOptions) {
    if (relatedDescriptors.isEmpty()) {
        return QString();
    }

    const bool inApp = (htmlOptions.m_mode == LC_HelpRenderMode::InApp);

    QString html = LC_HelpHtmlRenderer::renderSectionStart(
        QStringLiteral("%1-sec-related").arg(actionId), tr("Related Tools"), tr("Tools with similar or complementary functionality."));

    const bool hierarchicalLinks = htmlOptions.usesHierarchicalLinks();
    const int iconPx = LC_HelpHtmlRenderer::inlineIconSizePx(htmlOptions);

    QList<LC_HelpIconListItem> items;
    items.reserve(relatedDescriptors.size());
    for (const LC_ActionDescriptor* relDesc : relatedDescriptors) {
        const QString relTitle = relDesc->ui().displayName.isEmpty() ? relDesc->id() : relDesc->ui().displayName;
        const QString href = hierarchicalLinks
                                 ? QStringLiteral("action-help:%1").arg(relDesc->id().toHtmlEscaped())
                                 : QStringLiteral("#%1").arg(relDesc->id().toHtmlEscaped());
        QString content = QStringLiteral("<a href=\"%1\">%2</a>").arg(href, relTitle.toHtmlEscaped());
        if (!relDesc->ui().description.isEmpty()) {
            content += QStringLiteral(" &mdash; %1").arg(relDesc->ui().description.toHtmlEscaped());
        }
        items.append({relDesc->ui().icon, iconPx, content});
    }

    html += LC_HelpHtmlRenderer::renderIconList(items);
    return html;
}

QString LC_HelpHtmlFormatterActions::renderActionBodyFragment(const LC_ActionDescriptor& descriptor,
                                                              const LC_ActionInvocationDescriptor& invocation,
                                                              const LC_ActionDescriptorRegistryBase& registry,
                                                              const QSet<int>& collapsedStatusIndices,
                                                              const LC_HelpHtmlOptions& htmlOptions,
                                                              const LC_HelpBrowserWidgetOptions& actionOptions,
                                                              const QString& pdfBackLinksHtml, bool canTriggerAction,
                                                              const LC_HelpNavLinks& navLinks) {
    const QString& actionId = descriptor.id();
    const QString title = descriptor.ui().displayName.isEmpty() ? actionId : descriptor.ui().displayName;
    const bool inApp = (htmlOptions.m_mode == LC_HelpRenderMode::InApp);
    const bool hierarchicalLinks = htmlOptions.usesHierarchicalLinks();

    QString body;
    if (inApp || htmlOptions.m_multiPageHtml) {
        body += LC_HelpHtmlRenderer::renderPageAnchor(actionId);
    }

    QString trailingActionHtml;
    if (inApp && actionOptions.m_showRunToolLink) {
        if (canTriggerAction) {
            const QString runTooltip = tr("Run \"%1\" command").arg(title);
            trailingActionHtml = QStringLiteral("<a href=\"run-action://action/%1\" title=\"%2\">%3</a>").arg(
                actionId.toHtmlEscaped(), runTooltip.toHtmlEscaped(), tr("Run Tool").toHtmlEscaped());
        }
        else {
            const QString disabledTooltip = tr("%1 cannot be run in the current context").arg(title);
            trailingActionHtml = QStringLiteral("<span class=\"doc-action-disabled\" title=\"%1\">%2</span>").arg(
                disabledTooltip.toHtmlEscaped(), tr("Run Tool").toHtmlEscaped());
        }
    }

    QString backlinkHtml;
    if (inApp || htmlOptions.m_includePdfNavLinks) {
        const LC_ActionGroupDescriptor* parentGroup = registry.findGroup(descriptor.getGroup());
        if (parentGroup != nullptr) {
            const QString backHref = hierarchicalLinks
                                         ? QStringLiteral("group:%1").arg(parentGroup->id())
                                         : QStringLiteral("#group-%1").arg(parentGroup->id());
            backlinkHtml = buildBacklinkHtml(backHref, parentGroup->title());
        }
        else if (hierarchicalLinks) {
            backlinkHtml = buildBacklinkHtml(QStringLiteral("home"), tr("Home"));
        }
    }

    const QString subtitleHtml = QStringLiteral("<div class=\"doc-action-id\">%1: <code>%2</code></div>").arg(
        tr("ID").toHtmlEscaped(), actionId.toHtmlEscaped());
    body += LC_HelpHtmlRenderer::renderHeader(descriptor.ui().icon, LC_HelpHtmlRenderer::headerIconSizePx(htmlOptions), title, subtitleHtml,
                                              trailingActionHtml, backlinkHtml);

    if (!descriptor.ui().description.isEmpty()) {
        body += QStringLiteral("<p class=\"doc-summary\">%1</p>").arg(descriptor.ui().description.toHtmlEscaped());
    }

    if (actionOptions.m_includeInvocation) {
        body += formatInvocationBox(actionId, invocation, htmlOptions);
    }

    const QString aboutGoal = formatText(descriptor.about().goal);
    const QString aboutUsedFor = formatText(descriptor.about().usedFor);
    const QString aboutResults = formatText(descriptor.about().results);
    const QString resultsDesc = formatText(descriptor.results().description);
    const QString resultsFeedback = formatText(descriptor.results().feedback);
    const QList<const LC_ActionDescriptor*> relatedDescriptors = actionOptions.m_showRelatedActions
                                                                     ? collectRelatedDescriptors(descriptor, registry)
                                                                     : QList<const LC_ActionDescriptor*>{};

    if (actionOptions.m_includeToc) {
        QList<LC_HelpTocEntry> tocEntries;
        if (!aboutGoal.isEmpty() || !aboutUsedFor.isEmpty() || !aboutResults.isEmpty()) {
            tocEntries.append({QStringLiteral("%1-sec-about").arg(actionId), tr("About")});
        }
        if (!descriptor.howTo().isEmpty()) {
            tocEntries.append({QStringLiteral("%1-sec-how-to-use").arg(actionId), tr("How to Use")});
        }
        if (!descriptor.statuses().isEmpty()) {
            tocEntries.append({QStringLiteral("%1-sec-statuses").arg(actionId), tr("Statuses")});
        }
        if (!descriptor.commands().isEmpty()) {
            tocEntries.append({QStringLiteral("%1-sec-commands").arg(actionId), tr("Commands")});
        }
        if (!descriptor.options().isEmpty()) {
            tocEntries.append({QStringLiteral("%1-sec-options").arg(actionId), tr("Tool Options")});
        }
        if (!resultsDesc.isEmpty() || !resultsFeedback.isEmpty()) {
            tocEntries.append({QStringLiteral("%1-sec-results").arg(actionId), tr("Results")});
        }
        if (!descriptor.tips().isEmpty()) {
            tocEntries.append({QStringLiteral("%1-sec-tips").arg(actionId), tr("Tips")});
        }
        if (!relatedDescriptors.isEmpty()) {
            tocEntries.append({QStringLiteral("%1-sec-related").arg(actionId), tr("Related Tools")});
        }
        body += LC_HelpHtmlRenderer::renderToc(tr("Contents"), tocEntries);
    }

    body += formatAboutSection(actionId, aboutGoal, aboutUsedFor, aboutResults);
    body += formatHowToSection(descriptor);
    body += formatStatusesSection(descriptor, collapsedStatusIndices, htmlOptions);
    body += formatCommandsSection(descriptor, htmlOptions);
    body += formatOptionsSection(descriptor, htmlOptions);
    body += formatResultsSection(actionId, resultsDesc, resultsFeedback);
    body += formatTipsSection(descriptor);
    body += formatRelatedSection(actionId, relatedDescriptors, htmlOptions);

    body += LC_HelpHtmlRenderer::renderFooterNav(pdfBackLinksHtml, htmlOptions, navLinks);

    return body;
}

LC_HelpPdfChunk LC_HelpHtmlFormatterActions::buildGroupHeaderPdfChunk(const LC_ActionGroupDescriptor& group, int depth,
                                                                      const LC_HelpHtmlOptions& htmlOptions, bool breakBefore) {
    const bool isChapter = (depth == 0);
    const int groupIconPx = isChapter
                                ? LC_HelpHtmlRenderer::titleIconSizePx(htmlOptions)
                                : LC_HelpHtmlRenderer::subgroupIconSizePx(htmlOptions);

    QString html = LC_HelpHtmlRenderer::renderPdfAnchorBlock(QStringLiteral("group-%1").arg(group.id()), breakBefore);
    html += LC_HelpHtmlRenderer::renderPdfGroupHeader(group.icon(), groupIconPx, group.title(), group.description(), isChapter);

    return {group.title(), html, breakBefore};
}

LC_HelpPdfChunk LC_HelpHtmlFormatterActions::buildGroupOverviewPdfChunk(const LC_ActionDescriptorRegistryBase& registry,
                                                                        const LC_ActionGroupDescriptor& group,
                                                                        const LC_HelpExportOptions& pdfOptions,
                                                                        const LC_HelpHtmlOptions& htmlOptions,
                                                                        const InvocationResolverFn& invocationResolver, bool breakBefore) {
    QString html = LC_HelpHtmlRenderer::renderPdfAnchorBlock(QStringLiteral("group-%1").arg(group.id()), breakBefore);
    html += renderGroupBodyFragment(registry, group, htmlOptions, invocationResolver, LC_HelpNavLinks{});
    html += LC_HelpHtmlRenderer::renderPdfBackLinksHtml(htmlOptions.m_includePdfNavLinks, pdfOptions.m_includeToc, QString(), QString());

    return {group.title(), html, breakBefore};
}

LC_HelpPdfChunk LC_HelpHtmlFormatterActions::buildActionPdfChunk(const LC_ActionDescriptorRegistryBase& registry,
                                                                 const LC_ActionDescriptor& descriptor,
                                                                 const LC_ActionInvocationDescriptor& invocation,
                                                                 const LC_HelpExportOptions& pdfOptions,
                                                                 const LC_HelpBrowserWidgetOptions& actionOptions,
                                                                 const LC_HelpHtmlOptions& htmlOptions, const QString& parentPageId,
                                                                 const QString& parentTitle, bool breakBefore) {
    LC_HelpBrowserWidgetOptions pdfActionOptions = actionOptions;
    pdfActionOptions.m_includeInvocation = pdfOptions.m_includeInvocation;
    pdfActionOptions.m_includeToc = pdfOptions.m_includeActionToc;
    pdfActionOptions.m_showRelatedActions = pdfOptions.m_showRelatedActions;
    pdfActionOptions.m_showRunToolLink = false;

    QString html = LC_HelpHtmlRenderer::renderPdfAnchorBlock(descriptor.id(), breakBefore);

    const QString parentAnchor = LC_HelpHtmlRenderer::pageAnchorId(parentPageId);
    const QString backLinksHtml = LC_HelpHtmlRenderer::renderPdfBackLinksHtml(htmlOptions.m_includePdfNavLinks, pdfOptions.m_includeToc,
                                                                              parentAnchor, parentTitle);

    const QSet<int> noCollapsedStatuses;
    html += renderActionBodyFragment(descriptor, invocation, registry, noCollapsedStatuses, htmlOptions, pdfActionOptions, backLinksHtml);

    const QString actionLabel = descriptor.ui().displayName.isEmpty() ? descriptor.id() : descriptor.ui().displayName;
    return {actionLabel, html, breakBefore};
}

LC_HelpPdfChunk LC_HelpHtmlFormatterActions::buildUndocumentedActionPdfChunk(RS2::ActionType actionType,
                                                                             const LC_HelpExportOptions& pdfOptions,
                                                                             const LC_HelpBrowserWidgetOptions& actionOptions,
                                                                             const LC_HelpHtmlOptions& htmlOptions, bool breakBefore) {
    const QString title = tr("Tool (%1)").arg(static_cast<int>(actionType));
    LC_ActionInvocationDescriptor inv;
    inv.actionType = actionType;

    QString html = LC_HelpHtmlRenderer::renderHeader(QString(), LC_HelpHtmlRenderer::headerIconSizePx(htmlOptions), title,
                                                     QStringLiteral("<div class=\"doc-action-id\">%1: <code>%2</code></div>").arg(
                                                         tr("Action").toHtmlEscaped(), QString::number(static_cast<int>(actionType))));

    const bool includeInvocation = pdfOptions.m_includeInvocation && actionOptions.m_includeInvocation;
    if (includeInvocation || pdfOptions.m_includeInvocation) {
        html += formatInvocationBox(QString::number(static_cast<int>(actionType)), inv, htmlOptions);
    }
    html += LC_HelpHtmlRenderer::renderNotice(tr("Detailed documentation is not yet available for this tool."));
    return {title, html, breakBefore};
}
