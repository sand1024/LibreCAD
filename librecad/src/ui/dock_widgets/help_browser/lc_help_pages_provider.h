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

#ifndef LC_DOCS_PROVIDER_H
#define LC_DOCS_PROVIDER_H

#include <QList>
#include <QString>
#include <QUrl>

#include "lc_help_html_renderer.h"

class QTextBlock;
class QTextCursor;
class LC_HelpPage;
class LC_CategoryPageInterface;
class LC_HelpBrowserWidget;
struct LC_HelpNavLinks;
struct LC_HelpBrowserWidgetOptions;
struct LC_HelpPdfChunk;
struct LC_HelpExportOptions;

struct LC_HelpHomePageItem {
    QString m_pageId;
    QString m_href;
    QString m_title;
    QString m_description;
    QString m_iconPath;
    QString m_metaText;
    int m_sortWeight{100};
};

struct LC_HelpHomePageSection {
    QString m_sectionId;
    QString m_title;
    QString m_intro;
    QString m_itemColumnLabel;
    QString m_metaColumnLabel;
    int m_sortWeight{100};
    QList<LC_HelpHomePageItem> m_items;
};

class LC_HelpPagesProvider {
    Q_DECLARE_TR_FUNCTIONS(LC_HelpPagesProvider)
public:
    virtual ~LC_HelpPagesProvider() = default;
    virtual void populate(LC_HelpBrowserWidget* browser) = 0;

    virtual void onOptionsChanged([[maybe_unused]] const LC_HelpBrowserWidgetOptions& options) {}

    virtual int pdfSortOrder() const {
        return 1000;
    }

    virtual bool ownsPdfPage([[maybe_unused]] const QString& pageId) const {
        return false;
    }

    virtual bool isPdfGroupPage([[maybe_unused]] const QString& pageId) const {
        return false;
    }

    virtual QString pdfAnchorForPage(const QString& pageId) const {
        return LC_HelpHtmlRenderer::pageAnchorId(pageId);
    }

    virtual bool appendPdfSinglePageChunk([[maybe_unused]] const QString& pageId, [[maybe_unused]] const QString& parentPageId,
                                          [[maybe_unused]] const QString& parentTitle,
                                          [[maybe_unused]] const LC_HelpExportOptions& pdfOptions,
                                          [[maybe_unused]] const LC_HelpBrowserWidgetOptions& docsOptions,
                                          [[maybe_unused]] const LC_HelpHtmlOptions& htmlOptions, [[maybe_unused]] bool breakBefore,
                                          [[maybe_unused]] QList<LC_HelpPdfChunk>& outChunks) const {
        return false;
    }

    virtual bool appendPdfTreeNodeChunk([[maybe_unused]] const QString& pageId, [[maybe_unused]] int depth,
                                        [[maybe_unused]] const QString& parentPageId, [[maybe_unused]] const QString& parentTitle,
                                        [[maybe_unused]] const LC_HelpExportOptions& pdfOptions,
                                        [[maybe_unused]] const LC_HelpBrowserWidgetOptions& docsOptions,
                                        [[maybe_unused]] const LC_HelpHtmlOptions& htmlOptions, [[maybe_unused]] bool& hasEmittedContent,
                                        QList<LC_HelpPdfChunk>& outChunks) const {
        return false;
    }

    virtual bool hasTransientPdfPage() const {
        return false;
    }

    virtual QString transientPdfPageLabel() const {
        return QString();
    }

    virtual bool appendTransientPdfChunk([[maybe_unused]] const LC_HelpExportOptions& pdfOptions,
                                         [[maybe_unused]] const LC_HelpBrowserWidgetOptions& docsOptions,
                                         [[maybe_unused]] const LC_HelpHtmlOptions& htmlOptions, [[maybe_unused]] bool breakBefore,
                                         [[maybe_unused]] QList<LC_HelpPdfChunk>& outChunks) const {
        return false;
    }

    virtual bool handleAnchorClicked([[maybe_unused]] const QUrl& url) {
        return false;
    }

    virtual QList<LC_HelpHomePageSection> homeSections() const {
        return {};
    }

    virtual QString renderHtmlExportPageBody([[maybe_unused]] const QString& pageId, [[maybe_unused]] const QString& parentPageId,
                                             [[maybe_unused]] const QString& parentTitle,
                                             [[maybe_unused]] const LC_HelpBrowserWidgetOptions& docsOptions,
                                             [[maybe_unused]] const LC_HelpHtmlOptions& htmlOptions,
                                             [[maybe_unused]] const LC_HelpNavLinks& navLinks) const {
        return QString();
    }

    virtual QString renderTransientHtmlExportPageBody([[maybe_unused]] const LC_HelpBrowserWidgetOptions& docsOptions,
                                                      [[maybe_unused]] const LC_HelpHtmlOptions& htmlOptions,
                                                      [[maybe_unused]] const LC_HelpNavLinks& navLinks) const {
        return QString();
    }

protected:
    void setBrowser(LC_HelpBrowserWidget* browser);
    LC_HelpBrowserWidget* browser() const;

    const LC_HelpBrowserWidgetOptions& currentOptions() const;
    LC_HelpHtmlOptions currentHtmlOptions() const;
    QPalette currentPalette() const;

    void resolveParentLink(const LC_CategoryPageInterface* page, QString& outHref, QString& outTitle, bool prefixPageScheme = true) const;
    static void resolveHtmlExportParent(const QString& parentPageId, const QString& parentTitle, QString& outUpHref, QString& outUpTitle);
    static void addIfNotEmpty(QStringList& target, const LC_CompoundString& value, bool trim = false);
    static void addIfNotEmpty(QStringList& target, const QString& value, bool trim = false);
    static void applyHighlightFilter(LC_HelpPage* page, bool fullContent, std::function<bool(const QTextCursor&)> filter);
    static void applyTitleOnlyHighlightFilter(LC_HelpPage* page, bool fullContent);
    static bool isTitleOnlySearchMatch(const QTextCursor& match);
    static bool checkHeadingOrAnchorMatch(const QTextCursor& match, int maxIgnoredHeadingLevel, bool& outResult);
    static QString findEnclosingSectionAnchor(const QTextBlock& block, int maxHeadingLevel = 2);
    static bool isMatchInFirstBlockFragment(const QTextBlock& block, const QTextCursor& match, bool requireBold = false);

private:
    LC_HelpBrowserWidget* m_browser{nullptr};
};

#endif
