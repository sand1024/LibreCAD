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
#include <QSet>
#include <QString>
#include <QUrl>

#include "lc_help_html_renderer.h"
#include "lc_msg_text.h"

class QTextBlock;
class QTextCursor;
class QWidget;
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

/*
 * One cross-reference found in the content of a page, collected before the page is shown so
 * finalizePages() can report the ones that lead nowhere.
 *
 * The kind and the two ids are exactly what the renderer turns into an href, and therefore what
 * the browser follows when the link is clicked, so the validator never has to read anything back
 * out of the rendered HTML.
 */
struct LC_HelpLinkReference {
    LC_StringLinkKind m_kind{LC_StringLinkKind::None};
    QString m_targetId;      // page, action or group id as written; empty for Anchor links
    QString m_targetAnchor;  // anchor inside the target page, may be empty
    QString m_context;       // where in the source page the link sits, for the log line only
};

/*
 * Appends one reference per link placeholder in \a text. Free rather than a member of a provider,
 * so every provider that walks page content reads the links the same way: through the
 * placeholders, after the parser has already turned every link syntax into one. \a context names
 * the field or section the text belongs to and is carried into the log line unchanged.
 */
inline void lcCollectHelpLinkReferences(const LC_CompoundString& text,
                                        const QString& context,
                                        QList<LC_HelpLinkReference>& outReferences) {
    for (const LC_CompoundStringPlaceholder& placeholder : text.placeholders()) {
        if (!placeholder.isLink()) {
            continue;
        }
        LC_HelpLinkReference reference;
        reference.m_kind = placeholder.linkKind;
        reference.m_targetId = placeholder.targetId;
        reference.m_targetAnchor = placeholder.targetAnchor;
        reference.m_context = context;
        outReferences.append(reference);
    }
}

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

    /*
     * The anchor names the page with \a pageId renders, as the "<a name=...>" the browser scrolls
     * to. Returning false means "this provider does not know this page", and the link validator
     * then stays silent about anchors pointing into it instead of guessing.
     */
    virtual bool collectPageAnchorIds([[maybe_unused]] const QString& pageId,
                                      [[maybe_unused]] QSet<QString>& outAnchorIds) const {
        return false;
    }

    /*
     * Every internal link the page with \a pageId carries, in document order. Report-only: the
     * widget logs the ones whose target page or anchor does not exist and changes nothing.
     */
    virtual bool collectPageLinkReferences([[maybe_unused]] const QString& pageId,
                                           [[maybe_unused]] QList<LC_HelpLinkReference>& outReferences) const {
        return false;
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

    virtual bool supportsCustomExport([[maybe_unused]] const QString& pageId) const {
        return false;
    }

    virtual bool exportCustomPage([[maybe_unused]] QWidget* parent,
                                  [[maybe_unused]] const QString& pageId) const {
        return false;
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
