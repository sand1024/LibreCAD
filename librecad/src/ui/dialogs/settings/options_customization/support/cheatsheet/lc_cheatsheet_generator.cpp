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

#include "lc_cheatsheet_generator.h"

#include <algorithm>
#include <functional>
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QCollator>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QMap>
#include <QMessageBox>
#include <QPainter>
#include <QPrinter>
#include <QRegularExpression>
#include <QSet>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCursor>

#include "lc_action.h"
#include "lc_commands_tree_item.h"
#include "lc_commands_tree_model.h"
#include "lc_help_html_renderer.h"
#include "lc_printable_html.h"
#include "lc_print_export_helper.h"
#include "lc_progress_dialog.h"
#include "lc_shortcut_tree_item.h"
#include "lc_shortcuts_tree_model.h"
#include "lc_wait_cursor_guard.h"
#include "main.h"

namespace {
    constexpr qreal PACKED_PAGE_SAFETY_MARGIN_PX = 20.0;

    class LC_CheatsheetHtmlHelper {
    public:
        static QString cleanPlainText(const QString& raw, QTextDocument* scratchDoc = nullptr) {
            if (raw.isEmpty()) {
                return QString();
            }

            QString text = raw;
            static const QRegularExpression htmlTagOrEntityRe(QStringLiteral("<[^>]+>|&(?:#\\d+|#x[0-9a-fA-F]+|[a-zA-Z]+);"));
            if (htmlTagOrEntityRe.match(text).hasMatch()) {
                if (scratchDoc != nullptr) {
                    scratchDoc->setHtml(text);
                    text = scratchDoc->toPlainText();
                }
                else {
                    QTextDocument doc;
                    doc.setHtml(text);
                    text = doc.toPlainText();
                }
            }

            text.replace(QChar(0x00A0), QLatin1Char(' '));
            text.replace(QStringLiteral("&nbsp;"), QStringLiteral(" "), Qt::CaseInsensitive);
            text.replace(QStringLiteral("nbsp;"), QStringLiteral(" "), Qt::CaseInsensitive);

            return text.simplified();
        }

        static QString cleanDescription(const QString& rawDesc, const QString& actionName, const QString& shortcut = QString(),
                                        QTextDocument* scratchDoc = nullptr) {
            QString desc = cleanPlainText(rawDesc, scratchDoc);
            const QString cleanName = cleanPlainText(actionName, scratchDoc);
            if (desc.isEmpty() || desc.compare(cleanName, Qt::CaseInsensitive) == 0) {
                return QString();
            }

            if (!shortcut.isEmpty()) {
                const QString cleanShortcut = cleanPlainText(shortcut);
                if (desc.endsWith(cleanShortcut, Qt::CaseInsensitive)) {
                    desc.chop(cleanShortcut.length());
                    desc = desc.trimmed();
                }
            }

            if (desc.startsWith(cleanName + QStringLiteral(":"), Qt::CaseInsensitive)) {
                desc = desc.mid(cleanName.length() + 1).trimmed();
            }
            else if (desc.startsWith(cleanName + QStringLiteral(" -"), Qt::CaseInsensitive)) {
                desc = desc.mid(cleanName.length() + 2).trimmed();
            }
            else if (desc.startsWith(cleanName + QStringLiteral(" —"), Qt::CaseInsensitive)) {
                desc = desc.mid(cleanName.length() + 2).trimmed();
            }

            if (desc.isEmpty() || desc.compare(cleanName, Qt::CaseInsensitive) == 0) {
                return QString();
            }

            desc[0] = desc[0].toUpper();
            return desc;
        }

        static QString iconCell(const QString& iconUrl) {
            if (iconUrl.isEmpty()) {
                return QStringLiteral("<td class=\"icon-col\" width=\"22\" valign=\"middle\"></td>");
            }
            return QStringLiteral(
                "<td class=\"icon-col\" width=\"22\" valign=\"middle\">"
                "<img src=\"%1\" width=\"18\" height=\"18\" style=\"vertical-align: middle;\"></td>").arg(iconUrl.toHtmlEscaped());
        }

        static QString actionCell(const QString& rawName, const QString& groupNameSuffix = QString()) {
            const QString name = cleanPlainText(rawName);
            QString cellContent = QStringLiteral("<span class=\"action-name\" style=\"vertical-align: middle;\">%1</span>").arg(
                name.toHtmlEscaped());

            if (!groupNameSuffix.isEmpty()) {
                cellContent += QStringLiteral("&nbsp;<span class=\"continued-text\">(%1)</span>").arg(
                    cleanPlainText(groupNameSuffix).toHtmlEscaped());
            }

            return QStringLiteral("<td class=\"action-cell\" width=\"100%\" valign=\"middle\">%1</td>").arg(cellContent);
        }

        static QString shortcutBadgeCell(const QString& shortcutText) {
            const QString clean = cleanPlainText(shortcutText);
            if (clean.isEmpty() || clean == QStringLiteral("—")) {
                return QStringLiteral(
                    "<td align=\"right\" valign=\"middle\" class=\"trigger-cell\" width=\"1%\" nowrap>"
                    "<span class=\"empty-badge\">—</span></td>");
            }
            return QStringLiteral(
                "<td align=\"right\" valign=\"middle\" class=\"trigger-cell\" width=\"1%\" nowrap>"
                "<span class=\"keycap\" style=\"vertical-align: middle;\">%1</span></td>").arg(clean.toHtmlEscaped());
        }

        static QString itemRow(const QString& iconCellHtml, const QString& actionCellHtml, const QString& triggerCellHtml,
                               const QString& aliasSubRowHtml, const QString& descSubRowHtml) {
            const bool hasAlias = !aliasSubRowHtml.isEmpty();
            const bool hasDesc = !descSubRowHtml.isEmpty();
            const QString row1Class = (!hasAlias && !hasDesc) ? QStringLiteral("item-row item-end") : QStringLiteral("item-row");

            QString rowHtml;
            rowHtml += QStringLiteral("<tr class=\"%1\">").arg(row1Class);
            rowHtml += iconCellHtml;
            rowHtml += actionCellHtml;
            rowHtml += triggerCellHtml;
            rowHtml += QStringLiteral("</tr>");

            if (hasAlias) {
                rowHtml += aliasSubRowHtml;
            }

            if (hasDesc) {
                rowHtml += descSubRowHtml;
            }

            return rowHtml;
        }

        static QString plainTriggerCell(const QString& triggerText) {
            const QString clean = cleanPlainText(triggerText);
            if (clean.isEmpty() || clean == QStringLiteral("—")) {
                return QStringLiteral(
                    "<td align=\"right\" valign=\"middle\" class=\"trigger-cell\" width=\"1%\" nowrap>"
                    "<span class=\"empty-badge\">—</span></td>");
            }
            return QStringLiteral(
                "<td align=\"right\" valign=\"middle\" class=\"trigger-cell\" width=\"1%\" nowrap>"
                "<span class=\"cmd-trigger\" style=\"vertical-align: middle;\">%1</span></td>").arg(clean.toHtmlEscaped());
        }

        static QString cmdAliasSubRow(const QStringList& aliases, int colSpan, bool isEnd) {
            if (aliases.isEmpty()) {
                return QString();
            }
            const QString rowClass = isEnd ? QStringLiteral("cmd-alias-row item-end") : QStringLiteral("cmd-alias-row");
            return QStringLiteral(
                "<tr class=\"%1\"><td></td><td colspan=\"%2\" align=\"right\" class=\"cmd-alias-cell\">"
                "<span class=\"cmd-alias-text\">%3</span></td></tr>").arg(rowClass).arg(colSpan).arg(
                aliases.join(QStringLiteral(", ")).toHtmlEscaped());
        }

        static QString descSubRow(const QString& desc, int colSpan) {
            if (desc.isEmpty()) {
                return QString();
            }
            return QStringLiteral(
                    "<tr class=\"desc-row item-end\"><td></td><td colspan=\"%1\" class=\"action-desc\" valign=\"top\">%2</td></tr>").
                   arg(colSpan).arg(desc.toHtmlEscaped());
        }

        static QString categoryHeaderRow(const QString& title, const QString& iconUrl, int colSpan, bool isContinuation,
                                         const QString& anchorId = QString()) {
            if (title.isEmpty()) {
                return QString();
            }

            QString iconHtml;
            if (!iconUrl.isEmpty()) {
                iconHtml = QStringLiteral("<img src=\"%1\" width=\"12\" height=\"12\" style=\"vertical-align: middle;\">&nbsp;").arg(
                    iconUrl.toHtmlEscaped());
            }

            QString titleHtml = cleanPlainText(title).toHtmlEscaped();
            if (!isContinuation && !anchorId.isEmpty()) {
                titleHtml = QStringLiteral("<a name=\"%1\">%2</a>").arg(anchorId.toHtmlEscaped(), titleHtml);
            }
            if (isContinuation) {
                titleHtml += QStringLiteral("&nbsp;<span class=\"continued-text\">%1</span>").arg(
                    LC_CheatsheetGenerator::tr("(Continued)").toHtmlEscaped());
            }

            return QStringLiteral("<tr class=\"category-header-row\"><td colspan=\"%1\" class=\"category-header-cell\">%2%3</td></tr>").
                   arg(colSpan).arg(iconHtml, titleHtml);
        }
    };

    struct LC_CheatsheetItemData {
        QString m_name;
        QString m_groupTitle;
        QString m_iconResUrl;
        QString m_triggerCellHtml;
        QString m_aliasSubRowHtml;
        QString m_desc;
        bool m_isKeyword{false};
    };

    struct LC_CategoryData {
        QString m_title;
        QString m_anchorId;
        QString m_iconResUrl;
        QList<LC_CheatsheetItemData> m_items;
        QList<QString> m_itemRows;
    };

    struct LC_ColumnData {
        QString m_contentHtml;
        qreal m_currentHeight{0.0};
    };

    struct LC_PageData {
        QVector<LC_ColumnData> m_columns;
        explicit LC_PageData(int cols) : m_columns(cols) {}
    };

    QString buildCheatsheetCssRules(const LC_CheatsheetOptions& options, bool forHtmlExport) {
        const int basePt = qBound(6, options.m_bodyFontPt, 16);
        const qreal catHeaderPt = qMax(5.5, basePt - 0.5);
        const qreal descPt = qMax(5.5, basePt - 1.0);
        const qreal badgePt = qMax(5.0, basePt - 1.5);
        const qreal emptyPt = qMax(5.5, basePt - 0.7);

        const QString primaryCss = LC_HelpHtmlRenderer::buildCssFontFamilyList(options.m_primaryFontFamily,
                                                                               QStringLiteral(
                                                                                   "\"Segoe UI\", \"Noto Sans\", Arial, sans-serif"));
        const QString monoCss = LC_HelpHtmlRenderer::buildCssFontFamilyList(options.m_monospaceFontFamily,
                                                                            QStringLiteral(
                                                                                "\"Consolas\", \"DejaVu Sans Mono\", monospace"));

        QString css = QStringLiteral(
                "body { font-family: %6; font-size: %1pt; color: #1f2328; margin: 0; padding: 0; }"
                "table.cs-table { width: 100%; border-collapse: collapse; margin-bottom: 6px; background-color: #ffffff; border: %8; }"
                "table.cs-table th, table.cs-table td { border: none; }"
                ".category-header-cell { font-size: %2pt; font-weight: bold; color: #1d3557; text-transform: uppercase; letter-spacing: 0.5px; "
                "   background-color: #f7f9fc; padding: 3px 5px; border-bottom: 1px solid #c8d3e0; border-top: 1px solid #e6eaef; vertical-align: middle; }"
                ".category-header-cell a { color: #1d3557; text-decoration: none; }"
                "table.cs-table tr.item-row td { padding: 2px 3px; vertical-align: middle; background-color: #ffffff; }"
                "table.cs-table tr.cmd-alias-row td { padding: 0px 3px 2.5px 3px; vertical-align: top; background-color: #ffffff; }"
                "table.cs-table tr.desc-row td { padding: 0px 3px 2.5px 3px; vertical-align: top; background-color: #ffffff; }"
                "table.cs-table tr.item-end td { border-bottom: %9; }"
                "table.cs-table td.icon-col { width: 22px; text-align: center; vertical-align: middle; padding: 2px 2px; }"
                "table.cs-table td.action-cell { vertical-align: middle; padding: 2px 3px; text-align: left; }"
                ".action-name { font-weight: normal; color: #111827; font-size: %1pt; }"
                ".action-desc { font-size: %3pt; color: #57606a; line-height: 1.15; }"
                "table.cs-table td.trigger-cell { vertical-align: middle; padding: 2px 4px; text-align: right; white-space: nowrap; }"
                "table.cs-table td.cmd-alias-cell { vertical-align: top; padding: 0px 4px 2.5px 3px; text-align: right; }"
                ".cmd-trigger { font-family: %7; font-size: %4pt; font-weight: bold; color: #0550ae; letter-spacing: 0.3px; }"
                ".cmd-alias-text { font-family: %7; font-size: %4pt; font-weight: normal; color: #57606a; letter-spacing: 0.3px; }"
                ".keycap { font-family: %7; font-size: %4pt; font-weight: bold; color: #1f2328; letter-spacing: 0.3px; "
                "          background-color: #f6f8fa; border: 1px solid #d0d7de; border-radius: 2px; padding: 0.5px 3px; }"
                ".empty-badge { color: #6e7781; font-size: %5pt; font-family: %7; }"
                ".continued-text { font-size: %4pt; font-weight: normal; color: #57606a; text-transform: none; letter-spacing: normal; }").
                      arg(basePt).arg(catHeaderPt, 0, 'f', 1).arg(descPt, 0, 'f', 1).arg(badgePt, 0, 'f', 1).arg(emptyPt, 0, 'f', 1).arg(
                          primaryCss, monoCss, forHtmlExport ? QStringLiteral("1px solid #e4e8ed") : QStringLiteral("none"),
                          forHtmlExport ? QStringLiteral("1px solid #e6eaef") : QStringLiteral("0.5pt solid #e6eaef"));

        if (forHtmlExport) {
            css += QStringLiteral(
                ".cs-columns { display: grid; grid-template-columns: repeat(auto-fit, minmax(340px, 1fr)); gap: 14px 18px; align-items: start; }"
                ".cs-category-card { min-width: 0; }" ".cs-flat-columns { column-width: 340px; column-gap: 18px; }"
                ".cs-flat-item { break-inside: avoid; -webkit-column-break-inside: avoid; border-bottom: 1px solid #e6eaef; }"
                "table.cs-table.cs-flat-table { margin-bottom: 0; border: none; }"
                "table.cs-table.cs-flat-table tr.item-end td { border-bottom: none; }"
                ".cs-overview-table th, .cs-overview-table td { vertical-align: middle; }"
                ".cs-overview-icon { width: 22px; text-align: center; }" "@media print { "
                ".cs-columns { grid-template-columns: repeat(2, 1fr); gap: 10px 14px; } "
                ".cs-flat-columns { column-width: 240px; column-gap: 14px; } " "}");
        }

        return css;
    }

    QString wrapCss(const QString& cssRules) {
        return QStringLiteral("<style>%1</style>").arg(cssRules);
    }

    qreal measureBlockHeight(const QString& tableHtml, qreal colWidth, const QString& cssTag, QTextDocument& probeDoc) {
        probeDoc.setTextWidth(colWidth);
        probeDoc.setHtml(cssTag + tableHtml);
        return probeDoc.size().height();
    }

    QString assemblePageHtml(const LC_PageData& pageData, int numCols) {
        QString html = QStringLiteral("<table width=\"100%\" cellpadding=\"0\" cellspacing=\"0\" style=\"border: none;\"><tr>");

        const QString colWidthPercent = QStringLiteral("%1%").arg(100.0 / numCols - 1.5, 0, 'f', 1);
        for (int c = 0; c < numCols; ++c) {
            if (c > 0) {
                html += QStringLiteral("<td width=\"2%\"></td>");
            }
            html += QStringLiteral("<td width=\"%1\" valign=\"top\">%2</td>").arg(colWidthPercent, pageData.m_columns[c].m_contentHtml);
        }

        html += QStringLiteral("</tr></table>");
        return html;
    }

    using CategoryExtractorFn = std::function<QList<LC_CategoryData>(QMap<QUrl, QPixmap>& docResources, LC_ProgressDialog* progress,
                                                                     int progressStart, int progressSpan, bool& outCanceled)>;

    bool buildItemData(int categoryIdx, int itemIdx, const LC_CheatsheetEntry& entry, const QString& groupTitle,
                       const LC_CheatsheetOptions& options, QMap<QUrl, QPixmap>& docResources, QTextDocument& scratchDoc,
                       LC_CheatsheetItemData& outItem) {
        if (options.type == CheatsheetType::Keymap) {
            if (options.onlyAssignedShortcuts && entry.m_shortcutText.trimmed().isEmpty()) {
                return false;
            }

            const QString resUrl = QStringLiteral("icon://act_%1_%2").arg(categoryIdx).arg(itemIdx);
            if (!entry.m_icon.isNull()) {
                docResources.insert(QUrl(resUrl), entry.m_icon.pixmap(48, 48));
            }

            QString desc;
            if (options.includeDescriptions) {
                desc = LC_CheatsheetHtmlHelper::cleanDescription(entry.m_description, entry.m_name, entry.m_shortcutText, &scratchDoc);
            }

            outItem = LC_CheatsheetItemData{};
            outItem.m_name = entry.m_name;
            outItem.m_groupTitle = groupTitle;
            outItem.m_iconResUrl = !entry.m_icon.isNull() ? resUrl : QString();
            outItem.m_triggerCellHtml = LC_CheatsheetHtmlHelper::shortcutBadgeCell(entry.m_shortcutText);
            outItem.m_desc = desc;
            return true;
        }

        if (entry.m_isKeyword && !options.includeKeywords) {
            return false;
        }

        const QString resUrl = QStringLiteral("icon://cmd_%1_%2").arg(categoryIdx).arg(itemIdx);
        if (!entry.m_icon.isNull()) {
            docResources.insert(QUrl(resUrl), entry.m_icon.pixmap(48, 48));
        }

        QString desc;
        if (options.includeDescriptions) {
            desc = LC_CheatsheetHtmlHelper::cleanDescription(entry.m_description, entry.m_name, QString(), &scratchDoc);
        }

        const QString cleanKey = LC_CheatsheetHtmlHelper::cleanPlainText(entry.m_keycode, &scratchDoc);
        const bool hasKeycode = (!cleanKey.isEmpty() && cleanKey != QStringLiteral("—"));

        QString row1TriggerHtml;
        QStringList remainingTriggers;

        if (hasKeycode) {
            row1TriggerHtml = LC_CheatsheetHtmlHelper::shortcutBadgeCell(cleanKey);
            for (const QString& trig : entry.m_triggers) {
                if (trig.compare(cleanKey, Qt::CaseInsensitive) != 0) {
                    remainingTriggers.append(trig);
                }
            }
        }
        else if (!entry.m_triggers.isEmpty()) {
            row1TriggerHtml = LC_CheatsheetHtmlHelper::plainTriggerCell(entry.m_triggers.first());
            for (int i = 1; i < entry.m_triggers.size(); ++i) {
                remainingTriggers.append(entry.m_triggers.at(i));
            }
        }
        else {
            row1TriggerHtml = LC_CheatsheetHtmlHelper::shortcutBadgeCell(QString());
        }

        outItem = LC_CheatsheetItemData{};
        outItem.m_name = entry.m_name;
        outItem.m_groupTitle = groupTitle;
        outItem.m_iconResUrl = !entry.m_icon.isNull() ? resUrl : QString();
        outItem.m_triggerCellHtml = row1TriggerHtml;
        outItem.m_aliasSubRowHtml = LC_CheatsheetHtmlHelper::cmdAliasSubRow(remainingTriggers, 2, desc.isEmpty());
        outItem.m_desc = desc;
        outItem.m_isKeyword = entry.m_isKeyword;
        return true;
    }

    QList<LC_CategoryData> extractRawCategoriesFromModel(const QAbstractItemModel* model, const LC_CheatsheetOptions& options,
                                                         QMap<QUrl, QPixmap>& docResources, LC_ProgressDialog* progress, int progressStart,
                                                         int progressSpan, bool& outCanceled) {
        outCanceled = false;
        QList<LC_CategoryData> categories;
        const int categoriesCount = model->rowCount();
        QTextDocument scratchDoc;

        for (int category = 0; category < categoriesCount; ++category) {
            if (progress != nullptr) {
                const int pct = progressStart + ((category * progressSpan) / qMax(1, categoriesCount));
                if (!LC_PrintExportHelper::updateProgress(progress, pct, LC_CheatsheetGenerator::tr("Collecting items..."))) {
                    outCanceled = true;
                    return {};
                }
            }

            const QModelIndex groupIdx = model->index(category, 0);
            const QString groupTitle = groupIdx.data(Qt::DisplayRole).toString();

            const QVariant iconVar = groupIdx.data(Qt::DecorationRole);
            const QIcon groupIcon = iconVar.isValid() ? iconVar.value<QIcon>() : QIcon();
            const QString groupResUrl = QStringLiteral("icon://group_%1").arg(category);
            if (!groupIcon.isNull()) {
                docResources.insert(QUrl(groupResUrl), groupIcon.pixmap(32, 32));
            }

            LC_CategoryData catData;
            catData.m_title = groupTitle;
            catData.m_anchorId = QStringLiteral("cat_%1").arg(category);
            catData.m_iconResUrl = !groupIcon.isNull() ? groupResUrl : QString();

            const int childCount = model->rowCount(groupIdx);
            for (int child = 0; child < childCount; ++child) {
                const QModelIndex itemIdx = model->index(child, 0, groupIdx);
                LC_CheatsheetEntry entry;

                if (options.type == CheatsheetType::Keymap) {
                    const auto* sModel = qobject_cast<const LC_ShortcutsTreeModel*>(model);
                    auto* item = (sModel != nullptr) ? sModel->getItemForIndex(itemIdx) : nullptr;
                    if (item == nullptr) {
                        continue;
                    }
                    entry.m_name = item->getName();
                    entry.m_description = item->getDescription();
                    entry.m_icon = item->getIcon();
                    entry.m_shortcutText = item->getShortcutViewString();
                }
                else {
                    const auto* cModel = qobject_cast<const LC_CommandsTreeModel*>(model);
                    auto* item = (cModel != nullptr) ? cModel->getItemForIndex(itemIdx) : nullptr;
                    if (item == nullptr) {
                        continue;
                    }
                    entry.m_name = item->name();
                    entry.m_description = item->description();
                    entry.m_icon = item->icon();
                    entry.m_keycode = item->getKeyCode();
                    entry.m_triggers = item->effectiveTriggers();
                    entry.m_isKeyword = item->isKeyword();
                }

                LC_CheatsheetItemData itemData;
                if (buildItemData(category, child, entry, groupTitle, options, docResources, scratchDoc, itemData)) {
                    catData.m_items.append(std::move(itemData));
                }
            }

            if (!catData.m_items.isEmpty()) {
                categories.append(std::move(catData));
            }
        }

        return categories;
    }

    QList<LC_CategoryData> extractRawCategoriesFromList(const QList<LC_CheatsheetCategory>& inputCategories,
                                                        const LC_CheatsheetOptions& options, QMap<QUrl, QPixmap>& docResources,
                                                        LC_ProgressDialog* progress, int progressStart, int progressSpan,
                                                        bool& outCanceled) {
        outCanceled = false;
        QList<LC_CategoryData> categories;
        const int categoriesCount = static_cast<int>(inputCategories.size());
        QTextDocument scratchDoc;

        for (int category = 0; category < categoriesCount; ++category) {
            if (progress != nullptr) {
                const int pct = progressStart + ((category * progressSpan) / qMax(1, categoriesCount));
                if (!LC_PrintExportHelper::updateProgress(progress, pct, LC_CheatsheetGenerator::tr("Collecting items..."))) {
                    outCanceled = true;
                    return {};
                }
            }

            const LC_CheatsheetCategory& srcCat = inputCategories.at(category);
            const QString groupResUrl = QStringLiteral("icon://group_%1").arg(category);
            if (!srcCat.m_icon.isNull()) {
                docResources.insert(QUrl(groupResUrl), srcCat.m_icon.pixmap(32, 32));
            }

            LC_CategoryData catData;
            catData.m_title = srcCat.m_title;
            catData.m_anchorId = QStringLiteral("cat_%1").arg(category);
            catData.m_iconResUrl = !srcCat.m_icon.isNull() ? groupResUrl : QString();

            const int entryCount = static_cast<int>(srcCat.m_entries.size());
            for (int child = 0; child < entryCount; ++child) {
                LC_CheatsheetItemData itemData;
                if (buildItemData(category, child, srcCat.m_entries.at(child), srcCat.m_title, options, docResources, scratchDoc,
                                  itemData)) {
                    catData.m_items.append(std::move(itemData));
                }
            }

            if (!catData.m_items.isEmpty()) {
                categories.append(std::move(catData));
            }
        }

        return categories;
    }

    QList<LC_CategoryData> prepareFlatLayout(const QList<LC_CategoryData>& rawCategories, const LC_CheatsheetOptions& options) {
        QList<LC_CheatsheetItemData> allItems;
        QHash<QString, int> nameCounts;

        for (const auto& cat : rawCategories) {
            for (const auto& item : cat.m_items) {
                allItems.append(item);
                nameCounts[item.m_name]++;
            }
        }

        if (options.sortByName) {
            QCollator collator;
            collator.setCaseSensitivity(Qt::CaseInsensitive);
            std::sort(allItems.begin(), allItems.end(), [&collator](const LC_CheatsheetItemData& a, const LC_CheatsheetItemData& b) {
                if (a.m_isKeyword != b.m_isKeyword) {
                    return !a.m_isKeyword;
                }
                const int nameCmp = collator.compare(a.m_name, b.m_name);
                if (nameCmp != 0) {
                    return nameCmp < 0;
                }
                return collator.compare(a.m_groupTitle, b.m_groupTitle) < 0;
            });
        }
        else {
            std::stable_partition(allItems.begin(), allItems.end(), [](const LC_CheatsheetItemData& item) {
                return !item.m_isKeyword;
            });
        }

        LC_CategoryData flatCat;
        flatCat.m_title = QString();
        flatCat.m_anchorId = QStringLiteral("cat_all");
        flatCat.m_iconResUrl = QString();

        for (const auto& item : allItems) {
            const QString disambiguation = (nameCounts.value(item.m_name) > 1) ? item.m_groupTitle : QString();
            const QString iconCell = LC_CheatsheetHtmlHelper::iconCell(item.m_iconResUrl);
            const QString actCell = LC_CheatsheetHtmlHelper::actionCell(item.m_name, disambiguation);
            const QString descRow = LC_CheatsheetHtmlHelper::descSubRow(item.m_desc, 2);

            flatCat.m_itemRows.append(LC_CheatsheetHtmlHelper::itemRow(iconCell, actCell, item.m_triggerCellHtml,
                                                                       item.m_aliasSubRowHtml, descRow));
        }

        QList<LC_CategoryData> result;
        if (!flatCat.m_itemRows.isEmpty()) {
            result.append(flatCat);
        }
        return result;
    }

    QList<LC_CategoryData> prepareCategoriesForLayout(const QList<LC_CategoryData>& rawCategories, const LC_CheatsheetOptions& options) {
        if (!options.groupByCategory) {
            return prepareFlatLayout(rawCategories, options);
        }

        QList<LC_CategoryData> categories = rawCategories;
        for (auto& cat : categories) {
            for (const auto& item : cat.m_items) {
                const QString iconCell = LC_CheatsheetHtmlHelper::iconCell(item.m_iconResUrl);
                const QString actCell = LC_CheatsheetHtmlHelper::actionCell(item.m_name);
                const QString descRow = LC_CheatsheetHtmlHelper::descSubRow(item.m_desc, 2);

                cat.m_itemRows.append(LC_CheatsheetHtmlHelper::itemRow(iconCell, actCell, item.m_triggerCellHtml,
                                                                       item.m_aliasSubRowHtml, descRow));
            }
        }

        return categories;
    }

    QList<LC_PageData> packPages(const QList<LC_CategoryData>& categories, int numCols, qreal colWidth, qreal maxColHeight,
                                 const QString& cssTag, QTextDocument& probeDoc, QHash<QString, int>& outCategoryFirstPageIndex,
                                 LC_ProgressDialog* progress, int progressStart, int progressSpan, bool& outCanceled) {
        outCanceled = false;
        QList<LC_PageData> pages;
        pages.append(LC_PageData(numCols));
        int curPage = 0;
        int curCol = 0;
        outCategoryFirstPageIndex.clear();

        auto advanceColumn = [&]() {
            curCol++;
            if (curCol >= numCols) {
                curCol = 0;
                curPage++;
                pages.append(LC_PageData(numCols));
            }
        };

        const int totalCats = static_cast<int>(categories.size());
        for (int catIdx = 0; catIdx < totalCats; ++catIdx) {
            if (progress != nullptr) {
                const int pct = progressStart + ((catIdx * progressSpan) / qMax(1, totalCats));
                if (!LC_PrintExportHelper::updateProgress(progress, pct, LC_CheatsheetGenerator::tr("Laying out columns..."))) {
                    outCanceled = true;
                    return {};
                }
            }

            const LC_CategoryData& cat = categories.at(catIdx);
            int itemIdx = 0;
            bool isContinuation = false;

            while (itemIdx < cat.m_itemRows.size()) {
                qreal availHeight = maxColHeight - pages[curPage].m_columns[curCol].m_currentHeight;

                const qreal minAdvanceThreshold = !cat.m_title.isEmpty() ? 55.0 : 25.0;
                if (availHeight < minAdvanceThreshold && pages[curPage].m_columns[curCol].m_currentHeight > 0.0) {
                    advanceColumn();
                    availHeight = maxColHeight;
                }

                int fitCount = 0;
                QString bestTableHtml;
                qreal bestTableHeight = 0.0;

                for (int count = 1; itemIdx + count <= cat.m_itemRows.size(); ++count) {
                    QString testRows;
                    for (int i = 0; i < count; ++i) {
                        testRows += cat.m_itemRows[itemIdx + i];
                    }
                    const QString headerHtml = LC_CheatsheetHtmlHelper::categoryHeaderRow(
                        cat.m_title, cat.m_iconResUrl, 3, isContinuation, cat.m_anchorId);
                    const QString testTable = QStringLiteral("<table class=\"cs-table\" width=\"100%\">") + headerHtml + testRows +
                        QStringLiteral("</table>");

                    const qreal h = measureBlockHeight(testTable, colWidth, cssTag, probeDoc);
                    if (h <= availHeight) {
                        fitCount = count;
                        bestTableHtml = testTable;
                        bestTableHeight = h;
                    }
                    else {
                        break;
                    }
                }

                if (fitCount == 0) {
                    if (pages[curPage].m_columns[curCol].m_currentHeight > 0.0) {
                        advanceColumn();
                        continue;
                    }
                    fitCount = 1;
                    const QString headerHtml = LC_CheatsheetHtmlHelper::categoryHeaderRow(
                        cat.m_title, cat.m_iconResUrl, 3, isContinuation, cat.m_anchorId);
                    bestTableHtml = QStringLiteral("<table class=\"cs-table\" width=\"100%\">") + headerHtml + cat.m_itemRows[itemIdx] +
                        QStringLiteral("</table>");
                    bestTableHeight = measureBlockHeight(bestTableHtml, colWidth, cssTag, probeDoc);
                }

                if (!isContinuation && !cat.m_anchorId.isEmpty() && !outCategoryFirstPageIndex.contains(cat.m_anchorId)) {
                    outCategoryFirstPageIndex.insert(cat.m_anchorId, curPage);
                }

                pages[curPage].m_columns[curCol].m_contentHtml += bestTableHtml;
                pages[curPage].m_columns[curCol].m_currentHeight += bestTableHeight + 6.0;
                itemIdx += fitCount;
                isContinuation = true;

                if (itemIdx < cat.m_itemRows.size()) {
                    advanceColumn();
                }
            }
        }

        return pages;
    }

    QString buildDocumentTitle(const LC_CheatsheetOptions& options) {
        if (options.type == CheatsheetType::CommandAliases) {
            return LC_CheatsheetGenerator::tr("LibreCAD Command Aliases");
        }
        return LC_CheatsheetGenerator::tr("LibreCAD Keyboard Shortcuts");
    }

    QString buildSchemeSubtitle(const LC_CheatsheetOptions& options) {
        QString schemeName = !options.schemeName.isEmpty() ? options.schemeName : LC_CheatsheetGenerator::tr("Default");
        if (options.type == CheatsheetType::CommandAliases && !options.commandsLanguageName.isEmpty()) {
            schemeName = schemeName + QStringLiteral(" (") + options.commandsLanguageName + QStringLiteral(")");
        }
        return LC_CheatsheetGenerator::tr("Scheme: %1").arg(schemeName);
    }

    LC_PrintablePageOptions buildPrintablePageOptions(const LC_CheatsheetOptions& options) {
        LC_PrintablePageOptions pageOptions;
        pageOptions.m_paperSize = (options.paperSize == CheatsheetPaperSize::Letter) ? QPageSize::Letter : QPageSize::A4;
        pageOptions.m_isLandscape = options.isLandscape;
        pageOptions.m_marginsMm = QMarginsF(10.0, 10.0, 10.0, 10.0);
        pageOptions.m_resolutionDpi = 96;
        pageOptions.m_headerHeight = 44.0;
        pageOptions.m_footerHeight = 26.0;
        pageOptions.m_logoResourcePath = QStringLiteral(":/images/librecad.png");
        pageOptions.m_title = buildDocumentTitle(options);
        pageOptions.m_subtitle = buildSchemeSubtitle(options);
        pageOptions.m_dateText = QLocale().toString(QDate::currentDate(), QLocale::LongFormat);
        pageOptions.m_versionText = QStringLiteral("LibreCAD %1").arg(XSTR(LC_VERSION));
        pageOptions.m_footerLeftText = LC_CheatsheetGenerator::tr("LibreCAD Cheatsheet");
        return pageOptions;
    }

    QList<LC_HelpPdfTocEntry> buildCategoryTocEntries(const QList<LC_CategoryData>& categories) {
        QList<LC_HelpPdfTocEntry> entries;
        entries.reserve(categories.size());
        for (const LC_CategoryData& cat : categories) {
            if (!cat.m_title.isEmpty()) {
                entries.append({cat.m_anchorId, LC_CheatsheetHtmlHelper::cleanPlainText(cat.m_title), 0, false});
            }
        }
        return entries;
    }

    QString renderCheatsheetPdfTocHtml(const QList<LC_CategoryData>& categories, const QHash<QString, int>& anchorPages,
                                       bool isMeasurePass) {
        const QList<LC_HelpPdfTocEntry> tocEntries = buildCategoryTocEntries(categories);
        if (tocEntries.isEmpty()) {
            return QString();
        }

        QString html = QStringLiteral(
            "<table class=\"pdf-chapter-header\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">"
            "<tr><td class=\"pdf-chapter-cell\" align=\"left\" valign=\"middle\">" "<div class=\"chapter-title\">%1</div>"
            "</td></tr></table>").arg(LC_CheatsheetGenerator::tr("Table of Contents").toHtmlEscaped());

        html += QStringLiteral("<table class=\"toc-table\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><thead><tr>");
        html += QStringLiteral("<th align=\"left\" valign=\"top\">%1</th>").arg(LC_CheatsheetGenerator::tr("Category").toHtmlEscaped());
        html += QStringLiteral("<th class=\"col-compact\" width=\"1%\" align=\"right\" valign=\"top\">%1</th>").arg(
            LC_CheatsheetGenerator::tr("Items").toHtmlEscaped());
        html += QStringLiteral("<th class=\"col-compact\" width=\"1%\" align=\"right\" valign=\"top\">%1</th>").arg(
            LC_CheatsheetGenerator::tr("Page").toHtmlEscaped());
        html += QStringLiteral("</tr></thead><tbody>");

        for (int i = 0; i < categories.size(); ++i) {
            const LC_CategoryData& cat = categories.at(i);
            if (cat.m_title.isEmpty()) {
                continue;
            }
            const QString pageText = isMeasurePass
                                         ? QStringLiteral("8888")
                                         : (anchorPages.value(cat.m_anchorId, 0) > 0
                                                ? QString::number(anchorPages.value(cat.m_anchorId))
                                                : QStringLiteral("-"));
            const QString cleanTitle = LC_CheatsheetHtmlHelper::cleanPlainText(cat.m_title).toHtmlEscaped();
            html += QStringLiteral(
                "<tr>" "<td align=\"left\" valign=\"top\"><a href=\"#%1\">%2</a></td>"
                "<td class=\"col-compact\" width=\"1%\" align=\"right\" valign=\"top\">%3</td>"
                "<td class=\"col-compact\" width=\"1%\" align=\"right\" valign=\"top\">%4</td>" "</tr>").arg(
                cat.m_anchorId.toHtmlEscaped(), cleanTitle).arg(cat.m_itemRows.size()).arg(pageText.toHtmlEscaped());
        }

        html += QStringLiteral("</tbody></table>");
        return html;
    }

    QString renderCheatsheetHtmlHeader(const LC_CheatsheetOptions& options, int totalItems, int categoryCount) {
        const QString title = buildDocumentTitle(options);
        const QString subtitle = buildSchemeSubtitle(options);
        const QString dateText = QLocale().toString(QDate::currentDate(), QLocale::LongFormat);
        const QString versionText = QStringLiteral("LibreCAD %1").arg(XSTR(LC_VERSION));

        QString metaText;
        if (options.groupByCategory && categoryCount > 0) {
            metaText = LC_CheatsheetGenerator::tr("%1 items across %2 categories").arg(totalItems).arg(categoryCount);
        }
        else {
            metaText = LC_CheatsheetGenerator::tr("%1 items").arg(totalItems);
        }

        const QString metaHtml = QStringLiteral("<div class=\"doc-action-id\">%1</div>").arg(metaText.toHtmlEscaped());
        const QString subHtml = QStringLiteral("<p class=\"doc-summary\">%1 &bull; %2 &bull; %3</p>").arg(
            subtitle.toHtmlEscaped(), versionText.toHtmlEscaped(), dateText.toHtmlEscaped());

        return QStringLiteral("<a name=\"cs-top\"></a>") + LC_HelpHtmlRenderer::renderHeader(
            QStringLiteral(":/images/librecad.png"), 32, title, metaHtml) + subHtml;
    }

    QString renderCategoryTableHtml(const LC_CategoryData& cat, bool includeHeader) {
        QString headerHtml;
        if (includeHeader && !cat.m_title.isEmpty()) {
            headerHtml = LC_CheatsheetHtmlHelper::categoryHeaderRow(cat.m_title, cat.m_iconResUrl, 3, false, cat.m_anchorId);
        }

        QString rowsHtml;
        for (const QString& row : cat.m_itemRows) {
            rowsHtml += row;
        }
        return QStringLiteral("<table class=\"cs-table\" width=\"100%\">") + headerHtml + rowsHtml + QStringLiteral("</table>");
    }

    QString renderFlatColumnsHtml(const LC_CategoryData& flatCat) {
        QString html = QStringLiteral("<div class=\"cs-flat-columns\">");
        for (const QString& rowHtml : flatCat.m_itemRows) {
            html += QStringLiteral("<div class=\"cs-flat-item\"><table class=\"cs-table cs-flat-table\" width=\"100%\">") + rowHtml +
                QStringLiteral("</table></div>");
        }
        html += QStringLiteral("</div>");
        return html;
    }

    QString buildCategoryFilename(const QString& title, int index, QSet<QString>& usedFilenames) {
        QString slug = LC_ExportDestinationController::sanitizeFileNamePart(title).toLower();
        slug.replace(QRegularExpression(QStringLiteral("[^a-z0-9_-]+")), QStringLiteral("-"));
        while (slug.startsWith(QLatin1Char('-'))) {
            slug.remove(0, 1);
        }
        while (slug.endsWith(QLatin1Char('-'))) {
            slug.chop(1);
        }
        if (slug.isEmpty()) {
            slug = QStringLiteral("category-%1").arg(index + 1);
        }
        QString candidate = QStringLiteral("cat-%1.html").arg(slug);
        int suffix = 2;
        while (usedFilenames.contains(candidate)) {
            candidate = QStringLiteral("cat-%1-%2.html").arg(slug).arg(suffix++);
        }
        usedFilenames.insert(candidate);
        return candidate;
    }

    int countTotalItems(const QList<LC_CategoryData>& categories) {
        int total = 0;
        for (const LC_CategoryData& cat : categories) {
            total += static_cast<int>(cat.m_itemRows.size());
        }
        return total;
    }

    bool generateSingleHtml(QWidget* parent, const LC_CheatsheetOptions& options, const CategoryExtractorFn& extractor) {
        if (options.m_htmlFilePath.isEmpty()) {
            return false;
        }

        auto progress = LC_PrintExportHelper::createProgressDialog(parent, QStringLiteral("CheatsheetSingleHtmlProgress"),
                                                                   LC_CheatsheetGenerator::tr("Export Cheatsheet"),
                                                                   LC_CheatsheetGenerator::tr("Preparing HTML cheatsheet..."), 100);
        progress->setMinimumDuration(100);
        QApplication::processEvents();

        QString fullHtml;
        {
            const LC_WaitCursorGuard cursorGuard;

            QMap<QUrl, QPixmap> docResources;
            bool canceled = false;
            const QList<LC_CategoryData> rawCategories = extractor(docResources, progress.get(), 0, 25, canceled);
            if (canceled) {
                return false;
            }
            const QList<LC_CategoryData> categories = prepareCategoriesForLayout(rawCategories, options);

            const int totalItems = countTotalItems(categories);
            const int catCount = options.groupByCategory ? static_cast<int>(categories.size()) : 0;

            QString rawBody = renderCheatsheetHtmlHeader(options, totalItems, catCount);
            if (!options.groupByCategory && !categories.isEmpty()) {
                rawBody += renderFlatColumnsHtml(categories.first());
            }
            else {
                rawBody += QStringLiteral("<div class=\"cs-columns\">");
                for (int i = 0; i < categories.size(); ++i) {
                    const int pct = 25 + ((i * 45) / qMax(1, static_cast<int>(categories.size())));
                    if (!LC_PrintExportHelper::updateProgress(progress.get(), pct, LC_CheatsheetGenerator::tr("Building sections..."))) {
                        return false;
                    }
                    rawBody += QStringLiteral("<div class=\"cs-category-card\">");
                    rawBody += renderCategoryTableHtml(categories.at(i), true);
                    rawBody += QStringLiteral("</div>");
                }
                rawBody += QStringLiteral("</div>");
            }

            if (!LC_PrintExportHelper::updateProgress(progress.get(), 75, LC_CheatsheetGenerator::tr("Embedding icons..."))) {
                return false;
            }

            QString resourceCss;
            const QString inlinedBody = LC_HelpHtmlRenderer::rewriteHtmlResourcesInline(rawBody, resourceCss, docResources);

            QString sidebarHtml;
            QString scriptHtml;
            if (options.groupByCategory && options.m_includeToc && !categories.isEmpty()) {
                QList<LC_HelpSidebarEntry> sidebarEntries;
                sidebarEntries.reserve(categories.size() + 1);
                sidebarEntries.append({QStringLiteral("#cs-top"), LC_CheatsheetGenerator::tr("Overview"), 0, false});
                for (const LC_CategoryData& cat : categories) {
                    sidebarEntries.append({
                        QStringLiteral("#") + cat.m_anchorId,
                        LC_CheatsheetHtmlHelper::cleanPlainText(cat.m_title),
                        0,
                        false
                    });
                }
                sidebarHtml = LC_HelpHtmlRenderer::renderHtmlSidebarToc(LC_CheatsheetGenerator::tr("Table of Contents"), sidebarEntries,
                                                                        QStringLiteral("#cs-top"));
                scriptHtml = LC_HelpHtmlRenderer::renderHtmlSidebarScript(true);
            }

            if (!LC_PrintExportHelper::updateProgress(progress.get(), 90, LC_CheatsheetGenerator::tr("Writing HTML file..."))) {
                return false;
            }

            const QString extraCss = buildCheatsheetCssRules(options, true) + resourceCss;
            const QString css = LC_HelpHtmlRenderer::buildHtmlExportStylesheet(options.m_bodyFontPt, extraCss, options.m_primaryFontFamily,
                                                                               options.m_monospaceFontFamily);
            fullHtml = LC_HelpHtmlRenderer::wrapBrowserHtmlDocument(buildDocumentTitle(options), css, QStringLiteral("action-doc"),
                                                                    inlinedBody, sidebarHtml, scriptHtml);
        }

        QStringList createdFiles;
        if (!LC_PrintExportHelper::writeHtmlFile(parent, options.m_htmlFilePath, fullHtml, createdFiles)) {
            return false;
        }

        progress->setValue(100);
        progress.reset();

        const QFileInfo fileInfo(options.m_htmlFilePath);
        const QString absFile = fileInfo.absoluteFilePath();
        LC_PrintExportHelper::showExportCompletionConfirmation(parent, LC_CheatsheetGenerator::tr("Cheatsheet HTML exported successfully."),
                                                               absFile, fileInfo.absolutePath(), absFile,
                                                               LC_CheatsheetGenerator::tr("Open in Browser"));
        return true;
    }

    bool generateMultiPageHtml(QWidget* parent, const LC_CheatsheetOptions& options, const CategoryExtractorFn& extractor) {
        if (options.m_htmlDirPath.isEmpty()) {
            return false;
        }

        const QDir outDir(options.m_htmlDirPath);
        const bool outDirExisted = outDir.exists();
        if (!outDirExisted && !QDir().mkpath(options.m_htmlDirPath)) {
            QMessageBox::warning(parent, LC_CheatsheetGenerator::tr("Export Failed"),
                                 LC_CheatsheetGenerator::tr("Could not create output folder:\n%1").arg(options.m_htmlDirPath));
            return false;
        }

        const QString createdOutDir = outDirExisted ? QString() : options.m_htmlDirPath;
        const QString assetsDirPath = outDir.filePath(QStringLiteral("assets"));
        const bool assetsDirExisted = QDir(assetsDirPath).exists();
        QStringList createdFiles;
        QHash<QString, QString> resourceToAssetRelPath;

        auto cleanup = [&]() {
            for (const QString& relPath : resourceToAssetRelPath) {
                createdFiles.append(outDir.filePath(relPath));
            }
            const QString createdAssetsDir = assetsDirExisted ? QString() : assetsDirPath;
            LC_PrintExportHelper::cleanupHtmlExportArtifacts(createdFiles, createdAssetsDir, createdOutDir);
        };

        auto progress = LC_PrintExportHelper::createProgressDialog(parent, QStringLiteral("CheatsheetMultiHtmlProgress"),
                                                                   LC_CheatsheetGenerator::tr("Export Cheatsheet"),
                                                                   LC_CheatsheetGenerator::tr("Exporting HTML cheatsheet..."), 100);
        progress->setMinimumDuration(100);
        QApplication::processEvents();

        bool completed = false;
        {
            const LC_WaitCursorGuard cursorGuard;

            QMap<QUrl, QPixmap> docResources;
            bool canceled = false;
            const QList<LC_CategoryData> rawCategories = extractor(docResources, progress.get(), 0, 20, canceled);
            if (canceled) {
                cleanup();
                return false;
            }
            const QList<LC_CategoryData> categories = prepareCategoriesForLayout(rawCategories, options);

            const QString extraCss = buildCheatsheetCssRules(options, true);
            const QString css = LC_HelpHtmlRenderer::buildHtmlExportStylesheet(options.m_bodyFontPt, extraCss, options.m_primaryFontFamily,
                                                                               options.m_monospaceFontFamily);
            const QString docTitle = buildDocumentTitle(options);
            const int totalItems = countTotalItems(categories);

            const bool isGrouped = options.groupByCategory && !categories.isEmpty();
            QSet<QString> usedFilenames{QStringLiteral("index.html")};
            QList<QString> categoryFiles;
            if (isGrouped) {
                categoryFiles.reserve(categories.size());
                for (int i = 0; i < categories.size(); ++i) {
                    categoryFiles.append(buildCategoryFilename(categories.at(i).m_title, i, usedFilenames));
                }
            }

            const bool includeSidebar = isGrouped && options.m_includeToc;
            QList<LC_HelpSidebarEntry> sidebarEntries;
            if (includeSidebar) {
                sidebarEntries.reserve(categories.size() + 1);
                sidebarEntries.append({QStringLiteral("index.html"), LC_CheatsheetGenerator::tr("Overview"), 0, false});
                for (int i = 0; i < categories.size(); ++i) {
                    sidebarEntries.append({
                        categoryFiles.at(i),
                        LC_CheatsheetHtmlHelper::cleanPlainText(categories.at(i).m_title),
                        0,
                        false
                    });
                }
            }

            const QString scriptHtml = includeSidebar ? LC_HelpHtmlRenderer::renderHtmlSidebarScript(false) : QString();

            auto writePage = [&](const QString& fileName, const QString& pageTitle, const QString& rawBody) -> bool {
                const QString finalBody = LC_HelpHtmlRenderer::rewriteHtmlResourcesToAssetsDir(
                    rawBody, assetsDirPath, QStringLiteral("assets/"), resourceToAssetRelPath, docResources);
                const QString sidebarHtml = includeSidebar
                                                ? LC_HelpHtmlRenderer::renderHtmlSidebarToc(
                                                    LC_CheatsheetGenerator::tr("Table of Contents"), sidebarEntries, fileName)
                                                : QString();
                const QString fullHtml = LC_HelpHtmlRenderer::wrapBrowserHtmlDocument(
                    pageTitle, css, QStringLiteral("action-doc"), finalBody, sidebarHtml, scriptHtml);
                return LC_PrintExportHelper::writeHtmlFile(parent, outDir.filePath(fileName), fullHtml, createdFiles);
            };

            if (!isGrouped) {
                LC_PrintExportHelper::updateProgress(progress.get(), 50, LC_CheatsheetGenerator::tr("Writing index.html..."));
                QString rawBody = renderCheatsheetHtmlHeader(options, totalItems, 0);
                if (!categories.isEmpty()) {
                    rawBody += renderFlatColumnsHtml(categories.first());
                }
                completed = writePage(QStringLiteral("index.html"), docTitle, rawBody);
            }
            else {
                bool failedOrCanceled = false;
                if (!LC_PrintExportHelper::updateProgress(progress.get(), 20, LC_CheatsheetGenerator::tr("Writing overview..."))) {
                    failedOrCanceled = true;
                }

                if (!failedOrCanceled) {
                    QString indexBody = renderCheatsheetHtmlHeader(options, totalItems, static_cast<int>(categories.size()));
                    indexBody += QStringLiteral(
                        "<table class=\"data-table cs-overview-table\" width=\"100%\"><thead><tr>"
                        "<th class=\"col-compact\" width=\"1%\" align=\"left\"></th>" "<th align=\"left\">%1</th>"
                        "<th class=\"col-compact\" width=\"1%\" align=\"right\">%2</th>" "</tr></thead><tbody>").arg(
                        LC_CheatsheetGenerator::tr("Category").toHtmlEscaped(), LC_CheatsheetGenerator::tr("Items").toHtmlEscaped());

                    for (int i = 0; i < categories.size(); ++i) {
                        const LC_CategoryData& cat = categories.at(i);
                        const QString cleanTitle = LC_CheatsheetHtmlHelper::cleanPlainText(cat.m_title).toHtmlEscaped();
                        const QString iconHtml = !cat.m_iconResUrl.isEmpty()
                                                     ? QStringLiteral("<img src=\"%1\" width=\"16\" height=\"16\">").arg(
                                                         cat.m_iconResUrl.toHtmlEscaped())
                                                     : QString();
                        indexBody += QStringLiteral(
                            "<tr>" "<td class=\"cs-overview-icon\" align=\"center\">%1</td>" "<td align=\"left\"><a href=\"%2\">%3</a></td>"
                            "<td class=\"col-compact\" width=\"1%\" align=\"right\">%4</td>" "</tr>").arg(
                            iconHtml, categoryFiles.at(i).toHtmlEscaped(), cleanTitle).arg(cat.m_itemRows.size());
                    }
                    indexBody += QStringLiteral("</tbody></table>");

                    if (!writePage(QStringLiteral("index.html"), docTitle, indexBody)) {
                        failedOrCanceled = true;
                    }
                }

                for (int i = 0; !failedOrCanceled && i < categories.size(); ++i) {
                    const LC_CategoryData& cat = categories.at(i);
                    const QString cleanTitle = LC_CheatsheetHtmlHelper::cleanPlainText(cat.m_title);
                    const int pct = 25 + ((i * 75) / qMax(1, static_cast<int>(categories.size())));
                    if (!LC_PrintExportHelper::updateProgress(progress.get(), pct,
                                                              LC_CheatsheetGenerator::tr("Exporting %1 / %2: %3...").arg(i + 1).arg(
                                                                  categories.size()).arg(cleanTitle))) {
                        failedOrCanceled = true;
                        break;
                    }

                    LC_HelpNavLinks navLinks;
                    navLinks.m_hasBar = true;
                    navLinks.m_upHref = QStringLiteral("index.html");
                    navLinks.m_upLabel = LC_CheatsheetGenerator::tr("Overview");
                    navLinks.m_upTooltip = LC_CheatsheetGenerator::tr("Return to cheatsheet overview");
                    if (i > 0) {
                        navLinks.m_prevHref = categoryFiles.at(i - 1);
                        navLinks.m_prevTooltip = LC_CheatsheetHtmlHelper::cleanPlainText(categories.at(i - 1).m_title);
                    }
                    if (i + 1 < categories.size()) {
                        navLinks.m_nextHref = categoryFiles.at(i + 1);
                        navLinks.m_nextTooltip = LC_CheatsheetHtmlHelper::cleanPlainText(categories.at(i + 1).m_title);
                    }

                    QString catBody = LC_HelpHtmlRenderer::renderHeader(cat.m_iconResUrl, 24, cleanTitle,
                                                                        QStringLiteral("<div class=\"doc-action-id\">%1</div>").arg(
                                                                            LC_CheatsheetGenerator::tr("%1 items").
                                                                            arg(cat.m_itemRows.size()).toHtmlEscaped()), QString(),
                                                                        LC_HelpHtmlRenderer::renderBacklinkHtml(
                                                                            QStringLiteral("index.html"),
                                                                            LC_CheatsheetGenerator::tr("Overview")));
                    catBody += renderCategoryTableHtml(cat, false);
                    catBody += LC_HelpHtmlRenderer::renderBottomNav(navLinks);

                    if (!writePage(categoryFiles.at(i), QStringLiteral("%1 — %2").arg(docTitle, cleanTitle), catBody)) {
                        failedOrCanceled = true;
                        break;
                    }
                }

                completed = !failedOrCanceled;
            }
        }

        if (!completed) {
            cleanup();
            return false;
        }

        progress->setValue(100);
        progress.reset();

        const QString absDir = outDir.absolutePath();
        const QString indexFile = outDir.filePath(QStringLiteral("index.html"));
        const QString openFilePath = QFile::exists(indexFile) ? QFileInfo(indexFile).absoluteFilePath() : QString();

        LC_PrintExportHelper::showExportCompletionConfirmation(
            parent, LC_CheatsheetGenerator::tr("Multi-page HTML cheatsheet exported successfully."), absDir, absDir, openFilePath,
            LC_CheatsheetGenerator::tr("Open in Browser"));
        return true;
    }

    void configureDocForCheatsheet(LC_PrintableIconDocument& doc, QPrinter& printer, const QMap<QUrl, QPixmap>& docResources,
                                   const QString& pureCss, qreal contentWidth, qreal maxColHeight) {
        doc.setPreloadedResources(docResources);
        if (doc.documentLayout() != nullptr) {
            doc.documentLayout()->setPaintDevice(&printer);
        }
        doc.setDocumentMargin(0.0);
        doc.setDefaultStyleSheet(pureCss);
        doc.setPageSize(QSizeF(contentWidth, maxColHeight));
    }

    bool generatePdfOrPrint(QWidget* parent, const LC_CheatsheetOptions& options, const CategoryExtractorFn& extractor) {
        const bool toPdf = (options.destination == CheatsheetDestination::PdfFile);
        if (toPdf && options.pdfFilePath.isEmpty()) {
            return false;
        }

        const LC_PrintablePageOptions pageOptions = buildPrintablePageOptions(options);
        QPrinter printer(QPrinter::ScreenResolution);
        if (!LC_PrintExportHelper::preparePrinter(parent, printer, pageOptions, toPdf, options.pdfFilePath,
                                                  LC_CheatsheetGenerator::tr("Print Cheatsheet"))) {
            return false;
        }

        bool completed = false;
        {
            auto progress = LC_PrintExportHelper::createProgressDialog(parent, QStringLiteral("CheatsheetExportProgress"),
                                                                       LC_CheatsheetGenerator::tr("Export Cheatsheet"),
                                                                       LC_CheatsheetGenerator::tr("Preparing cheatsheet..."), 100);
            progress->setMinimumDuration(100);
            QApplication::processEvents();

            const LC_WaitCursorGuard cursorGuard;

            QMap<QUrl, QPixmap> docResources;
            bool canceled = false;
            const QList<LC_CategoryData> rawCategories = extractor(docResources, progress.get(), 0, 25, canceled);
            if (canceled) {
                if (toPdf) {
                    QFile::remove(options.pdfFilePath);
                }
                return false;
            }
            const QList<LC_CategoryData> preparedCategories = prepareCategoriesForLayout(rawCategories, options);

            const QRectF pageRect = LC_PrintableHtmlRenderer::paintRectPixels(printer, pageOptions);
            const qreal contentWidth = pageRect.width();
            const qreal maxColHeight = LC_PrintableHtmlRenderer::calculateMaxContentHeight(pageRect, pageOptions);

            const int numCols = options.isLandscape ? 3 : 2;
            const qreal colGapWidth = contentWidth * 0.02;
            const qreal colWidth = (contentWidth - (numCols - 1) * colGapWidth) / numCols;

            const QString cheatsheetCssRules = buildCheatsheetCssRules(options, false);
            const QString cssTag = wrapCss(cheatsheetCssRules);

            const bool includeToc = options.groupByCategory && options.m_includeToc && !preparedCategories.isEmpty();
            const qreal packHeight = includeToc ? qMax(80.0, maxColHeight - PACKED_PAGE_SAFETY_MARGIN_PX) : maxColHeight;

            LC_PrintableIconDocument probeDoc;
            probeDoc.setPreloadedResources(docResources);
            if (probeDoc.documentLayout() != nullptr) {
                probeDoc.documentLayout()->setPaintDevice(&printer);
            }
            probeDoc.setDocumentMargin(0.0);

            QHash<QString, int> categoryFirstPageIndex;
            const QList<LC_PageData> pages = packPages(preparedCategories, numCols, colWidth, packHeight, cssTag, probeDoc,
                                                       categoryFirstPageIndex, progress.get(), 25, 35, canceled);

            if (canceled) {
                if (toPdf) {
                    QFile::remove(options.pdfFilePath);
                }
                return false;
            }

            QList<QString> pageHtmls;
            pageHtmls.reserve(pages.size());
            for (const LC_PageData& pageData : pages) {
                pageHtmls.append(assemblePageHtml(pageData, numCols));
            }

            QPainter painter(&printer);
            if (!painter.isActive()) {
                if (toPdf) {
                    QFile::remove(options.pdfFilePath);
                }
                return false;
            }
            painter.setRenderHint(QPainter::Antialiasing);

            auto renderProgress = [&progress](int currentPage, int totalPages) -> bool {
                const int pct = 60 + (totalPages > 0 ? ((currentPage + 1) * 40) / totalPages : 40);
                return LC_PrintExportHelper::updateProgress(progress.get(), pct,
                                                            LC_CheatsheetGenerator::tr("Rendering page %1 of %2...").arg(currentPage + 1).
                                                            arg(totalPages));
            };

            if (!includeToc) {
                QList<QString> styledPages;
                styledPages.reserve(pageHtmls.size());
                for (const QString& body : pageHtmls) {
                    styledPages.append(cssTag + body);
                }
                completed = LC_PrintableHtmlRenderer::renderPrepackedPages(painter, printer, styledPages, docResources, pageOptions,
                                                                           renderProgress);
            }
            else {
                const QString pureCss = LC_HelpHtmlRenderer::buildPdfCssRules(options.m_bodyFontPt, options.m_primaryFontFamily,
                                                                              options.m_monospaceFontFamily) + cheatsheetCssRules;

                LC_PrintableIconDocument tocMeasureDoc;
                configureDocForCheatsheet(tocMeasureDoc, printer, docResources, pureCss, contentWidth, maxColHeight);
                tocMeasureDoc.setHtml(renderCheatsheetPdfTocHtml(preparedCategories, QHash<QString, int>{}, true));
                const int tocPageCount = qMax(1, tocMeasureDoc.pageCount());

                QHash<QString, int> categoryPageNumbers;
                for (auto it = categoryFirstPageIndex.cbegin(); it != categoryFirstPageIndex.cend(); ++it) {
                    categoryPageNumbers.insert(it.key(), tocPageCount + it.value() + 1);
                }

                LC_PrintableIconDocument document;
                configureDocForCheatsheet(document, printer, docResources, pureCss, contentWidth, maxColHeight);

                QTextCursor cursor(&document);
                cursor.insertHtml(renderCheatsheetPdfTocHtml(preparedCategories, categoryPageNumbers, false));

                for (const QString& pageBody : pageHtmls) {
                    cursor.movePosition(QTextCursor::End);
                    QTextBlockFormat breakFmt;
                    breakFmt.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
                    cursor.insertBlock(breakFmt);
                    cursor.insertHtml(pageBody);
                }

                completed = LC_PrintableHtmlRenderer::renderContinuousDocument(painter, printer, document, pageOptions, renderProgress);
            }

            if (!completed && !toPdf) {
                printer.abort();
            }
            if (painter.isActive()) {
                painter.end();
            }

            if (completed) {
                progress->setValue(100);
            }
        }

        if (!completed) {
            if (toPdf) {
                QFile::remove(options.pdfFilePath);
            }
            return false;
        }

        LC_PrintExportHelper::showCompletionConfirmation(parent, toPdf, options.pdfFilePath,
                                                         LC_CheatsheetGenerator::tr("Cheatsheet PDF generated successfully."),
                                                         LC_CheatsheetGenerator::tr("Cheatsheet was sent to the printer successfully."));

        return true;
    }

    bool generateWithExtractor(QWidget* parent, const LC_CheatsheetOptions& options, const CategoryExtractorFn& extractor) {
        if (options.destination == CheatsheetDestination::SingleHtmlFile) {
            return generateSingleHtml(parent, options, extractor);
        }
        if (options.destination == CheatsheetDestination::MultiPageHtmlDir) {
            return generateMultiPageHtml(parent, options, extractor);
        }

        return generatePdfOrPrint(parent, options, extractor);
    }
}

bool LC_CheatsheetGenerator::generate(QWidget* parent, const LC_CheatsheetOptions& options, const QAbstractItemModel* model) {
    if (model == nullptr) {
        return false;
    }

    return generateWithExtractor(parent, options,
                                 [model, &options](QMap<QUrl, QPixmap>& docResources, LC_ProgressDialog* progress, int progressStart,
                                                   int progressSpan, bool& outCanceled) {
                                     return extractRawCategoriesFromModel(model, options, docResources, progress, progressStart,
                                                                          progressSpan, outCanceled);
                                 });
}

bool LC_CheatsheetGenerator::generate(QWidget* parent, const LC_CheatsheetOptions& options,
                                      const QList<LC_CheatsheetCategory>& categories) {
    return generateWithExtractor(parent, options,
                                 [&categories, &options](QMap<QUrl, QPixmap>& docResources, LC_ProgressDialog* progress, int progressStart,
                                                         int progressSpan, bool& outCanceled) {
                                     return extractRawCategoriesFromList(categories, options, docResources, progress, progressStart,
                                                                         progressSpan, outCanceled);
                                 });
}
