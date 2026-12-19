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

#include "lc_help_pages_provider_structured_doc.h"

#include <memory>
#include <utility>
#include <QIcon>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextTable>

#include "lc_category_browser_widget.h"
#include "lc_category_page_interface.h"
#include "lc_help_browser_widget.h"
#include "lc_help_page.h"
#include "lc_help_export_options.h"
#include "lc_help_pdf_generator.h"
#include "lc_structured_docs_formatter.h"

LC_HelpPagesProviderStructuredDoc::LC_HelpPagesProviderStructuredDoc(const LC_StructuredDocRegistryBase& registry)
    : m_registry(registry) {
}

QString LC_HelpPagesProviderStructuredDoc::groupPageId(const QString& groupId) {
    // The ids live in the registry base now, because the content names them too; these two stay
    // as the provider's own entry points so no call site has to know where they moved.
    return LC_StructuredDocRegistryBase::groupPageId(groupId);
}

QString LC_HelpPagesProviderStructuredDoc::topicPageId(const QString& docId) {
    return LC_StructuredDocRegistryBase::topicPageId(docId);
}

void LC_HelpPagesProviderStructuredDoc::populate(LC_HelpBrowserWidget* docsBrowser) {
    if (docsBrowser == nullptr) {
        return;
    }

    setBrowser(docsBrowser);
    m_searchFullContent = currentOptions().m_searchFullContent;

    for (const LC_StructuredDocGroup* group : m_registry.groups()) {
        if (group == nullptr) {
            continue;
        }
        const QString gId = group->id();
        auto page = std::make_unique<LC_HelpPage>(
            groupPageId(gId),
            group->parentPageId(),
            group->title(),
            docsBrowser->textBrowser());
        page->setSortWeight(group->sortWeight());
        if (!group->iconPath().isEmpty()) {
            page->setIcon(QIcon(group->iconPath()));
        }
        page->setToolTip(group->description());
        page->setPrimarySearchKeywords(buildGroupPrimaryKeywords(*group));
        page->setSearchKeywords(buildGroupSearchKeywords(*group, m_searchFullContent));

        page->setActivationCallback([this, gId](LC_HelpPage* docsPage) {
            renderGroupPage(gId, docsPage);
        });
        applyTitleOnlyHighlightFilter(page.get(), m_searchFullContent);
        docsBrowser->registerPage(std::move(page));
    }

    for (const LC_StructuredDocDescriptor* descriptor : m_registry.descriptors()) {
        if (descriptor == nullptr) {
            continue;
        }
        const QString dId = descriptor->id();
        auto page = std::make_unique<LC_HelpPage>(
            topicPageId(dId),
            descriptor->parentPageId(),
            descriptor->title(),
            docsBrowser->textBrowser());
        page->setSortWeight(descriptor->sortWeight());
        if (!descriptor->iconPath().isEmpty()) {
            page->setIcon(QIcon(descriptor->iconPath()));
        }
        page->setToolTip(descriptor->summary());
        page->setPrimarySearchKeywords(buildPrimaryKeywords(*descriptor));
        page->setSearchKeywords(buildSearchKeywords(*descriptor, m_searchFullContent));
        page->setActivationCallback([this, dId](LC_HelpPage* docsPage) {
            renderDescriptorPage(dId, docsPage);
        });
        applyHighlightFilter(page.get(), buildHighlightRules(*descriptor), m_searchFullContent);
        docsBrowser->registerPage(std::move(page));
    }
}

QList<LC_HelpHomePageSection> LC_HelpPagesProviderStructuredDoc::homeSections() const {
    LC_HelpHomePageSection section;
    section.m_sectionId = QStringLiteral("guides");
    section.m_title = tr("User Guides");
    section.m_intro = tr("Conceptual guides, workflows, and reference topics.");
    section.m_itemColumnLabel = tr("Guide");
    section.m_metaColumnLabel = tr("Topics");
    section.m_sortWeight = 200;

    for (const LC_StructuredDocGroup* group : m_registry.rootGroups()) {
        if (group == nullptr) {
            continue;
        }
        const int topicCount = m_registry.countTopicsInGroupTree(groupPageId(group->id()));
        LC_HelpHomePageItem item;
        item.m_pageId = groupPageId(group->id());
        item.m_href = QStringLiteral("page:") + item.m_pageId;
        item.m_title = group->title();
        item.m_description = group->description();
        item.m_iconPath = group->iconPath();
        /*
         * A group that adopts another provider's pages has no topics of its own, and this runs
         * before the category tree exists, so the count would be a well-formed zero. Content
         * that knows better says so with homeMetaText(); everything else keeps the count.
         */
        item.m_metaText = group->homeMetaText().isEmpty()
                              ? tr("%1 topics").arg(topicCount)
                              : group->homeMetaText();
        item.m_sortWeight = group->sortWeight();
        section.m_items.append(std::move(item));
    }

    for (const LC_StructuredDocDescriptor* doc : m_registry.rootDescriptors()) {
        if (doc == nullptr) {
            continue;
        }
        LC_HelpHomePageItem item;
        item.m_pageId = topicPageId(doc->id());
        item.m_href = QStringLiteral("page:") + item.m_pageId;
        item.m_title = doc->title();
        item.m_description = doc->summary();
        item.m_iconPath = doc->iconPath();
        item.m_metaText = doc->subtitle().isEmpty() ? tr("Guide") : doc->subtitle();
        item.m_sortWeight = doc->sortWeight();
        section.m_items.append(std::move(item));
    }

    if (section.m_items.isEmpty()) {
        return {};
    }
    return {section};
}

void LC_HelpPagesProviderStructuredDoc::onOptionsChanged(const LC_HelpBrowserWidgetOptions& options) {
    if (options.m_searchFullContent == m_searchFullContent) {
        return;
    }

    m_searchFullContent = options.m_searchFullContent;
    LC_HelpBrowserWidget* docsBrowser = browser();
    if (docsBrowser == nullptr || docsBrowser->categoryBrowser() == nullptr) {
        return;
    }

    LC_CategoryBrowserWidget* categoryBrowser = docsBrowser->categoryBrowser();
    for (const LC_StructuredDocGroup* group : m_registry.groups()) {
        if (group == nullptr) {
            continue;
        }
        auto* docsPage = dynamic_cast<LC_HelpPage*>(categoryBrowser->pageById(groupPageId(group->id())));
        if (docsPage == nullptr) {
            continue;
        }
        docsPage->setPrimarySearchKeywords(buildGroupPrimaryKeywords(*group));
        docsPage->setSearchKeywords(buildGroupSearchKeywords(*group, m_searchFullContent));
        applyTitleOnlyHighlightFilter(docsPage, m_searchFullContent);
    }

    for (const LC_StructuredDocDescriptor* descriptor : m_registry.descriptors()) {
        if (descriptor == nullptr) {
            continue;
        }
        auto* docsPage = dynamic_cast<LC_HelpPage*>(categoryBrowser->pageById(topicPageId(descriptor->id())));
        if (docsPage == nullptr) {
            continue;
        }
        docsPage->setPrimarySearchKeywords(buildPrimaryKeywords(*descriptor));
        docsPage->setSearchKeywords(buildSearchKeywords(*descriptor, m_searchFullContent));
        applyHighlightFilter(docsPage, buildHighlightRules(*descriptor), m_searchFullContent);
    }
}


void LC_HelpPagesProviderStructuredDoc::appendCommonPrimaryKeywords(const QString& title, const QString& id,
                                                                    const QStringList& primaryKeywords,
                                                                    QStringList& outKeywords) const {
    addIfNotEmpty(outKeywords, title, true);
    addIfNotEmpty(outKeywords, id, true);
    for (const QString& kw : primaryKeywords) {
        addIfNotEmpty(outKeywords, kw, true);
    }
}

void LC_HelpPagesProviderStructuredDoc::appendSectionSearchKeywords(const QList<LC_StructuredDocSection>& sections,
                                                                    bool fullContent,
                                                                    QStringList& outKeywords) const {
    for (const LC_StructuredDocSection& section : sections) {
        if (fullContent || section.searchableInPrimaryMode()) {
            addIfNotEmpty(outKeywords, section.title(), true);
            addIfNotEmpty(outKeywords, section.intro(), true);
        }

        for (const LC_StructuredDocBlock& block : section.blocks()) {
            if (block.kind() == LC_StructuredDocBlock::Kind::Table) {
                const auto& cols = block.tableColumns();
                for (const QList<LC_CompoundString>& row : block.tableRows()) {
                    for (int c = 0; c < static_cast<int>(row.size()); ++c) {
                        const bool colPrimary = (c < static_cast<int>(cols.size()))
                                                && cols.at(c).m_searchableInPrimaryMode;
                        if (fullContent || colPrimary) {
                            addIfNotEmpty(outKeywords, row.at(c).toPlainText(), true);
                        }
                    }
                }
            }
            else if (fullContent || section.searchableInPrimaryMode()) {
                addIfNotEmpty(outKeywords, LC_StructuredDocsFormatter::blockToPlainText(block), true);
            }
        }
    }
}

QStringList LC_HelpPagesProviderStructuredDoc::buildPrimaryKeywords(const LC_StructuredDocDescriptor& descriptor) const {
    QStringList keywords;
    appendCommonPrimaryKeywords(descriptor.title(), descriptor.id(), descriptor.primaryKeywords(), keywords);
    return keywords;
}

QStringList LC_HelpPagesProviderStructuredDoc::buildSearchKeywords(const LC_StructuredDocDescriptor& descriptor,
                                                                   bool fullContent) const {
    QStringList keywords = buildPrimaryKeywords(descriptor);
    addIfNotEmpty(keywords, descriptor.summary(), true);
    addIfNotEmpty(keywords, descriptor.subtitle(), true);
    appendSectionSearchKeywords(descriptor.sections(), fullContent, keywords);
    return keywords;
}

QStringList LC_HelpPagesProviderStructuredDoc::buildGroupPrimaryKeywords(const LC_StructuredDocGroup& group) const {
    QStringList keywords;
    appendCommonPrimaryKeywords(group.title(), group.id(), group.primaryKeywords(), keywords);
    return keywords;
}

QStringList LC_HelpPagesProviderStructuredDoc::buildGroupSearchKeywords(const LC_StructuredDocGroup& group,
                                                                        bool fullContent) const {
    QStringList keywords = buildGroupPrimaryKeywords(group);
    addIfNotEmpty(keywords, group.subtitle(), true);
    if (fullContent) {
        addIfNotEmpty(keywords, group.description(), true);
    }
    appendSectionSearchKeywords(group.sections(), fullContent, keywords);
    return keywords;
}

LC_HelpPagesProviderStructuredDoc::PrimaryHighlightRules LC_HelpPagesProviderStructuredDoc::buildHighlightRules(
    const LC_StructuredDocDescriptor& descriptor) const {
    PrimaryHighlightRules rules;
    for (const LC_StructuredDocSection& section : descriptor.sections()) {
        const QString anchor = LC_StructuredDocsFormatter::sectionAnchorId(descriptor.id(), section.id());
        if (section.searchableInPrimaryMode()) {
            rules.m_primarySectionAnchors.insert(anchor);
        }
        for (const LC_StructuredDocBlock& block : section.blocks()) {
            if (block.kind() != LC_StructuredDocBlock::Kind::Table) {
                continue;
            }
            const auto& cols = block.tableColumns();
            QSet<int> allowedCols;
            for (int c = 0; c < static_cast<int>(cols.size()); ++c) {
                if (cols.at(c).m_searchableInPrimaryMode) {
                    allowedCols.insert(c);
                }
            }
            if (!allowedCols.isEmpty()) {
                rules.m_tableColumnsBySectionAnchor[anchor].unite(allowedCols);
            }
        }
    }
    return rules;
}

void LC_HelpPagesProviderStructuredDoc::applyHighlightFilter(LC_HelpPage* page,
                                                     const PrimaryHighlightRules& rules,
                                                     bool fullContent) const {
    LC_HelpPagesProvider::applyHighlightFilter(
        page,
        fullContent,
        [this, rules](const QTextCursor& match) {
            return isMatchInPrimaryFields(rules, match);
        });
}

bool LC_HelpPagesProviderStructuredDoc::isMatchInPrimaryFields(const PrimaryHighlightRules& rules,
                                                       const QTextCursor& match) const {
    bool handledResult = false;
    if (checkHeadingOrAnchorMatch(match, 3, handledResult)) {
        return handledResult;
    }

    const QTextBlock block = match.block();
    const QString sectionAnchor = findEnclosingSectionAnchor(block, 3);
    QTextTable* table = match.currentTable();

    if (sectionAnchor.isEmpty()) {
        return table == nullptr;
    }

    if (table != nullptr) {
        const QTextTableCell cell = table->cellAt(match);
        if (!cell.isValid()) {
            return false;
        }
        if (rules.m_tableColumnsBySectionAnchor.contains(sectionAnchor) && table->rows() >= 2) {
            return cell.row() >= 1
                   && rules.m_tableColumnsBySectionAnchor.value(sectionAnchor).contains(cell.column());
        }
        return rules.m_primarySectionAnchors.contains(sectionAnchor);
    }

    if (rules.m_primarySectionAnchors.contains(sectionAnchor)) {
        return true;
    }

    if (rules.m_tableColumnsBySectionAnchor.value(sectionAnchor).contains(0)) {
        return isMatchInFirstBlockFragment(block, match, true);
    }

    return false;
}

void LC_HelpPagesProviderStructuredDoc::renderDescriptorPage(const QString& docId, const LC_HelpPage* page) {
    LC_HelpBrowserWidget* docsBrowser = browser();
    if (docsBrowser == nullptr) {
        return;
    }

    const LC_StructuredDocDescriptor* descriptor = m_registry.findDescriptor(docId);
    if (descriptor == nullptr) {
        return;
    }

    QString upHref;
    QString upTitle;
    resolveParentLink(page, upHref, upTitle);

    const QString pId = (page != nullptr) ? page->id() : topicPageId(docId);
    const QString html = LC_StructuredDocsFormatter::renderDocument(
        *descriptor,
        currentPalette(),
        currentHtmlOptions(),
        docsBrowser->docsOptions(),
        upHref,
        upTitle,
        docsBrowser->navLinksForPage(pId, upHref, upTitle));

    docsBrowser->setHtmlContent(html);
}

void LC_HelpPagesProviderStructuredDoc::renderGroupPage(const QString& groupId, const LC_HelpPage* page) {
    LC_HelpBrowserWidget* docsBrowser = browser();
    if (docsBrowser == nullptr) {
        return;
    }

    const LC_StructuredDocGroup* group = m_registry.findGroup(groupId);
    if (group == nullptr) {
        return;
    }

    const QString currentGroupPageId = groupPageId(groupId);
    const QList<const LC_StructuredDocGroup*> childGroups = m_registry.childGroups(currentGroupPageId);
    const QList<const LC_StructuredDocDescriptor*> childDocs = m_registry.childDescriptors(currentGroupPageId);
    const QList<LC_StructuredDocChildLink> externalChildren = collectExternalChildren(currentGroupPageId);

    QString upHref;
    QString upTitle;
    resolveParentLink(page, upHref, upTitle);

    const QString html = LC_StructuredDocsFormatter::renderGroupDocument(
        *group,
        childGroups,
        childDocs,
        currentPalette(),
        currentHtmlOptions(),
        upHref,
        upTitle,
        docsBrowser->navLinksForPage(currentGroupPageId, upHref, upTitle),
        externalChildren,
        docsBrowser->docsOptions());

    docsBrowser->setHtmlContent(html);
}

QList<LC_StructuredDocChildLink> LC_HelpPagesProviderStructuredDoc::collectExternalChildren(
    const QString& parentPageId) const {
    QList<LC_StructuredDocChildLink> children;

    LC_HelpBrowserWidget* docsBrowser = browser();
    LC_CategoryBrowserWidget* categoryBrowser =
        (docsBrowser != nullptr) ? docsBrowser->categoryBrowser() : nullptr;
    if (categoryBrowser == nullptr) {
        /*
         * No tree, no external children: the list is derived from what the browser shows, and
         * without it the group page is the page this registry alone describes - which is exactly
         * the pre-adoption rendering.
         */
        return children;
    }

    /*
     * The registry children are subtracted rather than filtered by page-id prefix: a page id
     * belongs to whoever registered it, and this file should not have to know that "group:" is
     * the actions provider's prefix. Whatever the tree lists and the registry does not is a page
     * another provider put under this group.
     */
    QSet<QString> ownPageIds;
    for (const LC_StructuredDocGroup* childGroup : m_registry.childGroups(parentPageId)) {
        if (childGroup != nullptr) {
            ownPageIds.insert(groupPageId(childGroup->id()));
        }
    }
    for (const LC_StructuredDocDescriptor* childDoc : m_registry.childDescriptors(parentPageId)) {
        if (childDoc != nullptr) {
            ownPageIds.insert(topicPageId(childDoc->id()));
        }
    }

    for (const QString& childPageId : categoryBrowser->childPageIds(parentPageId)) {
        if (childPageId.isEmpty() || ownPageIds.contains(childPageId)) {
            continue;
        }
        const LC_CategoryPageInterface* childPage = categoryBrowser->pageById(childPageId);
        if (childPage == nullptr) {
            continue;
        }
        // The tooltip is the page's one-line description: the action provider sets the group
        // description there, the same sentence this list shows after the title.
        children.append({childPageId, childPage->displayName(), childPage->toolTip()});
    }

    return children;
}

int LC_HelpPagesProviderStructuredDoc::pdfSortOrder() const {
    return 100;
}

bool LC_HelpPagesProviderStructuredDoc::ownsPdfPage(const QString& pageId) const {
    if (pageId.startsWith(QStringLiteral("guide-group:"))) {
        const QString groupId = pageId.mid(QStringLiteral("guide-group:").size());
        return m_registry.findGroup(groupId) != nullptr;
    }
    if (pageId.startsWith(QStringLiteral("topic:"))) {
        const QString docId = pageId.mid(QStringLiteral("topic:").size());
        return m_registry.findDescriptor(docId) != nullptr;
    }
    return false;
}

bool LC_HelpPagesProviderStructuredDoc::isPdfGroupPage(const QString& pageId) const {
    return pageId.startsWith(QStringLiteral("guide-group:"));
}

bool LC_HelpPagesProviderStructuredDoc::appendPdfSinglePageChunk(const QString& pageId,
                                                         [[maybe_unused]] const QString& parentPageId,
                                                         [[maybe_unused]] const QString& parentTitle,
                                                         const LC_HelpExportOptions& pdfOptions,
                                                         const LC_HelpBrowserWidgetOptions& docsOptions,
                                                         const LC_HelpHtmlOptions& htmlOptions,
                                                         bool breakBefore,
                                                         QList<LC_HelpPdfChunk>& outChunks) const {
    const QString anchorId = LC_HelpHtmlRenderer::pageAnchorId(pageId);
    const QString backLinksHtml = LC_HelpHtmlRenderer::renderPdfBackLinksHtml(
        htmlOptions.m_includePdfNavLinks,
        pdfOptions.m_includeToc,
        QString(),
        QString());

    if (pageId.startsWith(QStringLiteral("guide-group:"))) {
        const QString groupId = pageId.mid(QStringLiteral("guide-group:").size());
        const LC_StructuredDocGroup* group = m_registry.findGroup(groupId);
        if (group == nullptr) {
            return false;
        }
        LC_HelpBrowserWidgetOptions pdfGroupOptions = docsOptions;
        pdfGroupOptions.m_includeToc = pdfOptions.m_includeActionToc;

        QString html = LC_HelpHtmlRenderer::renderPdfAnchorBlock(anchorId, breakBefore);
        html += LC_StructuredDocsFormatter::renderGroupBodyFragment(
            *group,
            m_registry.childGroups(pageId),
            m_registry.childDescriptors(pageId),
            htmlOptions,
            QString(),
            QString(),
            LC_HelpNavLinks{},
            backLinksHtml,
            collectExternalChildren(pageId),
            pdfGroupOptions);

        outChunks.append(LC_HelpPdfChunk{group->title(), html, breakBefore});
        return true;
    }

    if (pageId.startsWith(QStringLiteral("topic:"))) {
        const QString docId = pageId.mid(QStringLiteral("topic:").size());
        const LC_StructuredDocDescriptor* descriptor = m_registry.findDescriptor(docId);
        if (descriptor == nullptr) {
            return false;
        }
        LC_HelpBrowserWidgetOptions pdfTopicOptions = docsOptions;
        pdfTopicOptions.m_includeToc = pdfOptions.m_includeActionToc;

        QString html = LC_HelpHtmlRenderer::renderPdfAnchorBlock(anchorId, breakBefore);
        html += LC_StructuredDocsFormatter::renderBodyFragment(
            *descriptor,
            htmlOptions,
            pdfTopicOptions,
            QString(),
            QString(),
            LC_HelpNavLinks{},
            backLinksHtml);
        outChunks.append({descriptor->title(), html, breakBefore});
        return true;
    }

    return false;
}

bool LC_HelpPagesProviderStructuredDoc::appendPdfTreeNodeChunk(const QString& pageId,
                                                       int depth,
                                                       const QString& parentPageId,
                                                       const QString& parentTitle,
                                                       const LC_HelpExportOptions& pdfOptions,
                                                       const LC_HelpBrowserWidgetOptions& docsOptions,
                                                       const LC_HelpHtmlOptions& htmlOptions,
                                                       bool& hasEmittedContent,
                                                       QList<LC_HelpPdfChunk>& outChunks) const {
    const QString anchorId = LC_HelpHtmlRenderer::pageAnchorId(pageId);

    if (pageId.startsWith(QStringLiteral("guide-group:"))) {
        const QString groupId = pageId.mid(QStringLiteral("guide-group:").size());
        const LC_StructuredDocGroup* group = m_registry.findGroup(groupId);
        if (group == nullptr) {
            return false;
        }

        const bool isChapter = (depth == 0);
        const bool breakBefore = isChapter && hasEmittedContent;
        const int groupIconPx = isChapter
                                    ? LC_HelpHtmlRenderer::titleIconSizePx(htmlOptions)
                                    : LC_HelpHtmlRenderer::subgroupIconSizePx(htmlOptions);

        QString html = LC_HelpHtmlRenderer::renderPdfAnchorBlock(anchorId, breakBefore);
        html += LC_HelpHtmlRenderer::renderPdfGroupHeader(
            group->iconPath(),
            groupIconPx,
            group->title(),
            group->description(),
            isChapter);

        outChunks.append({group->title(), html, breakBefore});
        hasEmittedContent = true;
        return true;
    }

    if (pageId.startsWith(QStringLiteral("topic:"))) {
        const QString docId = pageId.mid(QStringLiteral("topic:").size());
        const LC_StructuredDocDescriptor* descriptor = m_registry.findDescriptor(docId);
        if (descriptor == nullptr) {
            return false;
        }

        const bool breakBefore = (depth == 0 || pdfOptions.m_oneTopicPerPage) && hasEmittedContent;

        LC_HelpBrowserWidgetOptions pdfTopicOptions = docsOptions;
        pdfTopicOptions.m_includeToc = pdfOptions.m_includeActionToc;

        QString upHref;
        const QString backLinksHtml = LC_HelpHtmlRenderer::renderPdfTreeBackLinks(
            htmlOptions,
            pdfOptions.m_includeToc,
            parentPageId,
            parentTitle,
            upHref);

        QString html = LC_HelpHtmlRenderer::renderPdfAnchorBlock(anchorId, breakBefore);
        html += LC_StructuredDocsFormatter::renderBodyFragment(
            *descriptor,
            htmlOptions,
            pdfTopicOptions,
            upHref,
            parentTitle,
            LC_HelpNavLinks{},
            backLinksHtml);

        outChunks.append({descriptor->title(), html, breakBefore});
        hasEmittedContent = true;
        return true;
    }

    return false;
}

QString LC_HelpPagesProviderStructuredDoc::renderHtmlExportPageBody(const QString& pageId,
                                                            const QString& parentPageId,
                                                            const QString& parentTitle,
                                                            const LC_HelpBrowserWidgetOptions& docsOptions,
                                                            const LC_HelpHtmlOptions& htmlOptions,
                                                            const LC_HelpNavLinks& navLinks) const {
    QString upHref;
    QString resolvedTitle;
    resolveHtmlExportParent(parentPageId, parentTitle, upHref, resolvedTitle);

    if (pageId.startsWith(QStringLiteral("guide-group:"))) {
        const QString groupId = pageId.mid(QStringLiteral("guide-group:").size());
        const LC_StructuredDocGroup* group = m_registry.findGroup(groupId);
        if (group == nullptr) {
            return QString();
        }
        return LC_StructuredDocsFormatter::renderGroupBodyFragment(
            *group,
            m_registry.childGroups(pageId),
            m_registry.childDescriptors(pageId),
            htmlOptions,
            upHref,
            resolvedTitle,
            navLinks,
            QString(),
            collectExternalChildren(pageId),
            docsOptions);
    }

    if (pageId.startsWith(QStringLiteral("topic:"))) {
        const QString docId = pageId.mid(QStringLiteral("topic:").size());
        const LC_StructuredDocDescriptor* descriptor = m_registry.findDescriptor(docId);
        if (descriptor == nullptr) {
            return QString();
        }
        return LC_StructuredDocsFormatter::renderBodyFragment(
            *descriptor,
            htmlOptions,
            docsOptions,
            upHref,
            resolvedTitle,
            navLinks);
    }

    return QString();
}


namespace {
    /*
     * The only text of a structured document that can carry a link is a compound string: the
     * markdown parser turns every link syntax into a placeholder before the content reaches the
     * registry, while titles, intros, summaries and the child lists are plain strings. The context
     * names the section and the block kind, which is what the author needs to find the source line.
     */
    QString blockKindLabel(LC_StructuredDocBlock::Kind kind) {
        switch (kind) {
            case LC_StructuredDocBlock::Kind::Paragraphs:
                return QStringLiteral("paragraphs");
            case LC_StructuredDocBlock::Kind::Bullets:
                return QStringLiteral("bullets");
            case LC_StructuredDocBlock::Kind::Steps:
                return QStringLiteral("steps");
            case LC_StructuredDocBlock::Kind::KeyValue:
                return QStringLiteral("key values");
            case LC_StructuredDocBlock::Kind::Table:
                return QStringLiteral("table");
            case LC_StructuredDocBlock::Kind::Figure:
                return QStringLiteral("figure");
            case LC_StructuredDocBlock::Kind::MediaText:
                return QStringLiteral("media text");
            case LC_StructuredDocBlock::Kind::CodeBlock:
                return QStringLiteral("code block");
            case LC_StructuredDocBlock::Kind::Notice:
                return QStringLiteral("notice");
            case LC_StructuredDocBlock::Kind::IconLinks:
                return QStringLiteral("icon links");
        }
        return QStringLiteral("block");
    }

    /*
     * Mirrors renderBlock() field for field: only the text a block kind actually draws is walked,
     * so a caption left behind on a kind that does not show one cannot be reported as a dead link.
     */
    void collectBlockLinkReferences(const LC_StructuredDocBlock& block,
                                    const QString& context,
                                    QList<LC_HelpLinkReference>& outReferences) {
        const auto collectList = [&context, &outReferences](const QList<LC_CompoundString>& items) {
            for (const LC_CompoundString& item : items) {
                lcCollectHelpLinkReferences(item, context, outReferences);
            }
        };
        const auto collectSteps = [&context, &outReferences](const QList<LC_NamedDescription>& steps) {
            for (const LC_NamedDescription& step : steps) {
                lcCollectHelpLinkReferences(step.description, context, outReferences);
            }
        };

        switch (block.kind()) {
            case LC_StructuredDocBlock::Kind::Paragraphs:
                collectList(block.paragraphs());
                break;
            case LC_StructuredDocBlock::Kind::Bullets:
                collectList(block.bullets());
                break;
            case LC_StructuredDocBlock::Kind::Steps:
                collectSteps(block.steps());
                break;
            case LC_StructuredDocBlock::Kind::KeyValue:
                for (const LC_StructuredDocBlock::KeyValueItem& item : block.keyValues()) {
                    lcCollectHelpLinkReferences(item.m_value, context, outReferences);
                }
                break;
            case LC_StructuredDocBlock::Kind::Table:
                for (const QList<LC_CompoundString>& row : block.tableRows()) {
                    collectList(row);
                }
                break;
            case LC_StructuredDocBlock::Kind::Figure:
                lcCollectHelpLinkReferences(block.caption(), context, outReferences);
                break;
            case LC_StructuredDocBlock::Kind::MediaText:
                collectList(block.paragraphs());
                collectList(block.bullets());
                collectSteps(block.steps());
                lcCollectHelpLinkReferences(block.caption(), context, outReferences);
                break;
            case LC_StructuredDocBlock::Kind::CodeBlock:
                lcCollectHelpLinkReferences(block.caption(), context, outReferences);
                break;
            case LC_StructuredDocBlock::Kind::Notice:
                lcCollectHelpLinkReferences(block.noticeText(), context, outReferences);
                break;
            case LC_StructuredDocBlock::Kind::IconLinks:
                /*
                 * An icon link keeps its href as written rather than as a placeholder, and the
                 * renderer resolves that href per output format; repeating that resolution here
                 * would be a second implementation of the same rules, not a check.
                 */
                break;
        }
    }

    void collectSectionLinkReferences(const QList<LC_StructuredDocSection>& sections,
                                      QList<LC_HelpLinkReference>& outReferences) {
        for (const LC_StructuredDocSection& section : sections) {
            for (const LC_StructuredDocBlock& block : section.blocks()) {
                const QString context = QStringLiteral("section '%1' / %2")
                                            .arg(section.id(), blockKindLabel(block.kind()));
                collectBlockLinkReferences(block, context, outReferences);
            }
        }
    }
}

bool LC_HelpPagesProviderStructuredDoc::collectPageAnchorIds(const QString& pageId,
                                                             QSet<QString>& outAnchorIds) const {
    /*
     * A structured page carries its anchors twice over: the page anchor the formatter names after
     * the page id, and one anchor per section that shows a heading. Both come from the formatter's
     * own anchor builders, so the check below cannot drift away from what the page renders.
     */
    if (pageId.startsWith(QStringLiteral("topic:"))) {
        const LC_StructuredDocDescriptor* descriptor =
            m_registry.findDescriptor(pageId.mid(QStringLiteral("topic:").size()));
        if (descriptor == nullptr) {
            return false;
        }
        for (const QString& anchor : LC_StructuredDocsFormatter::topicAnchorIds(*descriptor)) {
            outAnchorIds.insert(anchor);
        }
        return true;
    }

    if (pageId.startsWith(QStringLiteral("guide-group:"))) {
        const QString groupId = pageId.mid(QStringLiteral("guide-group:").size());
        const LC_StructuredDocGroup* group = m_registry.findGroup(groupId);
        if (group == nullptr) {
            return false;
        }
        /*
         * Which category headings a group page shows depends on how many of its three child lists
         * are filled, so the lists are assembled the way renderGroupPage() assembles them; by now
         * the category tree exists, which is what the external children are read from.
         */
        const QStringList anchors = LC_StructuredDocsFormatter::groupAnchorIds(
            *group,
            m_registry.childGroups(pageId),
            m_registry.childDescriptors(pageId),
            collectExternalChildren(pageId));
        for (const QString& anchor : anchors) {
            outAnchorIds.insert(anchor);
        }
        return true;
    }

    return false;
}


bool LC_HelpPagesProviderStructuredDoc::collectPageLinkReferences(
    const QString& pageId, QList<LC_HelpLinkReference>& outReferences) const {
    /*
     * Only the sections hold text: the title, the subtitle and the description of a topic or a
     * group are plain strings written by the content file's front matter, and the child lists are
     * built from ids that finalizePages() has already registered as pages.
     */
    if (pageId.startsWith(QStringLiteral("topic:"))) {
        const LC_StructuredDocDescriptor* descriptor =
            m_registry.findDescriptor(pageId.mid(QStringLiteral("topic:").size()));
        if (descriptor == nullptr) {
            return false;
        }
        collectSectionLinkReferences(descriptor->sections(), outReferences);
        return true;
    }

    if (pageId.startsWith(QStringLiteral("guide-group:"))) {
        const LC_StructuredDocGroup* group =
            m_registry.findGroup(pageId.mid(QStringLiteral("guide-group:").size()));
        if (group == nullptr) {
            return false;
        }
        collectSectionLinkReferences(group->sections(), outReferences);
        return true;
    }

    return false;
}


