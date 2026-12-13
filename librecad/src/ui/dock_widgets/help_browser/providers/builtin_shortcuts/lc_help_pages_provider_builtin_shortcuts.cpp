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

#include "lc_help_pages_provider_builtin_shortcuts.h"

#include <memory>
#include <QAction>
#include <QApplication>
#include <QIcon>
#include <QKeySequence>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextTable>
#include <QVariant>

#include "lc_action.h"
#include "lc_action_group.h"
#include "lc_action_group_manager.h"
#include "lc_category_browser_widget.h"
#include "lc_help_browser_widget.h"
#include "lc_help_page.h"
#include "lc_group_names.h"
#include "lc_help_pdf_generator.h"
#include "lc_help_export_options.h"

LC_HelpPagesProviderBuiltinShortcuts::LC_HelpPagesProviderBuiltinShortcuts(LC_ActionGroupManager* actionGroupManager,
                                                                           QString parentPageId,
                                                                           int sortWeight)
    : m_actionGroupManager(actionGroupManager)
    , m_parentPageId(std::move(parentPageId))
    , m_sortWeight(sortWeight) {
}

QString LC_HelpPagesProviderBuiltinShortcuts::pageId() {
    return QStringLiteral("builtin-shortcuts");
}

void LC_HelpPagesProviderBuiltinShortcuts::populate(LC_HelpBrowserWidget* browser) {
    if (browser == nullptr) {
        return;
    }

    setBrowser(browser);
    m_searchFullContent = browser->docsOptions().m_searchFullContent;

    const QList<Entry> entries = collectEntries();

    auto page = std::make_unique<LC_HelpPage>(
        pageId(),
        m_parentPageId,
        tr("Canvas Built-in Shortcuts"),
        browser->textBrowser());

    updatePageSearchMetadata(page.get(), entries, false);

    page->setSortWeight(m_sortWeight);
    page->setIcon(QIcon(QStringLiteral(":/icons/cursor.lci")));
    page->setToolTip(tr("Keyboard and mouse shortcuts the drawing area handles itself while drafting, selecting and navigating."));
    page->setActivationCallback([this](LC_HelpPage* docsPage) {
        renderPage(docsPage);
    });
    
    browser->registerPage(std::move(page));
}

QString LC_HelpPagesProviderBuiltinShortcuts::buildBodyFragment(const QList<Entry>& entries,
                                                             const LC_HelpHtmlOptions& htmlOptions,
                                                             const QString& upHref,
                                                             const QString& upTitle,
                                                             const LC_HelpNavLinks& navLinks,
                                                             const QString& pdfBackLinksHtml) const {
    const bool inApp = (htmlOptions.m_mode == LC_HelpRenderMode::InApp);
    const bool hierarchicalLinks = htmlOptions.usesHierarchicalLinks();
    const QString title = tr("Canvas Built-in Shortcuts");
    const QString intro = tr(
        "Keyboard and mouse shortcuts the drawing area handles itself while drafting, selecting and navigating - no drawing tool has to be running for them to apply.");

    const QString backlinkHtml = (inApp || htmlOptions.m_includePdfNavLinks)
                                     ? LC_HelpHtmlRenderer::renderBacklinkHtml(upHref, upTitle)
                                     : QString();

    QString body;
    if (inApp || htmlOptions.m_multiPageHtml) {
        body += LC_HelpHtmlRenderer::renderPageAnchor(LC_HelpHtmlRenderer::pageAnchorId(pageId()));
    }

    body += LC_HelpHtmlRenderer::renderHeader(
        QStringLiteral(":/icons/info_cursor_enable.lci"),
        LC_HelpHtmlRenderer::headerIconSizePx(htmlOptions),
        title,
        QStringLiteral("<div class=\"doc-action-id\">%1</div>")
            .arg(tr("%1 built-in shortcuts")
                     .arg(static_cast<int>(entries.size()))
                     .toHtmlEscaped()),
        QString(),
        backlinkHtml);

    body += QStringLiteral("<p class=\"doc-summary\">%1</p>").arg(intro.toHtmlEscaped());

    body += LC_HelpHtmlRenderer::renderSectionStart(
        QStringLiteral("builtin-shortcuts-sec"),
        tr("Shortcuts"),
        QString());

    if (entries.isEmpty()) {
        body += LC_HelpHtmlRenderer::renderNotice(tr("No built-in shortcuts are registered."));
    }
    else {
        const QList<LC_HelpTableColumn> columns = {
            {tr("Tool").toHtmlEscaped(), true, 0},
            {tr("Shortcut").toHtmlEscaped(), true, 0},
            {tr("Description").toHtmlEscaped(), false, 0},
        };

        QList<LC_HelpTableRow> rows;
        rows.reserve(entries.size());
        for (const Entry& entry : entries) {
            const QString shortcutHtml = LC_HelpHtmlRenderer::formatShortcutHtml(
                entry.m_shortcutText, tr("Not Assigned"));

            LC_HelpTableRow row;
            row.m_cellsHtml = {
                QStringLiteral("<strong>%1</strong>").arg(entry.m_title.toHtmlEscaped()),
                shortcutHtml,
                entry.m_description.toHtmlEscaped(),
            };
            row.m_stackedTitleHtml = QStringLiteral("<strong>%1</strong>").arg(entry.m_title.toHtmlEscaped());
            if (!entry.m_shortcutText.isEmpty()) {
                row.m_stackedMetaHtml = QStringLiteral("<div class=\"stacked-meta\">%1: %2</div>")
                                            .arg(tr("Shortcut").toHtmlEscaped(), shortcutHtml);
            }
            if (!entry.m_description.isEmpty()) {
                row.m_stackedBodyHtml = QStringLiteral("<div class=\"stacked-block\">%1</div>")
                                            .arg(entry.m_description.toHtmlEscaped());
            }
            rows.append(std::move(row));
        }

        body += LC_HelpHtmlRenderer::renderDataTable(
            QStringLiteral("data-table"),
            columns,
            rows,
            htmlOptions.m_compactLayout);
    }

    body += LC_HelpHtmlRenderer::renderFooterNav(pdfBackLinksHtml, htmlOptions, navLinks);

    return body;
}

QString LC_HelpPagesProviderBuiltinShortcuts::buildDocumentHtml(const QList<Entry>& entries,
                                                             const QString& upHref,
                                                             const QString& upTitle) const {
    const LC_HelpHtmlOptions htmlOptions = currentHtmlOptions();
    const LC_HelpNavLinks navLinks = (browser() != nullptr)
                                         ? browser()->navLinksForPage(pageId(), upHref, upTitle)
                                         : LC_HelpNavLinks{};
    const QString body = buildBodyFragment(entries, htmlOptions, upHref, upTitle, navLinks);
    return LC_HelpHtmlRenderer::wrapStyledInAppDocument(
        tr("Canvas Built-in Shortcuts"),
        body,
        currentPalette(),
        htmlOptions);
}

int LC_HelpPagesProviderBuiltinShortcuts::pdfSortOrder() const {
    return 300;
}

bool LC_HelpPagesProviderBuiltinShortcuts::ownsPdfPage(const QString& id) const {
    return id == pageId();
}

bool LC_HelpPagesProviderBuiltinShortcuts::appendPdfSinglePageChunk(const QString& id,
                                                               [[maybe_unused]] const QString& parentPageId,
                                                               [[maybe_unused]] const QString& parentTitle,
                                                               const LC_HelpExportOptions& pdfOptions,
                                                               [[maybe_unused]] const LC_HelpBrowserWidgetOptions& docsOptions,
                                                               const LC_HelpHtmlOptions& htmlOptions,
                                                               bool breakBefore,
                                                               QList<LC_HelpPdfChunk>& outChunks) const {
    if (id != pageId()) {
        return false;
    }

    QString html = LC_HelpHtmlRenderer::renderPdfAnchorBlock(
        LC_HelpHtmlRenderer::pageAnchorId(pageId()),
        breakBefore);

    const QString backLinksHtml = LC_HelpHtmlRenderer::renderPdfBackLinksHtml(
        htmlOptions.m_includePdfNavLinks,
        pdfOptions.m_includeToc,
        QString(),
        QString());

    html += buildBodyFragment(collectEntries(),
                              htmlOptions,
                              QString(),
                              QString(),
                              LC_HelpNavLinks{},
                              backLinksHtml);

    outChunks.append({tr("Canvas Built-in Shortcuts"), html, breakBefore});
    return true;
}

bool LC_HelpPagesProviderBuiltinShortcuts::appendPdfTreeNodeChunk(const QString& id,
                                                             int depth,
                                                             const QString& parentPageId,
                                                             const QString& parentTitle,
                                                             const LC_HelpExportOptions& pdfOptions,
                                                             const LC_HelpBrowserWidgetOptions& docsOptions,
                                                             const LC_HelpHtmlOptions& htmlOptions,
                                                             bool& hasEmittedContent,
                                                             QList<LC_HelpPdfChunk>& outChunks) const {
    Q_UNUSED(docsOptions);

    if (id != pageId()) {
        return false;
    }

    const bool breakBefore = (depth == 0 || pdfOptions.m_oneTopicPerPage) && hasEmittedContent;
    const QString anchorClass = breakBefore
                                    ? QStringLiteral("pdf-anchor-block pdf-page-break")
                                    : QStringLiteral("pdf-anchor-block");
    const QString anchorId = LC_HelpHtmlRenderer::pageAnchorId(pageId());

    QString html = QStringLiteral("<div class=\"%1\"><a name=\"%2\">&nbsp;</a></div>")
                       .arg(anchorClass, anchorId.toHtmlEscaped());

    const QString parentAnchor = LC_HelpHtmlRenderer::pageAnchorId(parentPageId);
    QString upHref;
    if (!parentAnchor.isEmpty()) {
        upHref = QStringLiteral("#") + parentAnchor;
    }
    const QString backLinksHtml = LC_HelpHtmlRenderer::renderPdfBackLinksHtml(
        htmlOptions.m_includePdfNavLinks,
        pdfOptions.m_includeToc,
        parentAnchor,
        parentTitle);

    html += buildBodyFragment(collectEntries(),
                              htmlOptions,
                              upHref,
                              parentTitle,
                              LC_HelpNavLinks{},
                              backLinksHtml);

    outChunks.append({tr("Canvas Built-in Shortcuts"), html, breakBefore});
    hasEmittedContent = true;
    return true;
}

bool LC_HelpPagesProviderBuiltinShortcuts::handleAnchorClicked(const QUrl& url) {
    if (browser() == nullptr) {
        return false;
    }

    const QString raw = url.toString();
    if (raw == pageId()) {
        return browser()->selectTopic(pageId());
    }
    return false;
}

void LC_HelpPagesProviderBuiltinShortcuts::onOptionsChanged(const LC_HelpBrowserWidgetOptions& options) {
    if (browser() == nullptr || browser()->categoryBrowser() == nullptr) {
        return;
    }

    m_searchFullContent = options.m_searchFullContent;
    auto* docsPage = dynamic_cast<LC_HelpPage*>(browser()->categoryBrowser()->pageById(pageId()));
    updatePageSearchMetadata(docsPage, collectEntries(), false);
}

QList<LC_HelpPagesProviderBuiltinShortcuts::Entry> LC_HelpPagesProviderBuiltinShortcuts::collectEntries() const {
    QList<Entry> entries;

    const LC_ActionGroup* group = (m_actionGroupManager != nullptr)
                                      ? m_actionGroupManager->getGroupByName(LC_GroupNames::BUILTIN_SYSTEM)
                                      : nullptr;
    if (group == nullptr) {
        return entries;
    }

    const QList<QAction*> actions = group->actions();
    entries.reserve(actions.size());
    for (QAction* action : actions) {
        if (action == nullptr || action->objectName().startsWith(QLatin1String("SysCmd"))) {
            continue;
        }

        Entry entry;
        entry.m_title = action->text().remove(QLatin1Char('&')).trimmed();
        const QVariant customText = action->property(LC_ActionKeys::PROP_CUSTOM_SHORTCUT_TEXT);
        entry.m_shortcutText = (customText.isValid() && !customText.toString().isEmpty())
                                   ? customText.toString()
                                   : action->shortcut().toString(QKeySequence::NativeText);
        if (const auto* lcAction = qobject_cast<const LC_Action*>(action); lcAction != nullptr) {
            entry.m_description = lcAction->description();
        }
        entries.append(std::move(entry));
    }

    return entries;
}

QStringList LC_HelpPagesProviderBuiltinShortcuts::buildPrimaryKeywords(const QList<Entry>& entries) const {
    QStringList keywords = {
        tr("Canvas Built-in Shortcuts"),
        tr("Built-in"),
        tr("Canvas"),
        tr("Shortcuts"),
        tr("Gestures"),
        tr("Drafting"),
        tr("Navigation"),
        tr("Selection Pointer"),
    };

    for (const Entry& entry : entries) {
        addIfNotEmpty(keywords, entry.m_title);
        addIfNotEmpty(keywords, entry.m_shortcutText);
    }

    return keywords;
}

QStringList LC_HelpPagesProviderBuiltinShortcuts::buildSearchKeywords(const QList<Entry>& entries,
                                                                 bool fullContent) const {
    QStringList keywords = buildPrimaryKeywords(entries);
    if (fullContent) {
        for (const Entry& entry : entries) {
            addIfNotEmpty(keywords, entry.m_description);
        }
    }
    return keywords;
}

void LC_HelpPagesProviderBuiltinShortcuts::applyHighlightFilter(LC_HelpPage* page, bool fullContent) const {
    LC_HelpPagesProvider::applyHighlightFilter(page, fullContent, [this](const QTextCursor& match) {
        return isMatchInPrimaryFields(match);
    });
}

bool LC_HelpPagesProviderBuiltinShortcuts::isMatchInPrimaryFields(const QTextCursor& match) const {
    bool handledResult = false;
    if (checkHeadingOrAnchorMatch(match, 2, handledResult)) {
        return handledResult;
    }

    const QTextBlock block = match.block();
    const QString sectionAnchor = findEnclosingSectionAnchor(block, 2);

    QTextTable* table = match.currentTable();
    if (sectionAnchor.isEmpty()) {
        return table == nullptr;
    }

    if (table != nullptr) {
        const QTextTableCell cell = table->cellAt(match);
        return cell.isValid() && cell.row() >= 1 && (cell.column() == 0 || cell.column() == 1);
    }

    if (isMatchInFirstBlockFragment(block, match, true)) {
        return true;
    }

    const QString shortcutPrefix = tr("Shortcut") + QLatin1Char(':');
    const QString text = block.text();
    if (text.startsWith(shortcutPrefix)) {
        const int colonIdx = text.indexOf(QLatin1Char(':'));
        return (colonIdx >= 0) && (match.selectionStart() - block.position() > colonIdx);
    }

    return false;
}

void LC_HelpPagesProviderBuiltinShortcuts::renderPage(LC_HelpPage* page) {
    if (browser() == nullptr) {
        return;
    }

    const QList<Entry> entries = collectEntries();

    updatePageSearchMetadata(page, entries, true);

    QString upHref = QStringLiteral("home");
    QString upTitle = tr("Home");
    resolveParentLink(page, upHref, upTitle);
    browser()->setHtmlContent(buildDocumentHtml(entries, upHref, upTitle));
}

QString LC_HelpPagesProviderBuiltinShortcuts::renderHtmlExportPageBody(const QString& id,
                                                                  const QString& parentPageId,
                                                                  const QString& parentTitle,
                                                                  [[maybe_unused]]const LC_HelpBrowserWidgetOptions& docsOptions,
                                                                  const LC_HelpHtmlOptions& htmlOptions,
                                                                  const LC_HelpNavLinks& navLinks) const {

    if (id != pageId()) {
        return QString();
    }
    QString upHref;
    QString resolvedTitle;
    resolveHtmlExportParent(parentPageId, parentTitle, upHref, resolvedTitle);

    return buildBodyFragment(collectEntries(), htmlOptions, upHref, resolvedTitle, navLinks);
}

bool LC_HelpPagesProviderBuiltinShortcuts::updatePageSearchMetadata(LC_HelpPage* page,
                                                               const QList<Entry>& entries,
                                                               bool rebuildIndexIfChanged) {
    if (page == nullptr) {
        return false;
    }
    const QStringList primaryKeywords = buildPrimaryKeywords(entries);
    const QStringList searchKeywords = buildSearchKeywords(entries, m_searchFullContent);
    const bool changed = (searchKeywords != m_lastSearchKeywords);
    m_lastSearchKeywords = searchKeywords;

    page->setPrimarySearchKeywords(primaryKeywords);
    page->setSearchKeywords(searchKeywords);
    applyHighlightFilter(page, m_searchFullContent);

    if (changed && rebuildIndexIfChanged && browser() != nullptr && browser()->categoryBrowser() != nullptr) {
        browser()->categoryBrowser()->rebuildSearchIndex();
    }
    return changed;
}
