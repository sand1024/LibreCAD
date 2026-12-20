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

#ifndef LC_HELP_HTML_RENDERER_H
#define LC_HELP_HTML_RENDERER_H

#include <QColor>
#include <QCoreApplication>
#include <QList>
#include <QSet>
#include <QMap>
#include <QPalette>
#include <QString>
#include <QStringList>
#include <QUrl>

#include "lc_msg_text.h"

/*
 * InApp -- the docked documentation browser: hierarchical hrefs
 *   (action-help:<id>, group:<id>, home).
 * Pdf -- the PDF generator: flat "#anchor" references inside one continuous
 *   document, print stylesheet.
 * HtmlExport -- a standalone .html file: flat "#anchor" references like Pdf,
 *   but rendered without any dock-only chrome.
 */
enum class LC_HelpRenderMode {
    InApp,
    Pdf,
    HtmlExport
};

enum class LC_HelpTableColumnWidthPolicy {
    ExplicitOnly,          // Only apply explicit {+compact} / {<N>%} from Markdown
    AutoCompactLeading,    // Auto-set compact width on columns 0 .. N-2 when no column specifies width
    AutoExpandLastColumn   // Auto-set width="100%" on the last column (N-1) when no column specifies width
};

struct LC_HelpHtmlOptions {
    LC_HelpRenderMode m_mode{LC_HelpRenderMode::InApp};
    bool m_compactLayout{false};
    int m_compactWidthThreshold{480};
    int m_bodyFontPt{10};
    QString m_primaryFontFamily;
    QString m_monospaceFontFamily;
    bool m_includePdfNavLinks{true};
    bool m_multiPageHtml{false};
    /*
     * Default hard cap for inline images, in CSS pixels; 0 keeps the natural size
     * of the image. Structured pages (Phase 2 on) pass this value as the
     * `maxWidthPx` argument of renderFigure()/renderMediaTextBlock(), so a wide
     * screenshot cannot push the text out of the page.
     */
    int m_maxImageWidthPx{0};
    /*
     * Policy for structured-doc tables whose columns omit explicit {+compact} / {<N>%}
     * attributes. Currently configured via LC_HelpHtmlOptions; may be exposed in
     * widget/UI options or per-table Markdown markup in the future.
     */
    LC_HelpTableColumnWidthPolicy m_tableColumnWidthPolicy{LC_HelpTableColumnWidthPolicy::AutoCompactLeading};

    bool usesHierarchicalLinks() const {
        return (m_mode == LC_HelpRenderMode::InApp) || m_multiPageHtml;
    }
};

struct LC_HelpTocEntry {
    QString m_anchor;
    QString m_label;
    /*
     * Heading level the entry mirrors: 2 for a section (h2), 3 for a subsection
     * (h3). Appended last so every {anchor, label} initializer keeps its meaning.
     */
    int m_level{2};
};

struct LC_HelpKeyValueRow {
    QString m_labelHtml;
    QString m_valueHtml;
    QString m_trailingHtml;
};

struct LC_HelpIconListItem {
    QString m_iconPath;
    int m_iconSizePx{24};
    QString m_contentHtml;
};

struct LC_HelpNavLinks {
    QString m_prevHref;
    QString m_prevTooltip;
    QString m_upHref;
    QString m_upLabel;
    QString m_upTooltip;
    QString m_nextHref;
    QString m_nextTooltip;
    bool m_hasBar{false};
};

struct LC_HelpPdfTocEntry {
    QString m_anchor;
    QString m_label;
    int m_depth{0};
    bool m_isGroup{false};
};

struct LC_HelpSidebarEntry {
    QString m_href;
    QString m_label;
    int m_depth{0};
    bool m_isGroup{false};
};

/// Severity of a standalone notice box; selects the label and the accent class.
enum class LC_HelpNoticeKind {
    Note,
    Tip,
    Important,
    Warning,
    Generic,   // body only, no label row
};

enum class LC_HelpMediaSide {
    None,      // image above the text
    ImageLeft,
    ImageRight,
};

/*
 * A figure with a side text column, as used by the structured manual pages.
 *
 * The caller pre-renders its paragraphs, lists and steps with the block helpers
 * of this renderer and passes the result as \a m_textColumnHtml, so the page keeps
 * full control over its own links, emphasis and ordering instead of leaking that
 * text through a second formatting path.
 *
 * \a m_imageMaxWidthPx is clamped to `m_containerMaxWidthPx * m_imageColumnPercent
 * / 100` when the container width is known, which is the only way to keep a wide
 * screenshot from eating the text column; 0 means "use the natural width".
 */
struct LC_HelpMediaBlock {
    LC_HelpMediaSide m_side{LC_HelpMediaSide::ImageLeft};
    QString m_imagePath;
    QString m_imageAlt;
    LC_CompoundString m_caption;
    int m_imageMaxWidthPx{0};
    int m_containerMaxWidthPx{0};
    int m_imageColumnPercent{40};
    QString m_textColumnHtml;
};

struct LC_HelpTableColumn {
    QString m_headerHtml;
    bool m_compactWidth{false};   // render as width="1%" plus the .col-compact class
    int m_widthPercent{0};        // 0: let the table distribute the width
};

/*
 * One row of a LC_DocsTableColumn table.
 *
 * `m_cellsHtml` feeds the table layout: one already-rendered entry per column.
 * The stacked fields feed the compact layout, which turns the very same rows into
 * a list -- title (with an optional trailing suffix, e.g. a state in brackets), a
 * meta line and a body block -- so both layouts stay in one place.
 */
struct LC_HelpTableRow {
    QStringList m_cellsHtml;
    QString m_stackedTitleHtml;
    QString m_stackedTitleSuffixHtml;
    QString m_stackedMetaHtml;
    QString m_stackedBodyHtml;
};

class LC_HelpHtmlRenderer {
    Q_DECLARE_TR_FUNCTIONS(LC_DocsHtmlRenderer)
public:
    static constexpr double INLINE_ICON_FONT_MULTIPLIER = 3.8;
    static constexpr int TITLE_ICON_MULTIPLIER = 2;
    static constexpr int HEADER_ICON_SPACING_PX = 16;
    static constexpr int ICON_LIST_SPACING_PX = 10;

    static int effectiveBodyFontPt(const LC_HelpHtmlOptions& options);
    static int titleFontPt(const LC_HelpHtmlOptions& options);
    static int inlineIconSizePx(int bodyFontPt);
    static int inlineIconSizePx(const LC_HelpHtmlOptions& options);
    static int titleIconSizePx(int bodyFontPt);
    static int titleIconSizePx(const LC_HelpHtmlOptions& options);
    static int subgroupIconSizePx(const LC_HelpHtmlOptions& options);
    static int headerIconSizePx(const LC_HelpHtmlOptions& options);

    static QString buildCssFontFamilyList(const QString& customFamily, const QString& defaultStack);
    static QString buildInAppStylesheet(const QPalette& palette, const LC_HelpHtmlOptions& options);
    static QString buildPdfCssRules(int bodyFontPt = 10,
                                    const QString& primaryFontFamily = QString(),
                                    const QString& monospaceFontFamily = QString());
    static QString buildPdfStylesheet(int bodyFontPt = 10,
                                      const QString& primaryFontFamily = QString(),
                                      const QString& monospaceFontFamily = QString());
    static QString formatShortcutHtml(const QString& shortcutText, const QString& emptyLabel);
    static QString buildHtmlExportStylesheet(int bodyFontPt = 10,
                                             const QString& extraCss = QString(),
                                             const QString& primaryFontFamily = QString(),
                                             const QString& monospaceFontFamily = QString());


    static QString wrapHtmlDocument(const QString& title,
                                    const QString& css,
                                    const QString& bodyClass,
                                    const QString& bodyHtml);
    static QString wrapBrowserHtmlDocument(const QString& title,
                                           const QString& css,
                                           const QString& bodyClass,
                                           const QString& bodyHtml);

    static QString wrapBrowserHtmlDocument(const QString& title,
                                           const QString& css,
                                           const QString& bodyClass,
                                           const QString& bodyHtml,
                                           const QString& sidebarHtml = QString(),
                                           const QString& scriptHtml = QString());

    static QString renderHtmlSidebarToc(const QString& title,
                                        const QList<LC_HelpSidebarEntry>& entries,
                                        const QString& activeHref);
    static QString renderHtmlSidebarScript(bool singleFileMode);

    static QString renderHeader(const QString& iconPath,
                                    int iconSizePx,
                                    const QString& title,
                                    const QString& subtitleHtml,
                                    const QString& trailingActionHtml = QString(),
                                    const QString& backlinkHtml = QString());


    static QString renderInlineIcon(const QString& iconPath, int sizePx = 16);

    static QString renderIconList(const QList<LC_HelpIconListItem>& items, bool alignIconTop = false);

    static QString renderKeyValueBox(const QString& cssClass,
                                     const QList<LC_HelpKeyValueRow>& rows,
                                     bool compactLayout);

    static QString renderToc(const QString& title, const QList<LC_HelpTocEntry>& entries);

    /*
     * \a headingLevel 2 keeps the historical "section-title" h2; 3 renders a
     * "subsection-title" h3 for nested structured pages.
     */
    static QString renderSectionStart(const QString& anchorId,
                                      const QString& title,
                                      const QString& intro,
                                      int headingLevel = 2);

    static QString renderNotice(const QString& text);
    static QString renderPlaceholderLegend();
    static QString renderBottomNav(const LC_HelpNavLinks& navLinks);
    static QString renderFooterNav(const QString& pdfBackLinksHtml,
                                   const LC_HelpHtmlOptions& htmlOptions,
                                   const LC_HelpNavLinks& navLinks);

    static QString renderPageAnchor(const QString& anchorId);
    static QString renderPdfAnchorBlock(const QString& anchorId, bool breakBefore);

    /* ---- shared documentation text (used by every provider) --------------- */
    static QString pageAnchorId(const QString& pageId);
    static QString formatRawHref(const QString& rawHref,
                                 LC_HelpRenderMode mode = LC_HelpRenderMode::InApp);
    static QString formatRichText(const LC_CompoundString& text,
                                  LC_HelpRenderMode mode = LC_HelpRenderMode::InApp);
    static QString formatLinkHref(LC_StringLinkKind kind,
                                  const QString& targetId,
                                  const QString& targetAnchor,
                                  LC_HelpRenderMode mode = LC_HelpRenderMode::InApp);
    static QString wrapPlaceholder(LC_CompoundStringPlaceholderType type, const QString& escapedText);

    static QString renderPdfGroupHeader(const QString& iconPath,
                                        int iconSizePx,
                                        const QString& title,
                                        const QString& description,
                                        bool isChapter);
    static QString renderPdfCoverHtml(const QString& title,
                                      const QStringList& metaParts,
                                      bool includePlaceholderLegend);

    static QString renderPdfMasterToc(const QList<LC_HelpPdfTocEntry>& tocEntries,
                                      const QHash<QString, int>& anchorPages,
                                      bool isMeasurePass);

    static QString renderHtmlMasterToc(const QList<LC_HelpPdfTocEntry>& tocEntries);
    static QString renderPdfBackLinksHtml(bool includePdfNavLinks,
                                          bool includeToc,
                                          const QString& parentAnchor,
                                          const QString& parentTitle);

    static QString renderPdfTreeBackLinks(const LC_HelpHtmlOptions& htmlOptions,
                                          bool includeToc,
                                          const QString& parentPageId,
                                          const QString& parentTitle,
                                          QString& outUpHref);
    
    static QString rewriteHtmlResourcesInline(const QString& html,
                                              QString& outExtraCss,
                                              const QMap<QUrl, QPixmap>& preloadedResources = {});
    static QString rewriteHtmlResourcesToAssetsDir(const QString& html,
                                                   const QString& assetsDirPath,
                                                   const QString& assetsRelPrefix,
                                                   QHash<QString, QString>& resourceToAssetRelPath,
                                                   const QMap<QUrl, QPixmap>& preloadedResources = {});
    static QString unlinkMissingAnchorsInSingleHtml(const QString& html);
    static QString rewriteLinksForMultiPageHtml(const QString& html,
                                                const QHash<QString, QString>& pageIdToFilename,
                                                const QString& currentFilename);

    /* ---- block renderers for structured pages ----------------------------- */
    static QString renderDataTable(const QString& cssClass,
                                   const QList<LC_HelpTableColumn>& columns,
                                   const QList<LC_HelpTableRow>& rows,
                                   bool compactLayout);
    static QString renderParagraphs(const QStringList& paragraphsHtml);
    static QString renderBulletList(const QStringList& itemsHtml, bool ordered = false);
    static QString renderStepList(const QStringList& stepsHtml);
    static QString renderCodeBlock(const QString& codeHtml,
                                   const QString& caption = QString());

    static QString renderFigure(const QString& imagePath,
                                const QString& altText,
                                const LC_CompoundString& caption,
                                int maxWidthPx,
                                int containerMaxWidthPx,
                                LC_HelpRenderMode mode = LC_HelpRenderMode::InApp);

    static QString renderMediaTextBlock(const LC_HelpMediaBlock& block,
                                        bool compactLayout,
                                        LC_HelpRenderMode mode = LC_HelpRenderMode::InApp);

    static QString renderNoticeBox(LC_HelpNoticeKind kind, const QString& bodyHtml);

    /// Renders the "Up to <target>" line that every page header starts with.
    static QString renderBacklinkHtml(const QString& href, const QString& targetTitle);

    /*
     * Wraps an already-rendered body into a complete document, picking the print
     * stylesheet for LC_DocsRenderMode::Pdf and the palette stylesheet otherwise.
     */
    static QString wrapStyledInAppDocument(const QString& title,
                                           const QString& bodyHtml,
                                           const QPalette& palette,
                                           const LC_HelpHtmlOptions& options);

    static QColor blendColors(const QColor& base, const QColor& overlay, qreal overlayWeight);
};

#endif
