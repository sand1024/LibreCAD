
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

#ifndef LC_STRUCTURED_DOCS_PROVIDER_H
#define LC_STRUCTURED_DOCS_PROVIDER_H

#include <QCoreApplication>
#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

#include "lc_help_browser_widget.h"
#include "lc_help_browser_widget_options.h"
#include "lc_help_pages_provider.h"
#include "lc_structured_doc_registry_base.h"
#include "lc_structured_docs_formatter.h"

class QTextCursor;
class LC_HelpBrowserWidget;
class LC_HelpPage;

class LC_HelpPagesProviderStructuredDoc : public LC_HelpPagesProvider {
    Q_DECLARE_TR_FUNCTIONS(LC_StructuredDocsProvider)
public:
    struct PrimaryHighlightRules {
        QSet<QString> m_primarySectionAnchors;
        QHash<QString, QSet<int>> m_tableColumnsBySectionAnchor;
    };

    /*
     * The pages are made from the registry the widget owns; the provider keeps a reference and
     * holds no content of its own. The reference has to outlive the provider, which is what
     * LC_HelpBrowserWidget::setStructuredDocRegistry() and the member order there guarantee.
     */
    explicit LC_HelpPagesProviderStructuredDoc(const LC_StructuredDocRegistryBase& registry);
    ~LC_HelpPagesProviderStructuredDoc() override = default;

    void populate(LC_HelpBrowserWidget* browser) override;
    QList<LC_HelpHomePageSection> homeSections() const override;
    void onOptionsChanged(const LC_HelpBrowserWidgetOptions& options) override;

    int pdfSortOrder() const override;
    bool ownsPdfPage(const QString& pageId) const override;
    bool isPdfGroupPage(const QString& pageId) const override;
    bool appendPdfSinglePageChunk(const QString& pageId,
                                  const QString& parentPageId,
                                  const QString& parentTitle,
                                  const LC_HelpExportOptions& pdfOptions,
                                  const LC_HelpBrowserWidgetOptions& docsOptions,
                                  const LC_HelpHtmlOptions& htmlOptions,
                                  bool breakBefore,
                                  QList<LC_HelpPdfChunk>& outChunks) const override;
    bool appendPdfTreeNodeChunk(const QString& pageId,
                                int depth,
                                const QString& parentPageId,
                                const QString& parentTitle,
                                const LC_HelpExportOptions& pdfOptions,
                                const LC_HelpBrowserWidgetOptions& docsOptions,
                                const LC_HelpHtmlOptions& htmlOptions,
                                bool& hasEmittedContent,
                                QList<LC_HelpPdfChunk>& outChunks) const override;
    QString renderHtmlExportPageBody(const QString& pageId, const QString& parentPageId, const QString& parentTitle,
                                     const LC_HelpBrowserWidgetOptions& docsOptions, const LC_HelpHtmlOptions& htmlOptions,
                                     const LC_HelpNavLinks& navLinks) const override;

    bool collectPageAnchorIds(const QString& pageId, QSet<QString>& outAnchorIds) const override;
    bool collectPageLinkReferences(const QString& pageId, QList<LC_HelpLinkReference>& outReferences) const override;

    static QString groupPageId(const QString& groupId);
    static QString topicPageId(const QString& docId);

private:
    void appendCommonPrimaryKeywords(const QString& title, const QString& id,
                                    const QStringList& primaryKeywords, QStringList& outKeywords) const;
    void appendSectionSearchKeywords(const QList<LC_StructuredDocSection>& sections,
                                     bool fullContent, QStringList& outKeywords) const;
    QStringList buildPrimaryKeywords(const LC_StructuredDocDescriptor& descriptor) const;
    QStringList buildSearchKeywords(const LC_StructuredDocDescriptor& descriptor, bool fullContent) const;
    QStringList buildGroupPrimaryKeywords(const LC_StructuredDocGroup& group) const;
    QStringList buildGroupSearchKeywords(const LC_StructuredDocGroup& group, bool fullContent) const;

    PrimaryHighlightRules buildHighlightRules(const LC_StructuredDocDescriptor& descriptor) const;
    void applyHighlightFilter(LC_HelpPage* page, const PrimaryHighlightRules& rules, bool fullContent) const;

    bool isMatchInPrimaryFields(const PrimaryHighlightRules& rules, const QTextCursor& match) const;


    void renderDescriptorPage(const QString& docId, const LC_HelpPage* page);
    void renderGroupPage(const QString& groupId, const LC_HelpPage* page);

    /*
     * The pages that sit under a group page in the category tree but are owned by another
     * provider - the action categories adopted by the "Tools Reference" book. The registry
     * cannot answer for them; the tree can, and it is the tree's order the list keeps.
     */
    QList<LC_StructuredDocChildLink> collectExternalChildren(const QString& parentPageId) const;

    const LC_StructuredDocRegistryBase& m_registry;
    bool m_searchFullContent{false};
};

#endif
