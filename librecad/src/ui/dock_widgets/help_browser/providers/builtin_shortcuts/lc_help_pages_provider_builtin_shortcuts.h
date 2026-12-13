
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

#ifndef LC_BUILTIN_SHORTCUTS_DOCS_PROVIDER_H
#define LC_BUILTIN_SHORTCUTS_DOCS_PROVIDER_H

#include <QList>
#include <QString>

#include "lc_help_html_renderer.h"
#include "lc_help_browser_widget_options.h"
#include "lc_help_pages_provider.h"

class QTextCursor;
class LC_ActionGroupManager;
class LC_DocsBrowserWidget;
class LC_HelpPage;

class LC_HelpPagesProviderBuiltinShortcuts : public LC_HelpPagesProvider {
    Q_DECLARE_TR_FUNCTIONS(LC_BuiltinShortcutsDocsProvider)
public:
    struct Entry {
        QString m_title;
        QString m_shortcutText;
        QString m_description;
    };

    explicit LC_HelpPagesProviderBuiltinShortcuts(LC_ActionGroupManager* actionGroupManager,
                                             QString parentPageId = QStringLiteral("group:pointer"),
                                             int sortWeight = 0);
    ~LC_HelpPagesProviderBuiltinShortcuts() override = default;

    void populate(LC_HelpBrowserWidget* browser) override;
    bool handleAnchorClicked(const QUrl& url) override;
    void onOptionsChanged(const LC_HelpBrowserWidgetOptions& options) override;

    int pdfSortOrder() const override;
    bool ownsPdfPage(const QString& pageId) const override;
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

    static QString pageId();

    QString renderHtmlExportPageBody(const QString& id, const QString& parentPageId, const QString& parentTitle,
                                     const LC_HelpBrowserWidgetOptions& docsOptions, const LC_HelpHtmlOptions& htmlOptions,
                                     const LC_HelpNavLinks& navLinks) const override;
private:
    QList<Entry> collectEntries() const;
    QStringList buildPrimaryKeywords(const QList<Entry>& entries) const;
    QStringList buildSearchKeywords(const QList<Entry>& entries, bool fullContent) const;
    void applyHighlightFilter(LC_HelpPage* page, bool fullContent) const;
    bool isMatchInPrimaryFields(const QTextCursor& match) const;
    bool updatePageSearchMetadata(LC_HelpPage* page, const QList<Entry>& entries, bool rebuildIndexIfChanged);

    void renderPage(LC_HelpPage* page);
    QString buildBodyFragment(const QList<Entry>& entries,
                              const LC_HelpHtmlOptions& htmlOptions,
                              const QString& upHref,
                              const QString& upTitle,
                              const LC_HelpNavLinks& navLinks,
                              const QString& pdfBackLinksHtml = QString()) const;
    QString buildDocumentHtml(const QList<Entry>& entries,
                              const QString& upHref,
                              const QString& upTitle) const;

    LC_ActionGroupManager* m_actionGroupManager{nullptr};
    QString m_parentPageId;
    int m_sortWeight{0};
    bool m_searchFullContent{false};
    QStringList m_lastSearchKeywords;
};

#endif
