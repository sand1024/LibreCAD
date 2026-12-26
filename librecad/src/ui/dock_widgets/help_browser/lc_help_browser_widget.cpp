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

#include "lc_help_browser_widget.h"

#include <algorithm>
#include <QAbstractItemView>
#include <QApplication>
#include <QEvent>
#include <QFontMetrics>
#include <QFrame>
#include <QHash>
#include <QSet>
#include <QHideEvent>
#include <QIcon>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListView>
#include <QMouseEvent>
#include <QMoveEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QScrollBar>
#include <QShowEvent>
#include <QSizePolicy>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QStyledItemDelegate>
#include <QTextBlock>
#include <QTextBrowser>
#include <QToolButton>
#include <QToolTip>
#include <QWheelEvent>
#include "lc_category_browser_widget.h"
#include "lc_category_filter_model.h"
#include "lc_dlg_help_browser_widget_options.h"
#include "lc_help_inspector.h"
#include "lc_help_page.h"
#include "lc_help_pages_provider.h"
#include "lc_printable_html.h"
#include "lc_search_line_edit.h"
#include "lc_setting.h"
#include "lc_structured_doc_registry_base.h"
#include "qc_applicationwindow.h"
#include "ui_lc_help_browser_widget.h"
#include "rs_debug.h"
#include "lc_help_pages_exporter.h"

namespace {
    class LC_DocsBrowserStateData {
    public:
        explicit LC_DocsBrowserStateData(const LC_SettingsGroupBase* original)
            : o_TreeVisible(original, "DocsTreeVisible", 1) {
        }

        LC_Setting<int> o_TreeVisible;
    };

    constexpr int ROLE_PAGE_ID = Qt::UserRole;
    constexpr int ROLE_BREADCRUMB = Qt::UserRole + 1;

    class LC_DocsSearchItemDelegate : public QStyledItemDelegate {
    public:
        explicit LC_DocsSearchItemDelegate(QObject* parent = nullptr)
            : QStyledItemDelegate(parent) {
        }

        void paint(QPainter* painter,
                   const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override {
            if (painter == nullptr) {
                return;
            }

            QStyleOptionViewItem opt(option);
            initStyleOption(&opt, index);

            const QStyle* style = (opt.widget != nullptr) ? opt.widget->style() : QApplication::style();
            const QString title = index.data(Qt::DisplayRole).toString();
            const QString breadcrumb = index.data(ROLE_BREADCRUMB).toString();
            const bool isEnabled = (index.flags() & Qt::ItemIsEnabled) != 0;
            const bool isSelected = (opt.state & QStyle::State_Selected) != 0;

            opt.text.clear();
            opt.icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
            style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

            QRect textRect = style->subElementRect(QStyle::SE_ItemViewItemText, &opt, opt.widget);
            textRect.adjust(4, 2, -4, -2);

            painter->save();

            const QPalette::ColorGroup group = isEnabled ? QPalette::Normal : QPalette::Disabled;
            const QColor primaryColor = isSelected
                                            ? opt.palette.color(group, QPalette::HighlightedText)
                                            : opt.palette.color(group, QPalette::Text);
            const QColor secondaryColor = isSelected
                                              ? primaryColor
                                              : opt.palette.color(QPalette::Disabled, QPalette::Text);

            QFont titleFont = opt.font;
            const QFontMetrics titleFm(titleFont);

            if (breadcrumb.isEmpty()) {
                painter->setFont(titleFont);
                painter->setPen(primaryColor);
                const QString elided = titleFm.elidedText(title, Qt::ElideRight, textRect.width());
                painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, elided);
            }
            else {
                const int titleHeight = titleFm.height();
                QRect titleRect(textRect.left(), textRect.top(), textRect.width(), titleHeight);
                painter->setFont(titleFont);
                painter->setPen(primaryColor);
                painter->drawText(titleRect,
                                  Qt::AlignLeft | Qt::AlignVCenter,
                                  titleFm.elidedText(title, Qt::ElideRight, titleRect.width()));

                QFont subFont = opt.font;
                subFont.setPointSize(qMax(7, opt.font.pointSize() - 1));
                const QFontMetrics subFm(subFont);
                QRect subRect(textRect.left(),
                              titleRect.bottom() + 1,
                              textRect.width(),
                              subFm.height());
                painter->setFont(subFont);
                painter->setPen(secondaryColor);
                painter->drawText(subRect,
                                  Qt::AlignLeft | Qt::AlignVCenter,
                                  subFm.elidedText(breadcrumb, Qt::ElideRight, subRect.width()));
            }

            painter->restore();
        }

        QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override {
            QSize base = QStyledItemDelegate::sizeHint(option, index);
            const QString breadcrumb = index.data(ROLE_BREADCRUMB).toString();
            const QFontMetrics titleFm(option.font);
            if (breadcrumb.isEmpty()) {
                base.setHeight(qMax(base.height(), titleFm.height() + 8));
            }
            else {
                QFont subFont = option.font;
                subFont.setPointSize(qMax(7, option.font.pointSize() - 1));
                const QFontMetrics subFm(subFont);
                base.setHeight(qMax(base.height(), titleFm.height() + subFm.height() + 8));
            }
            return base;
        }
    };
}

LC_HelpBrowserWidget::LC_HelpBrowserWidget(QWidget* parent, const char* name, QAction* uiInspectorAction, Qt::WindowFlags f)
    : LC_GraphicViewAwareWidget(parent, name, f)
    , ui(std::make_unique<Ui::LC_HelpBrowserWidget>()) {
    ui->setupUi(this);

    m_document = new LC_PrintableIconDocument(ui->textBrowser);
    ui->textBrowser->setDocument(m_document);
    ui->textBrowser->setOpenLinks(false);
    ui->textBrowser->setOpenExternalLinks(false);
    ui->textBrowser->installEventFilter(this);
    if (ui->textBrowser->viewport() != nullptr) {
        ui->textBrowser->viewport()->setMouseTracking(true);
        ui->textBrowser->viewport()->installEventFilter(this);
    }

    ui->mainLayout->removeWidget(ui->wTopBar);
    ui->wTopBar->setParent(ui->categoryBrowser);
    ui->wTopBar->hide();
    ui->categoryBrowser->setSharedTopBarWidget(ui->wTopBar, false);

    ui->mainLayout->removeWidget(ui->textBrowser);
    ui->textBrowser->setParent(ui->categoryBrowser);
    ui->textBrowser->hide();

    ui->categoryBrowser->setFindShortcutContext(Qt::WidgetWithChildrenShortcut);
    ui->categoryBrowser->setSearchPlaceholder(tr("Search documentation..."),
                                              tr("Search documentation... (%1)"));

    m_options.load();
    m_compactWidthThreshold = qMax(100, m_options.m_compactWidthThreshold);
    updateDocumentIconSize();

    ui->tbAutoHelp->setChecked(CFG_WidgetHelpBrowser::o_autoShowHelpForActiveTool);

    connect(ui->textBrowser, &QTextBrowser::anchorClicked,
            this, &LC_HelpBrowserWidget::onAnchorClicked);
    connect(ui->tbToggleTree, &QToolButton::toggled,
            this, &LC_HelpBrowserWidget::onToggleTreeClicked);
    connect(ui->tbHome, &QToolButton::clicked,
            this, &LC_HelpBrowserWidget::onHomeClicked);
    connect(ui->tbCurrentToolHelp, &QToolButton::clicked,
            this, &LC_HelpBrowserWidget::onShowCurrentToolHelp);
    connect(ui->tbAutoHelp, &QToolButton::toggled,
            this, &LC_HelpBrowserWidget::setShowToolHelpWhenToolInvoked);
    connect(ui->tbExportPdf, &QToolButton::clicked,
            this, &LC_HelpBrowserWidget::onExportPdfClicked);
    connect(ui->tbOptions, &QToolButton::clicked,
            this, &LC_HelpBrowserWidget::onOptionsClicked);

    initSearchResultsOverlay();

    connect(this, &LC_HelpBrowserWidget::layoutContextChanged,
            this, &LC_HelpBrowserWidget::refreshActivePagePreservingScroll);

    connect(this, &LC_HelpBrowserWidget::graphicViewAvailabilityChanged,
            this, [this](bool) {
                const LC_CategoryPageInterface* activePage =
                    (ui->categoryBrowser != nullptr) ? ui->categoryBrowser->activePage() : nullptr;
                if (hasTransientPage()
                    || (activePage != nullptr && activePage->id() != QStringLiteral("home"))) {
                    refreshActivePagePreservingScroll();
                }
            });

    if (QLineEdit* searchEdit = ui->categoryBrowser->searchLineEdit(); searchEdit != nullptr) {
        searchEdit->installEventFilter(this);
    }
    connect(ui->categoryBrowser, &LC_CategoryBrowserWidget::categoryChanged,
            this, [this](const QString&) {
                m_transientRefreshHandler = nullptr;
            });
    connect(ui->categoryBrowser, &LC_CategoryBrowserWidget::categoryClicked,
            this, [this](const QString& pageId) {
                if (m_transientRefreshHandler != nullptr && !pageId.isEmpty()) {
                    selectTopic(pageId);
                }
            });
    connect(ui->categoryBrowser, &LC_CategoryBrowserWidget::searchFilterApplied,
            this, [this](const QString& text) {
                if (!m_suppressSearchRefresh) {
                    const LC_CategoryPageInterface* activePage = ui->categoryBrowser->activePage();
                    if (hasTransientPage()
                        || (activePage != nullptr && activePage->id() != QStringLiteral("home"))) {
                        refreshActivePagePreservingScroll();
                    }
                }
                if (text.trimmed().isEmpty()) {
                    m_searchExtraSelections.clear();
                    applyExtraSelections();
                    hideSearchResultsOverlay();
                }
                else {
                    if (ui->textBrowser != nullptr) {
                        m_searchExtraSelections = ui->textBrowser->extraSelections();
                        applyExtraSelections();
                    }
                    if (!isTreeVisible()) {
                        updateSearchResultsOverlay(true);
                    }
                }
            });
    connect(ui->categoryBrowser, &LC_CategoryBrowserWidget::searchShortcutActivated,
            this, [this]() {
                if (!isTreeVisible()) {
                    updateSearchResultsOverlay(true);
                }
            });

    ui->tbUIInspector->setDefaultAction(uiInspectorAction);
}

LC_HelpBrowserWidget::~LC_HelpBrowserWidget() {
    hideSearchResultsOverlay();
}

void LC_HelpBrowserWidget::addProvider(std::unique_ptr<LC_HelpPagesProvider> provider) {
    if (provider == nullptr || m_finalized) {
        return;
    }
    m_providers.push_back(std::move(provider));
}

void LC_HelpBrowserWidget::setStructuredDocRegistry(std::unique_ptr<LC_StructuredDocRegistryBase> registry) {
    if (m_finalized) {
        /*
         * The pages have been built already: a registry arriving now would be read by nobody,
         * and replacing the one they were built from would leave them holding dead pointers.
         */
        return;
    }
    m_structuredDocRegistry = std::move(registry);
}

void LC_HelpBrowserWidget::registerPage(std::unique_ptr<LC_HelpPage> page) {
    if (page == nullptr || ui->categoryBrowser == nullptr) {
        return;
    }
    ui->categoryBrowser->registerPage(std::move(page));
}

void LC_HelpBrowserWidget::finalizePages() {
    if (ui->categoryBrowser == nullptr || m_finalized) {
        return;
    }
    m_finalized = true;

    ui->categoryBrowser->forEachPage([this](LC_CategoryPageInterface* page) {
        if (page == nullptr) {
            return;
        }

        LC_ERR << "LC_DocsBrowserWidget::finalizePages(): Page [" << page->id() << "]";

        const QString parentId = page->parentId();
        if (!parentId.isEmpty() && ui->categoryBrowser->pageById(parentId) == nullptr) {
            LC_ERR << "LC_DocsBrowserWidget::finalizePages(): Missing parentId ["
                   << parentId << "] for page [" << page->id() << "]. Resetting to root.";
            page->setParentId(QString());
        }
    });

    if (ui->categoryBrowser->pageById(QStringLiteral("home")) == nullptr) {
        registerUnifiedHomePage();
    }

    updateCompactLayoutState(false);
    ui->categoryBrowser->finalizeInitialization();
    /*
     * After the tree is built, not before: a provider may describe a page in terms of its
     * neighbours in the tree (the guide group that lists its adopted child pages does), and
     * those lists are only complete once the tree exists.
     */
    validatePageLinks();
    if (m_exportPdfHandler == nullptr) {
        setExportPdfEnabled(!m_providers.empty());
    }
    showHome();
}

void LC_HelpBrowserWidget::validatePageLinks() const {
    if (ui->categoryBrowser == nullptr) {
        return;
    }

    /*
     * Report-only: every link whose target page or anchor does not exist is logged, and nothing
     * is rewritten, dropped or fixed up. Both halves of the check come from the providers rather
     * than from the rendered pages, because a page is rendered only once it is activated while a
     * link has to be judged before anything is clicked. A provider that cannot answer leaves the
     * link alone: this reports what it can prove, never a link it merely fails to resolve.
     */
    QHash<QString, QSet<QString>> anchorCache;
    QSet<QString> pagesWithUnknownAnchors;

    const auto lookupAnchorIds = [this, &anchorCache, &pagesWithUnknownAnchors](const QString& pageId,
                                                                              QSet<QString>& outAnchorIds) -> bool {
        if (const auto it = anchorCache.constFind(pageId); it != anchorCache.constEnd()) {
            outAnchorIds = it.value();
            return true;
        }
        if (pagesWithUnknownAnchors.contains(pageId)) {
            return false;
        }

        QSet<QString> anchorIds;
        bool known = false;
        if (pageId == QStringLiteral("home")) {
            /*
             * The home page is assembled by this widget, not by a provider, so its anchors are the
             * ones buildHomeBodyFragment() names after the sections it is handed. Asking here, and
             * only when a link actually points into the home page, keeps the check off the common
             * path where nothing does.
             */
            for (const LC_HelpHomePageSection& section : collectUniqueHomeSections()) {
                anchorIds.insert(QStringLiteral("home-sec-%1").arg(section.m_sectionId));
            }
            known = true;
        }
        else {
            for (const auto& provider : m_providers) {
                if (provider != nullptr && provider->collectPageAnchorIds(pageId, anchorIds)) {
                    known = true;
                    break;
                }
            }
        }

        if (!known) {
            pagesWithUnknownAnchors.insert(pageId);
            return false;
        }
        anchorCache.insert(pageId, anchorIds);
        outAnchorIds = anchorIds;
        return true;
    };

    /*
     * Keyed by (source page, target page, anchor): the same broken link repeated inside one page
     * is one line, while the same target linked from a second page is reported again - the two
     * need different fixes and the source page is what tells them apart.
     */
    QSet<QString> reported;
    ui->categoryBrowser->forEachPage([this, &lookupAnchorIds, &reported](LC_CategoryPageInterface* page) {
        if (page == nullptr) {
            return;
        }
        const QString sourcePageId = page->id();

        QList<LC_HelpLinkReference> references;
        for (const auto& provider : m_providers) {
            if (provider != nullptr && provider->collectPageLinkReferences(sourcePageId, references)) {
                break;
            }
        }

        for (const LC_HelpLinkReference& reference : references) {
            if (reference.m_kind == LC_StringLinkKind::None) {
                continue;
            }

            /*
             * The href is spelled the way the renderer spells it, because that is what the reader
             * sees on the page and what makes the log line greppable back to the source markdown.
             * The target page id is the id the tree holds, so pageById() answers for it directly.
             */
            QString targetPageId;
            QString href;
            switch (reference.m_kind) {
                case LC_StringLinkKind::Action:
                    targetPageId = QStringLiteral("action:") + reference.m_targetId;
                    href = QStringLiteral("action-help:") + reference.m_targetId;
                    break;
                case LC_StringLinkKind::Group:
                    targetPageId = QStringLiteral("group:") + reference.m_targetId;
                    href = QStringLiteral("group:") + reference.m_targetId;
                    break;
                case LC_StringLinkKind::Page:
                    targetPageId = reference.m_targetId;
                    href = QStringLiteral("page:") + reference.m_targetId;
                    break;
                case LC_StringLinkKind::Anchor:
                    // A bare #anchor stays in the page that carries it.
                    targetPageId = sourcePageId;
                    href = QStringLiteral("#") + reference.m_targetAnchor;
                    break;
                case LC_StringLinkKind::None:
                    continue;
            }

            const QString anchorToCheck = reference.m_targetAnchor;
            if (!anchorToCheck.isEmpty() && reference.m_kind != LC_StringLinkKind::Anchor) {
                href += QLatin1Char('#') + anchorToCheck;
            }

            const QString reportKey = sourcePageId + QLatin1Char('\n') + targetPageId
                                      + QLatin1Char('\n') + anchorToCheck;
            if (reported.contains(reportKey)) {
                continue;
            }

            const QString source = reference.m_context.isEmpty()
                                       ? sourcePageId
                                       : sourcePageId + QStringLiteral(" - ") + reference.m_context;

            if (ui->categoryBrowser->pageById(targetPageId) == nullptr) {
                reported.insert(reportKey);
                LC_ERR << "LC_HelpBrowserWidget::finalizePages(): MISSING_PAGE. Source page [" << source
                       << "] Target [" << targetPageId << "] link [" << href << "]";
                continue;
            }

            if (anchorToCheck.isEmpty()) {
                continue;
            }

            /*
             * A page whose anchors no provider knows is left alone rather than reported: a
             * provider answers for the pages it builds, and for the rest there is nothing to
             * compare the anchor against.
             */
            QSet<QString> targetAnchorIds;
            if (!lookupAnchorIds(targetPageId, targetAnchorIds)) {
                continue;
            }
            if (!targetAnchorIds.contains(anchorToCheck)) {
                reported.insert(reportKey);
                LC_ERR << "LC_HelpBrowserWidget::finalizePages(): MISSING ANCHOR. Source Page [" << source
                       << "] Anchor [" << anchorToCheck << "] Target [" << targetPageId << "] For link [" << href << "]";
            }
        }
    });
}

bool LC_HelpBrowserWidget::selectTopic(const QString& pageId, const QString& anchor) {
    ensureInitialized();
    if (ui->categoryBrowser == nullptr) {
        return false;
    }

    LC_CategoryPageInterface* activePage = ui->categoryBrowser->activePage();
    if (activePage != nullptr && activePage->id() == pageId) {
        if (m_transientRefreshHandler != nullptr) {
            m_transientRefreshHandler = nullptr;
            m_pendingAnchor = anchor;
            activePage->onAboutToShow();
            m_pendingAnchor.clear();
        }
        else if (!anchor.isEmpty() && ui->textBrowser != nullptr) {
            ui->textBrowser->scrollToAnchor(anchor);
        }
        return true;
    }

    m_pendingAnchor = anchor;
    const bool ok = ui->categoryBrowser->selectPage(pageId);
    m_pendingAnchor.clear();
    return ok;
}

void LC_HelpBrowserWidget::setHtmlContent(const QString& html, const QString& anchor) {
    if (ui->textBrowser == nullptr) {
        return;
    }

    if (m_preserveScrollOnNextHtml) {
        m_preserveScrollOnNextHtml = false;
        m_pendingAnchor.clear();
        setHtmlContentPreservingScroll(html);
        return;
    }

    QString effectiveAnchor = anchor;
    if (effectiveAnchor.isEmpty() && !m_pendingAnchor.isEmpty()) {
        effectiveAnchor = m_pendingAnchor;
    }
    m_pendingAnchor.clear();

    m_hoveredAnchor.clear();
    m_hoveredRangeStart = -1;
    m_hoveredRangeEnd = -1;
    m_hoverExtraSelections.clear();
    m_searchExtraSelections.clear();

    ui->textBrowser->setHtml(html);
    reapplySearchHighlights();
    m_searchExtraSelections = ui->textBrowser->extraSelections();

    if (!effectiveAnchor.isEmpty()) {
        ui->textBrowser->scrollToAnchor(effectiveAnchor);
    }
    else if (ui->textBrowser->verticalScrollBar() != nullptr) {
        ui->textBrowser->verticalScrollBar()->setValue(0);
    }
}

void LC_HelpBrowserWidget::setTransientPageRefresh(TransientRefreshHandler handler) {
    m_transientRefreshHandler = std::move(handler);
}

bool LC_HelpBrowserWidget::hasTransientPage() const {
    return m_transientRefreshHandler != nullptr;
}

void LC_HelpBrowserWidget::refreshActivePagePreservingScroll() {
    if (ui->categoryBrowser == nullptr) {
        return;
    }

    m_preserveScrollOnNextHtml = true;
    if (m_transientRefreshHandler != nullptr) {
        m_transientRefreshHandler();
    }
    else if (LC_CategoryPageInterface* activePage = ui->categoryBrowser->activePage(); activePage != nullptr) {
        activePage->onAboutToShow();
    }
    m_preserveScrollOnNextHtml = false;
}

LC_HelpNavLinks LC_HelpBrowserWidget::navLinksForPage(const QString& pageId,
                                                       const QString& upHref,
                                                       const QString& upTargetTitle,
                                                       bool ignoreSearchFilter) const {
    LC_HelpNavLinks nav;
    nav.m_hasBar = true;

    const LC_CategoryPageInterface* page = (!pageId.isEmpty() && ui->categoryBrowser != nullptr)
                                               ? ui->categoryBrowser->pageById(pageId)
                                               : nullptr;

    if (!upHref.isEmpty()) {
        nav.m_upHref = upHref;
        const QString resolvedTitle = upTargetTitle.isEmpty() ? tr("Home") : upTargetTitle;
        nav.m_upLabel = tr("Up to %1").arg(resolvedTitle);
        nav.m_upTooltip = tr("Go to %1").arg(resolvedTitle);
    }
    else if (page != nullptr && !page->parentId().isEmpty() && ui->categoryBrowser != nullptr) {
        const QString parentId = page->parentId();
        if (const LC_CategoryPageInterface* parentPage = ui->categoryBrowser->pageById(parentId);
            parentPage != nullptr) {
            nav.m_upHref = QStringLiteral("page:") + parentId;
            nav.m_upLabel = tr("Up to %1").arg(parentPage->displayName());
            nav.m_upTooltip = tr("Go to %1").arg(parentPage->displayName());
        }
    }

    if (nav.m_upHref.isEmpty()) {
        nav.m_upHref = QStringLiteral("home");
        nav.m_upLabel = tr("Up to %1").arg(tr("Home"));
        nav.m_upTooltip = tr("Go to %1").arg(tr("Home"));
    }

    if (pageId.isEmpty() || ui->categoryBrowser == nullptr) {
        return nav;
    }

    QStringList sequence;
    if (!ignoreSearchFilter) {
        const QString searchFilter = activeSearchFilter();
        if (!searchFilter.isEmpty()) {
            sequence = searchResultPageIds(searchFilter);
        }
    }
    int idx = sequence.indexOf(pageId);
    if (idx < 0) {
        const QString parentId = (page != nullptr) ? page->parentId() : QString();
        sequence = ui->categoryBrowser->childPageIds(parentId);
        idx = sequence.indexOf(pageId);
    }

    if (idx >= 0) {
        if (idx > 0) {
            const QString prevId = sequence.at(idx - 1);
            const LC_CategoryPageInterface* prevPage = ui->categoryBrowser->pageById(prevId);
            const QString prevTitle = (prevPage != nullptr) ? prevPage->displayName() : prevId;
            nav.m_prevHref = QStringLiteral("page:") + prevId;
            nav.m_prevTooltip = tr("Previous: %1").arg(prevTitle);
        }
        if (idx + 1 < static_cast<int>(sequence.size())) {
            const QString nextId = sequence.at(idx + 1);
            const LC_CategoryPageInterface* nextPage = ui->categoryBrowser->pageById(nextId);
            const QString nextTitle = (nextPage != nullptr) ? nextPage->displayName() : nextId;
            nav.m_nextHref = QStringLiteral("page:") + nextId;
            nav.m_nextTooltip = tr("Next: %1").arg(nextTitle);
        }
    }

    return nav;
}

LC_HelpHtmlOptions LC_HelpBrowserWidget::htmlOptions() const {
    LC_HelpHtmlOptions opts;
    opts.m_mode = LC_HelpRenderMode::InApp;
    opts.m_compactLayout = m_isCompactLayout;
    opts.m_compactWidthThreshold = m_options.m_compactWidthThreshold;
    opts.m_bodyFontPt = m_options.m_bodyFontPt;
    opts.m_primaryFontFamily = m_options.m_primaryFontFamily;
    opts.m_monospaceFontFamily = m_options.m_monospaceFontFamily;
    opts.m_maxImageWidthPx = m_maxImageWidthPx;
    return opts;
}

int LC_HelpBrowserWidget::maxImageWidthPx() const {
    return m_maxImageWidthPx;
}

bool LC_HelpBrowserWidget::showAction(const QString& actionId) {
    if (actionId.isEmpty()) {
        return false;
    }
    return selectTopic(QStringLiteral("action:") + actionId);
}

bool LC_HelpBrowserWidget::showAction(RS2::ActionType actionType) {
    if (actionType == RS2::ActionNone) {
        return false;
    }
    ensureInitialized();
    if (m_actionTypeHandler != nullptr) {
        return m_actionTypeHandler(actionType);
    }
    return false;
}

bool LC_HelpBrowserWidget::showGroup(const QString& groupId) {
    if (groupId.isEmpty()) {
        return false;
    }
    return selectTopic(QStringLiteral("group:") + groupId);
}

void LC_HelpBrowserWidget::showHome() {
    ensureInitialized();
    if (ui->categoryBrowser == nullptr) {
        return;
    }
    if (!ui->categoryBrowser->selectPage(QStringLiteral("home"))) {
        ui->categoryBrowser->selectPage(QString());
    }
}

QLayout* LC_HelpBrowserWidget::getTopLevelLayout() const {
    return ui->mainLayout;
}

void LC_HelpBrowserWidget::setHtmlContentPreservingScroll(const QString& html) {
    if (ui->textBrowser == nullptr) {
        return;
    }

    QScrollBar* vBar = ui->textBrowser->verticalScrollBar();
    const int savedScroll = (vBar != nullptr) ? vBar->value() : 0;

    m_hoveredAnchor.clear();
    m_hoveredRangeStart = -1;
    m_hoveredRangeEnd = -1;
    m_hoverExtraSelections.clear();
    m_searchExtraSelections.clear();

    ui->textBrowser->setHtml(html);
    reapplySearchHighlights();
    m_searchExtraSelections = ui->textBrowser->extraSelections();

    if (vBar != nullptr) {
        vBar->setValue(savedScroll);
    }
}

bool LC_HelpBrowserWidget::isCompactLayout() const {
    return m_isCompactLayout;
}

void LC_HelpBrowserWidget::setCompactWidthThreshold(int widthPx) {
    m_compactWidthThreshold = qMax(200, widthPx);
    updateCompactLayoutState(true);
}

int LC_HelpBrowserWidget::compactWidthThreshold() const {
    return m_compactWidthThreshold;
}

void LC_HelpBrowserWidget::reapplySearchHighlights() {
    if (ui->categoryBrowser == nullptr) {
        return;
    }
    const QLineEdit* searchEdit = ui->categoryBrowser->searchLineEdit();
    LC_CategoryPageInterface* activePage = ui->categoryBrowser->activePage();
    if (searchEdit != nullptr && activePage != nullptr) {
        const QString pattern = searchEdit->text().trimmed();
        if (!pattern.isEmpty()) {
            activePage->highlightSearchPattern(pattern);
        }
    }
}

void LC_HelpBrowserWidget::updateCompactLayoutState(bool emitSignal) {
    if (ui->textBrowser == nullptr) {
        return;
    }

    int viewWidth = (ui->textBrowser->viewport() != nullptr) ? ui->textBrowser->viewport()->width() : 0;
    if (viewWidth <= 0) {
        viewWidth = ui->textBrowser->width();
    }
    if (viewWidth <= 0) {
        return;
    }

    const bool compact = (viewWidth < m_compactWidthThreshold);
    const int rawMaxImageWidth = qMax(120, viewWidth - 48);
    const int widthBucket = (rawMaxImageWidth / 40) * 40;
    const bool compactChanged = (compact != m_isCompactLayout);
    const bool bucketChanged = (widthBucket != m_lastImageWidthBucket);

    if (compactChanged) {
        m_isCompactLayout = compact;
        updateDocumentIconSize();
    }
    if (bucketChanged) {
        m_lastImageWidthBucket = widthBucket;
        m_maxImageWidthPx = rawMaxImageWidth;
    }

    if (emitSignal && (compactChanged || bucketChanged)) {
        emit layoutContextChanged();
    }
}

void LC_HelpBrowserWidget::setTreeVisible(bool visible) {
    if (ui->categoryBrowser != nullptr) {
        ui->categoryBrowser->setTreeVisible(visible);
    }
    if (ui->tbToggleTree != nullptr && ui->tbToggleTree->isChecked() != visible) {
        ui->tbToggleTree->blockSignals(true);
        ui->tbToggleTree->setChecked(visible);
        ui->tbToggleTree->blockSignals(false);
    }
    updateToolbarForTreeVisibility(visible);

    if (visible) {
        hideSearchResultsOverlay();
    }
}

bool LC_HelpBrowserWidget::isTreeVisible() const {
    if (ui->categoryBrowser != nullptr) {
        return ui->categoryBrowser->isTreeVisible();
    }
    return true;
}

void LC_HelpBrowserWidget::setExportPdfEnabled(bool enabled) {
    if (ui->tbExportPdf != nullptr) {
        ui->tbExportPdf->setEnabled(enabled);
    }
}

void LC_HelpBrowserWidget::setExportPdfHandler(ExportPdfHandler handler) {
    m_exportPdfHandler = std::move(handler);
}

void LC_HelpBrowserWidget::setAnchorHandler(AnchorHandler handler) {
    m_anchorHandler = std::move(handler);
}

void LC_HelpBrowserWidget::setActionTypeHandler(ActionTypeHandler handler) {
    m_actionTypeHandler = std::move(handler);
}

QLineEdit* LC_HelpBrowserWidget::getSearchEditor() const {
    if (ui->categoryBrowser != nullptr) {
        return ui->categoryBrowser->searchLineEdit();
    }
    return nullptr;
}

QTextBrowser* LC_HelpBrowserWidget::textBrowser() const {
    return ui->textBrowser;
}

LC_PrintableIconDocument* LC_HelpBrowserWidget::document() const {
    return m_document;
}

LC_CategoryBrowserWidget* LC_HelpBrowserWidget::categoryBrowser() const {
    return ui->categoryBrowser;
}

void LC_HelpBrowserWidget::saveState(LC_SettingsGroupBase& group, bool savePositions) const {
    LC_DocsBrowserStateData stateData(&group);
    stateData.o_TreeVisible = isTreeVisible() ? 1 : 0;

    if (ui->categoryBrowser != nullptr) {
        ui->categoryBrowser->saveState(group, savePositions);
    }
}

void LC_HelpBrowserWidget::loadState(LC_SettingsGroupBase& group, bool loadPosition) {
    ensureInitialized();

    const LC_DocsBrowserStateData stateData(&group);
    const int treeVisibleValue = stateData.o_TreeVisible;
    setTreeVisible(treeVisibleValue != 0);

    if (ui->categoryBrowser != nullptr) {
        ui->categoryBrowser->loadState(group, loadPosition);
    }
}

void LC_HelpBrowserWidget::keyPressEvent(QKeyEvent* event) {
    if (event != nullptr && event->key() == Qt::Key_Escape) {
        emit escape();
        event->accept();
        return;
    }
    LC_GraphicViewAwareWidget::keyPressEvent(event);
}

void LC_HelpBrowserWidget::showEvent(QShowEvent* event) {
    ensureInitialized();
    updateCompactLayoutState();
    LC_GraphicViewAwareWidget::showEvent(event);
}

void LC_HelpBrowserWidget::resizeEvent(QResizeEvent* event) {
    LC_GraphicViewAwareWidget::resizeEvent(event);
    updateCompactLayoutState();
    repositionSearchResultsOverlay();
}

void LC_HelpBrowserWidget::moveEvent(QMoveEvent* event) {
    LC_GraphicViewAwareWidget::moveEvent(event);
    repositionSearchResultsOverlay();
}

void LC_HelpBrowserWidget::hideEvent(QHideEvent* event) {
    hideSearchResultsOverlay();
    LC_GraphicViewAwareWidget::hideEvent(event);
}

void LC_HelpBrowserWidget::changeEvent(QEvent* event) {
    LC_GraphicViewAwareWidget::changeEvent(event);
    if (event != nullptr) {
        const QEvent::Type type = event->type();
        if (type == QEvent::PaletteChange
            || type == QEvent::ApplicationPaletteChange
            || type == QEvent::StyleChange) {
            emit layoutContextChanged();
            }
    }
}

void LC_HelpBrowserWidget::onToggleTreeClicked(bool checked) {
    setTreeVisible(checked);
}

void LC_HelpBrowserWidget::onHomeClicked() {
    showHome();
}

void LC_HelpBrowserWidget::onExportPdfClicked() {
    if (m_exportPdfHandler != nullptr) {
        m_exportPdfHandler();
        return;
    }
    exportManualToPdf();
}

void LC_HelpBrowserWidget::registerDefaultPlaceholderHome() {
    auto homePage = std::make_unique<LC_HelpPage>(
        QStringLiteral("home"),
        QString(),
        tr("Documentation"),
        ui->textBrowser);
    homePage->setToolTip(tr("Documentation home"));
    homePage->setActivationCallback([this](LC_HelpPage*) {
        setHtmlContent(QStringLiteral("<h1>%1</h1><p>%2</p>")
                           .arg(tr("LibreCAD Documentation").toHtmlEscaped(),
                                tr("Documentation content is not populated yet.").toHtmlEscaped()));
    });

    registerPage(std::move(homePage));
}

void LC_HelpBrowserWidget::handleDefaultAnchor(const QUrl& url) {
    const QString raw = url.toString();
    if (raw.startsWith(QLatin1Char('#'))) {
        if (ui->textBrowser != nullptr) {
            ui->textBrowser->scrollToAnchor(raw.mid(1));
        }
        return;
    }
    if (raw == QStringLiteral("home:") || raw == QStringLiteral("home")) {
        showHome();
        return;
    }
    if (raw.startsWith(QStringLiteral("group:"))) {
        selectTopic(raw);
        return;
    }
    if (raw.startsWith(QStringLiteral("action-help:"))) {
        showAction(raw.mid(QStringLiteral("action-help:").size()));
    }
}

bool LC_HelpBrowserWidget::eventFilter(QObject* watched, QEvent* event) {
    if (event == nullptr) {
        return LC_GraphicViewAwareWidget::eventFilter(watched, event);
    }

    if (ui->textBrowser != nullptr && watched == ui->textBrowser->viewport()) {
        switch (event->type()) {
            case QEvent::Wheel: {
                auto* wheelEvent = static_cast<QWheelEvent*>(event);
                if ((wheelEvent->modifiers() & Qt::ControlModifier) != 0) {
                    wheelEvent->accept();
                    return true;
                }
                break;
            }
            case QEvent::MouseMove: {
                const auto* mouseEvent = static_cast<QMouseEvent*>(event);
                updateHoverState(mouseEvent->pos());
                break;
            }
            case QEvent::Leave: {
                clearHoverState();
                break;
            }
            case QEvent::ToolTip: {
                auto* helpEvent = static_cast<QHelpEvent*>(event);
                if (handleViewportToolTip(helpEvent)) {
                    return true;
                }
                break;
            }
            default: {
                break;
            }
        }
    }
    else if (ui->textBrowser != nullptr && watched == ui->textBrowser && event->type() == QEvent::Wheel) {
        auto* wheelEvent = static_cast<QWheelEvent*>(event);
        if ((wheelEvent->modifiers() & Qt::ControlModifier) != 0) {
            wheelEvent->accept();
            return true;
        }
    }

    QLineEdit* searchEdit = (ui->categoryBrowser != nullptr) ? ui->categoryBrowser->searchLineEdit() : nullptr;

    if (event->type() == QEvent::ShortcutOverride) {
        auto* keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->matches(QKeySequence::Find)) {
            // Claim the shortcut so QMainWindow's QAction does not trigger
            if (searchEdit != nullptr) {
                event->accept();
                searchEdit->setFocus(Qt::ShortcutFocusReason);
                searchEdit->selectAll();
                // emit searchShortcutActivated();}
                return true;
            }
        }
    }

    if (watched == searchEdit && searchEdit != nullptr && !isTreeVisible()) {
        switch (event->type()) {
            case QEvent::FocusIn:
            case QEvent::MouseButtonPress: {
                if (!searchEdit->text().trimmed().isEmpty()
                    && (m_searchOverlay == nullptr || !m_searchOverlay->isVisible())) {
                    updateSearchResultsOverlay(true);
                }
                break;
            }
            case QEvent::FocusOut: {
                hideSearchResultsOverlay();
                break;
            }
            case QEvent::KeyPress: {
                auto* keyEvent = static_cast<QKeyEvent*>(event);
                const bool overlayVisible = (m_searchOverlay != nullptr && m_searchOverlay->isVisible());
                switch (keyEvent->key()) {
                    case Qt::Key_Escape: {
                        if (overlayVisible) {
                            hideSearchResultsOverlay();
                            keyEvent->accept();
                            return true;
                        }
                        break;
                    }
                    case Qt::Key_Down: {
                        if ((keyEvent->modifiers() & Qt::AltModifier) == 0) {
                            if (!overlayVisible && !searchEdit->text().trimmed().isEmpty()) {
                                updateSearchResultsOverlay(true);
                                keyEvent->accept();
                                return true;
                            }
                            if (overlayVisible) {
                                moveSearchSelection(1);
                                keyEvent->accept();
                                return true;
                            }
                        }
                        break;
                    }
                    case Qt::Key_Up: {
                        if (overlayVisible && (keyEvent->modifiers() & Qt::AltModifier) == 0) {
                            moveSearchSelection(-1);
                            keyEvent->accept();
                            return true;
                        }
                        break;
                    }
                    case Qt::Key_PageDown: {
                        if (overlayVisible) {
                            moveSearchSelection(5);
                            keyEvent->accept();
                            return true;
                        }
                        break;
                    }
                    case Qt::Key_PageUp: {
                        if (overlayVisible) {
                            moveSearchSelection(-5);
                            keyEvent->accept();
                            return true;
                        }
                        break;
                    }
                    case Qt::Key_Return:
                    case Qt::Key_Enter: {
                        if (overlayVisible) {
                            const QModelIndex current = m_searchResultsView->currentIndex();
                            activateSearchResultIndex(current);
                            keyEvent->accept();
                            return true;
                        }
                        break;
                    }
                    default: {
                        break;
                    }
                }
                break;
            }
            default: {
                break;
            }
        }
    }
    else if (watched == QCoreApplication::instance()
             && m_searchOverlay != nullptr
             && m_searchOverlay->isVisible()) {
        if (event->type() == QEvent::MouseButtonPress) {
            const auto* mouseEvent = static_cast<QMouseEvent*>(event);
            if (!isPointInsideSearchWidgets(mouseEvent->globalPosition().toPoint())) {
                hideSearchResultsOverlay();
            }
        }
        else if (event->type() == QEvent::ApplicationDeactivate
                 || event->type() == QEvent::WindowDeactivate) {
            hideSearchResultsOverlay();
        }
    }

    return LC_GraphicViewAwareWidget::eventFilter(watched, event);
}

void LC_HelpBrowserWidget::initSearchResultsOverlay() {
    m_searchOverlay = new QFrame(this);
    m_searchOverlay->setFrameShape(QFrame::StyledPanel);
    m_searchOverlay->setFrameShadow(QFrame::Raised);
    m_searchOverlay->setAutoFillBackground(true);
    m_searchOverlay->setFocusPolicy(Qt::NoFocus);
    m_searchOverlay->hide();

    auto* overlayLayout = new QVBoxLayout(m_searchOverlay);
    overlayLayout->setContentsMargins(1, 1, 1, 1);
    overlayLayout->setSpacing(0);

    m_searchResultsModel = new QStandardItemModel(m_searchOverlay);

    m_searchResultsView = new QListView(m_searchOverlay);
    m_searchResultsView->setModel(m_searchResultsModel);
    m_searchResultsView->setItemDelegate(new LC_DocsSearchItemDelegate(m_searchResultsView));
    m_searchResultsView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_searchResultsView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_searchResultsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_searchResultsView->setUniformItemSizes(false);
    m_searchResultsView->setFocusPolicy(Qt::NoFocus);
    if (m_searchResultsView->verticalScrollBar() != nullptr) {
        m_searchResultsView->verticalScrollBar()->setFocusPolicy(Qt::NoFocus);
    }
    if (m_searchResultsView->horizontalScrollBar() != nullptr) {
        m_searchResultsView->horizontalScrollBar()->setFocusPolicy(Qt::NoFocus);
    }
    m_searchResultsView->setToolTip(tr("Matching documentation topics"));
    overlayLayout->addWidget(m_searchResultsView);

    connect(m_searchResultsView, &QListView::clicked,
            this, &LC_HelpBrowserWidget::activateSearchResultIndex);
}

void LC_HelpBrowserWidget::updateToolbarForTreeVisibility(bool visible) {
    if (ui->tbToggleTree != nullptr) {
        const QString iconPath = visible
                                     ? QStringLiteral(":/icons/collapse_hor.lci")
                                     : QStringLiteral(":/icons/expand_all_hor.lci");
        ui->tbToggleTree->setIcon(QIcon(iconPath));
    }

    const Qt::ToolButtonStyle buttonStyle = visible
                                                ? Qt::ToolButtonTextBesideIcon
                                                : Qt::ToolButtonIconOnly;
    if (ui->tbToggleTree != nullptr) {
        ui->tbToggleTree->setToolButtonStyle(buttonStyle);
    }
    if (ui->tbHome != nullptr) {
        ui->tbHome->setToolButtonStyle(buttonStyle);
    }
    if (ui->tbExportPdf != nullptr) {
        ui->tbExportPdf->setToolButtonStyle(buttonStyle);
    }

    if (ui->categoryBrowser != nullptr && ui->topBarLayout != nullptr) {
        if (visible) {
            ui->categoryBrowser->restoreSearchLineEditLayout();
            if (ui->topBarSpacer != nullptr) {
                ui->topBarSpacer->changeSize(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);
            }
        }
        else {
            if (ui->topBarSpacer != nullptr) {
                ui->topBarSpacer->changeSize(0, 0, QSizePolicy::Fixed, QSizePolicy::Minimum);
            }
            const int pdfIdx = (ui->tbExportPdf != nullptr) ? ui->topBarLayout->indexOf(ui->tbExportPdf) : -1;
            const int insertIdx = (pdfIdx >= 0) ? pdfIdx : ui->topBarLayout->count();
            ui->categoryBrowser->attachSearchLineEditToLayout(ui->topBarLayout, insertIdx, 1);
            if (QLineEdit* searchEdit = ui->categoryBrowser->searchLineEdit(); searchEdit != nullptr) {
                searchEdit->setMinimumWidth(80);
            }
        }
        ui->topBarLayout->invalidate();
    }
}

void LC_HelpBrowserWidget::updateSearchResultsOverlay(bool showIfNonEmpty) {
    if (ui->categoryBrowser == nullptr || m_searchOverlay == nullptr) {
        return;
    }

    const QLineEdit* searchEdit = ui->categoryBrowser->searchLineEdit();
    if (searchEdit == nullptr) {
        return;
    }

    const QString filterText = searchEdit->text().trimmed();
    if (filterText.isEmpty() || isTreeVisible()) {
        hideSearchResultsOverlay();
        return;
    }

    populateSearchResultsModel(filterText);

    if (showIfNonEmpty) {
        showSearchResultsOverlay();
    }
}

void LC_HelpBrowserWidget::populateSearchResultsModel(const QString& filterText) {
    m_searchResultsModel->clear();
    const QList<SearchMatchEntry> entries = collectSearchMatches(filterText, true);

    for (const SearchMatchEntry& entry : entries) {
        auto* item = new QStandardItem(entry.m_displayName);
        item->setData(entry.m_pageId, ROLE_PAGE_ID);
        item->setData(entry.m_breadcrumb, ROLE_BREADCRUMB);
        item->setIcon(entry.m_icon);
        item->setToolTip(entry.m_toolTip);
        m_searchResultsModel->appendRow(item);
    }

    if (m_searchResultsModel->rowCount() == 0) {
        auto* emptyItem = new QStandardItem(tr("No matching topics"));
        emptyItem->setFlags(Qt::NoItemFlags);
        m_searchResultsModel->appendRow(emptyItem);
    }
}

void LC_HelpBrowserWidget::collectMatchingSearchItems(const QModelIndex& parentProxyIndex,
                                                      const QString& filterText,
                                                      QList<SearchMatchEntry>& entries) const {
    if (!parentProxyIndex.isValid() || ui->categoryBrowser == nullptr) {
        return;
    }

    const LC_CategoryFilterModel* filterModel = ui->categoryBrowser->filterModel();
    if (filterModel == nullptr) {
        return;
    }

    const QString pageId = parentProxyIndex.data(Qt::UserRole).toString();
    const QString displayName = parentProxyIndex.data(Qt::DisplayRole).toString();
    const int childCount = filterModel->rowCount(parentProxyIndex);

    if (ui->categoryBrowser->matchesSearchIndex(pageId, filterText) || childCount == 0) {
        const LC_CategoryPageInterface* page = ui->categoryBrowser->pageById(pageId);
        SearchMatchEntry entry;
        entry.m_pageId = pageId;
        entry.m_displayName = displayName;
        entry.m_breadcrumb = ui->categoryBrowser->breadcrumbPath(pageId, false);
        entry.m_icon = qvariant_cast<QIcon>(parentProxyIndex.data(Qt::DecorationRole));
        entry.m_toolTip = parentProxyIndex.data(Qt::ToolTipRole).toString();
        entry.m_score = (page != nullptr) ? page->searchScore(filterText) : 0;
        entries.append(std::move(entry));
    }

    for (int r = 0; r < childCount; ++r) {
        collectMatchingSearchItems(filterModel->index(r, 0, parentProxyIndex), filterText, entries);
    }
}



void LC_HelpBrowserWidget::showSearchResultsOverlay() {
    if (m_searchOverlay == nullptr || m_searchResultsView == nullptr || m_searchResultsModel == nullptr) {
        return;
    }

    repositionSearchResultsOverlay();
    m_searchOverlay->show();
    m_searchOverlay->raise();

    if (m_searchResultsModel->rowCount() > 0) {
        const QModelIndex firstIdx = m_searchResultsModel->index(0, 0);
        if ((firstIdx.flags() & Qt::ItemIsEnabled) != 0) {
            m_searchResultsView->setCurrentIndex(firstIdx);
        }
        else {
            m_searchResultsView->clearSelection();
        }
    }

    if (!m_appFilterInstalled && QCoreApplication::instance() != nullptr) {
        QCoreApplication::instance()->installEventFilter(this);
        m_appFilterInstalled = true;
    }
}

void LC_HelpBrowserWidget::hideSearchResultsOverlay() {
    if (m_appFilterInstalled && QCoreApplication::instance() != nullptr) {
        QCoreApplication::instance()->removeEventFilter(this);
        m_appFilterInstalled = false;
    }
    if (m_searchOverlay != nullptr && m_searchOverlay->isVisible()) {
        m_searchOverlay->hide();
    }
}

void LC_HelpBrowserWidget::repositionSearchResultsOverlay() {
    if (m_searchOverlay == nullptr || ui->wTopBar == nullptr || m_searchResultsView == nullptr || m_searchResultsModel == nullptr) {
        return;
    }
    if (!m_searchOverlay->isVisible() && isTreeVisible()) {
        return;
    }

    const QPoint topLeft = ui->wTopBar->mapTo(this, QPoint(0, ui->wTopBar->height()));
    const int overlayX = qMax(0, topLeft.x());
    const int overlayY = qMax(0, topLeft.y() + 2);
    const int overlayWidth = qMax(180, qMin(ui->wTopBar->width(), width() - overlayX));

    const int rowCount = m_searchResultsModel->rowCount();
    int contentHeight = 0;
    const int maxRows = qMin(rowCount, 8);
    for (int r = 0; r < maxRows; ++r) {
        const int h = m_searchResultsView->sizeHintForRow(r);
        contentHeight += (h > 0) ? h : 36;
    }
    const int maxAvailableHeight = qMax(60, height() - overlayY - 6);
    const int overlayHeight = qMin(maxAvailableHeight, contentHeight + 6);

    m_searchOverlay->setGeometry(overlayX, overlayY, overlayWidth, overlayHeight);
}

void LC_HelpBrowserWidget::moveSearchSelection(int delta) {
    if (m_searchResultsView == nullptr || m_searchResultsModel == nullptr) {
        return;
    }

    const int count = m_searchResultsModel->rowCount();
    if (count <= 0) {
        return;
    }

    const QModelIndex current = m_searchResultsView->currentIndex();
    int row = current.isValid() ? current.row() : -1;
    if (row < 0) {
        row = (delta >= 0) ? 0 : count - 1;
    }
    else {
        row = qBound(0, row + delta, count - 1);
    }

    const QModelIndex target = m_searchResultsModel->index(row, 0);
    if ((target.flags() & Qt::ItemIsEnabled) != 0) {
        m_searchResultsView->setCurrentIndex(target);
        m_searchResultsView->scrollTo(target);
    }
}



void LC_HelpBrowserWidget::activateSearchResultIndex(const QModelIndex& index) {
    if (!index.isValid() || (index.flags() & Qt::ItemIsEnabled) == 0) {
        return;
    }

    const QString pageId = index.data(ROLE_PAGE_ID).toString();
    hideSearchResultsOverlay();

    if (ui->categoryBrowser != nullptr) {
        if (auto* searchEdit = qobject_cast<LC_SearchLineEdit*>(ui->categoryBrowser->searchLineEdit());
            searchEdit != nullptr) {
            searchEdit->addCurrentTextToHistory();
        }
    }

    if (!pageId.isEmpty()) {
        selectTopic(pageId);
    }
}

bool LC_HelpBrowserWidget::isPointInsideSearchWidgets(const QPoint& globalPos) const {
    if (m_searchOverlay != nullptr && m_searchOverlay->isVisible()) {
        const QRect overlayRect(m_searchOverlay->mapToGlobal(QPoint(0, 0)), m_searchOverlay->size());
        if (overlayRect.contains(globalPos)) {
            return true;
        }
    }
    if (ui->categoryBrowser != nullptr && ui->categoryBrowser->searchLineEdit() != nullptr) {
        const QLineEdit* searchEdit = ui->categoryBrowser->searchLineEdit();
        const QRect editRect(searchEdit->mapToGlobal(QPoint(0, 0)), searchEdit->size());
        if (editRect.contains(globalPos)) {
            return true;
        }
    }
    return false;
}

const LC_HelpBrowserWidgetOptions& LC_HelpBrowserWidget::docsOptions() const {
    return m_options;
}

LC_HelpBrowserWidgetOptions& LC_HelpBrowserWidget::docsOptions() {
    return m_options;
}

void LC_HelpBrowserWidget::setShowToolHelpWhenToolInvoked(bool show) {
    CFG_WidgetHelpBrowser::o_autoShowHelpForActiveTool = show;
}

bool LC_HelpBrowserWidget::getShowToolHelpWhenToolInvoked() const {
    return ui->tbAutoHelp->isChecked();
}

void LC_HelpBrowserWidget::onShowCurrentToolHelp() {
    auto appWin = QC_ApplicationWindow::getAppWindow();
    auto actionContext = appWin->getActionContext();
    if (actionContext != nullptr) {
        actionContext->updateHelpBrowserWidgetForCurrentCommand();
    }
}

void LC_HelpBrowserWidget::setGraphicView(RS_GraphicView* gview) {
    const bool hasView = (gview != nullptr);
    m_graphicView = gview;
    if (hasView != m_hasGraphicView) {
        m_hasGraphicView = hasView;
        emit graphicViewAvailabilityChanged(m_hasGraphicView);
    }
}

bool LC_HelpBrowserWidget::hasGraphicView() const {
    return m_hasGraphicView;
}

QColor LC_HelpBrowserWidget::hoverLinkColor() const {
    const QPalette pal = (ui->textBrowser != nullptr) ? ui->textBrowser->palette() : QApplication::palette();
    const QColor base = pal.color(QPalette::Base);
    const QColor link = pal.color(QPalette::Link);
    const QColor text = pal.color(QPalette::Text);
    const bool isDark = (base.lightness() < 128);
    if (isDark) {
        const QColor lighter = link.lighter(135);
        return (lighter != link) ? lighter : LC_HelpHtmlRenderer::blendColors(link, QColor(Qt::white), 0.35);
    }
    const QColor darker = link.darker(145);
    return (darker != link) ? darker : LC_HelpHtmlRenderer::blendColors(link, text, 0.35);
}

void LC_HelpBrowserWidget::applyExtraSelections() {
    if (ui->textBrowser == nullptr) {
        return;
    }
    QList<QTextEdit::ExtraSelection> combined = m_searchExtraSelections;
    combined.append(m_hoverExtraSelections);
    ui->textBrowser->setExtraSelections(combined);
}

void LC_HelpBrowserWidget::clearHoverState() {
    if (m_hoveredAnchor.isEmpty() && m_hoverExtraSelections.isEmpty()) {
        return;
    }
    m_hoveredAnchor.clear();
    m_hoveredRangeStart = -1;
    m_hoveredRangeEnd = -1;
    m_hoverExtraSelections.clear();
    applyExtraSelections();
}

void LC_HelpBrowserWidget::updateHoverState(const QPoint& viewportPos) {
    if (ui->textBrowser == nullptr || m_document == nullptr) {
        return;
    }

    const QString href = ui->textBrowser->anchorAt(viewportPos);
    if (href.isEmpty()) {
        clearHoverState();
        return;
    }

    const QTextCursor cursor = ui->textBrowser->cursorForPosition(viewportPos);
    const QTextBlock block = cursor.block();
    if (!block.isValid()) {
        clearHoverState();
        return;
    }

    const int cursorPos = cursor.position();
    int rangeStart = -1;
    int rangeEnd = -1;
    int runStart = -1;
    int runEnd = -1;

    for (QTextBlock::iterator it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        if (!fragment.isValid()) {
            continue;
        }
        const int fragStart = fragment.position();
        const int fragEnd = fragStart + fragment.length();
        const QTextCharFormat fmt = fragment.charFormat();
        const bool matches = fmt.isAnchor() && (fmt.anchorHref() == href);

        if (matches) {
            if (runStart < 0) {
                runStart = fragStart;
            }
            runEnd = fragEnd;
            if (cursorPos >= runStart && cursorPos <= runEnd) {
                rangeStart = runStart;
                rangeEnd = runEnd;
            }
        }
        else {
            if (rangeStart >= 0) {
                break;
            }
            runStart = -1;
            runEnd = -1;
        }
    }

    if (rangeStart < 0 || rangeEnd <= rangeStart) {
        clearHoverState();
        return;
    }

    if (href == m_hoveredAnchor
        && rangeStart == m_hoveredRangeStart
        && rangeEnd == m_hoveredRangeEnd) {
        return;
    }

    m_hoveredAnchor = href;
    m_hoveredRangeStart = rangeStart;
    m_hoveredRangeEnd = rangeEnd;

    QTextCursor selCursor(m_document);
    selCursor.setPosition(rangeStart);
    selCursor.setPosition(rangeEnd, QTextCursor::KeepAnchor);

    QTextEdit::ExtraSelection selection;
    selection.cursor = selCursor;
    selection.format.setFontUnderline(true);
    selection.format.setForeground(hoverLinkColor());

    m_hoverExtraSelections = {selection};
    applyExtraSelections();
}

bool LC_HelpBrowserWidget::handleViewportToolTip(QHelpEvent* helpEvent) {
    if (helpEvent == nullptr || ui->textBrowser == nullptr || m_document == nullptr) {
        return false;
    }

    const QPoint pos = helpEvent->pos();
    QString tip;

    const QString anchor = ui->textBrowser->anchorAt(pos);
    if (!anchor.isEmpty()) {
        const QTextCursor cursor = ui->textBrowser->cursorForPosition(pos);
        tip = cursor.charFormat().toolTip();
    }
    else {
        const QTextCursor cursor = ui->textBrowser->cursorForPosition(pos);
        const QTextBlock block = cursor.block();
        if (block.isValid()) {
            const int cursorPos = cursor.position();
            for (QTextBlock::iterator it = block.begin(); !it.atEnd(); ++it) {
                const QTextFragment fragment = it.fragment();
                if (!fragment.isValid()) {
                    continue;
                }
                const int fragStart = fragment.position();
                const int fragEnd = fragStart + fragment.length();
                const QString fragTip = fragment.charFormat().toolTip();
                if (!fragTip.isEmpty() && cursorPos >= fragStart && cursorPos <= fragEnd) {
                    QTextCursor cStart(m_document);
                    cStart.setPosition(fragStart);
                    QTextCursor cEnd(m_document);
                    cEnd.setPosition(fragEnd);
                    const QRect rStart = ui->textBrowser->cursorRect(cStart);
                    const QRect rEnd = ui->textBrowser->cursorRect(cEnd);
                    const QRect bounds = rStart.united(rEnd).adjusted(-2, -2, 2, 2);
                    if (bounds.contains(pos)) {
                        tip = fragTip;
                    }
                    break;
                }
            }
        }
    }

    if (!tip.isEmpty()) {
        QToolTip::showText(helpEvent->globalPos(), tip, ui->textBrowser->viewport());
    }
    else {
        QToolTip::hideText();
    }

    helpEvent->accept();
    return true;
}


QString LC_HelpBrowserWidget::activeSearchFilter() const {
    if (ui->categoryBrowser != nullptr && ui->categoryBrowser->searchLineEdit() != nullptr) {
        return ui->categoryBrowser->searchLineEdit()->text().trimmed();
    }
    return QString();
}

QList<LC_HelpBrowserWidget::SearchMatchEntry> LC_HelpBrowserWidget::collectSearchMatches(
    const QString& filterText,
    bool sortByScore) const {
    QList<SearchMatchEntry> entries;
    if (ui->categoryBrowser == nullptr || ui->categoryBrowser->filterModel() == nullptr) {
        return entries;
    }

    const LC_CategoryFilterModel* filterModel = ui->categoryBrowser->filterModel();
    const int rootCount = filterModel->rowCount();
    for (int r = 0; r < rootCount; ++r) {
        collectMatchingSearchItems(filterModel->index(r, 0), filterText, entries);
    }

    if (sortByScore) {
        std::stable_sort(entries.begin(), entries.end(),
                         [](const SearchMatchEntry& a, const SearchMatchEntry& b) {
                             return a.m_score > b.m_score;
                         });
    }

    return entries;
}

QStringList LC_HelpBrowserWidget::searchResultPageIds(const QString& filterText) const {
    QStringList ids;
    const QString trimmed = filterText.trimmed();
    if (trimmed.isEmpty() || ui->categoryBrowser == nullptr) {
        return ids;
    }

    const QList<SearchMatchEntry> entries = collectSearchMatches(trimmed, !isTreeVisible());
    ids.reserve(entries.size());
    for (const SearchMatchEntry& entry : entries) {
        if (ui->categoryBrowser->matchesSearchIndex(entry.m_pageId, trimmed) && !ids.contains(entry.m_pageId)) {
            ids.append(entry.m_pageId);
        }
    }
    return ids;
}

void LC_HelpBrowserWidget::onOptionsClicked() {
    LC_DlgHelpBrowserWidetOptions dialog(this, &m_options);
    if (dialog.exec() == QDialog::Accepted) {
        m_compactWidthThreshold = qMax(100, m_options.m_compactWidthThreshold);
        updateCompactLayoutState(false);
        updateDocumentIconSize();

        for (const auto& provider : m_providers) {
            if (provider != nullptr) {
                provider->onOptionsChanged(m_options);
            }
        }

        if (ui->categoryBrowser != nullptr) {
            if (auto* homePage = dynamic_cast<LC_HelpPage*>(
                    ui->categoryBrowser->pageById(QStringLiteral("home")));
                homePage != nullptr) {
                applyHomeHighlightFilter(homePage);
                }

            m_suppressSearchRefresh = true;
            ui->categoryBrowser->rebuildSearchIndex();
            ui->categoryBrowser->refreshSearchFilter();
            m_suppressSearchRefresh = false;
        }

        refreshActivePagePreservingScroll();
        emit optionsChanged();
    }
}

void LC_HelpBrowserWidget::updateDocumentIconSize() {
    if (m_document == nullptr) {
        return;
    }
    m_document->setIconPixelSize(LC_HelpHtmlRenderer::titleIconSizePx(htmlOptions()));
}

void LC_HelpBrowserWidget::onAnchorClicked(const QUrl& url) {
    const QString raw = url.toString();
    if (raw.startsWith(QLatin1Char('#'))) {
        for (const auto& provider : m_providers) {
            if (provider != nullptr && provider->handleAnchorClicked(url)) {
                return;
            }
        }
        if (ui->textBrowser != nullptr) {
            ui->textBrowser->scrollToAnchor(raw.mid(1));
        }
        return;
    }

    if (raw == QStringLiteral("home:") || raw == QStringLiteral("home")) {
        showHome();
        return;
    }

    if (raw.startsWith(QStringLiteral("page:"))) {
        const QString target = raw.mid(QStringLiteral("page:").size());
        const qsizetype hashIdx = target.indexOf(QLatin1Char('#'));
        if (hashIdx >= 0) {
            selectTopic(target.left(hashIdx), target.mid(hashIdx + 1));
        }
        else {
            selectTopic(target);
        }
        return;
    }

    for (const auto& provider : m_providers) {
        if (provider != nullptr && provider->handleAnchorClicked(url)) {
            return;
        }
    }

    if (m_anchorHandler != nullptr) {
        m_anchorHandler(url);
        return;
    }
    handleDefaultAnchor(url);
}

void LC_HelpBrowserWidget::ensureInitialized() {
    if (m_finalized) {
        return;
    }

    for (const auto& provider : m_providers) {
        if (provider != nullptr) {
            provider->populate(this);
        }
    }

    finalizePages();
}

QList<LC_HelpHomePageSection> LC_HelpBrowserWidget::collectUniqueHomeSections() const {
    QList<LC_HelpHomePageSection> sections;
    QSet<QString> seenSectionIds;
    int fallbackCounter = 1;

    for (const auto& provider : m_providers) {
        if (provider == nullptr) {
            continue;
        }
        for (LC_HelpHomePageSection section : provider->homeSections()) {
            if (section.m_sectionId.isEmpty()) {
                section.m_sectionId = QStringLiteral("section-%1").arg(fallbackCounter++);
                LC_ERR << "LC_DocsBrowserWidget: Empty m_sectionId in homeSections(), assigned:"
                       << section.m_sectionId;
            }
            if (seenSectionIds.contains(section.m_sectionId)) {
                const QString originalId = section.m_sectionId;
                int suffix = 2;
                QString disambiguated;
                do {
                    disambiguated = QStringLiteral("%1-%2").arg(originalId).arg(suffix++);
                } while (seenSectionIds.contains(disambiguated));
                LC_ERR << "LC_DocsBrowserWidget: Duplicate home m_sectionId" << originalId
                       << "- disambiguated to" << disambiguated;
                section.m_sectionId = disambiguated;
            }
            seenSectionIds.insert(section.m_sectionId);

            std::stable_sort(section.m_items.begin(), section.m_items.end(),
                             [](const LC_HelpHomePageItem& a, const LC_HelpHomePageItem& b) {
                                 return a.m_sortWeight < b.m_sortWeight;
                             });
            sections.append(std::move(section));
        }
    }

    std::stable_sort(sections.begin(), sections.end(),
                     [](const LC_HelpHomePageSection& a, const LC_HelpHomePageSection& b) {
                         return a.m_sortWeight < b.m_sortWeight;
                     });
    return sections;
}

void LC_HelpBrowserWidget::applyHomeHighlightFilter(LC_HelpPage* homePage) const {
    if (homePage == nullptr) {
        return;
    }

    if (m_options.m_searchFullContent) {
        homePage->setHighlightMatchFilter(nullptr);
        return;
    }

    homePage->setHighlightMatchFilter([this](const QTextCursor& match) {
        const QTextBlock block = match.block();
        if (!block.isValid()) {
            return false;
        }
        QTextCursor probe(match.document());
        probe.setPosition(qMin(match.selectionStart() + 1, match.selectionEnd()));
        if (probe.charFormat().isAnchor()) {
            return false;
        }
        const int minTitlePt = LC_HelpHtmlRenderer::titleFontPt(htmlOptions());
        return probe.charFormat().fontPointSize() >= static_cast<qreal>(minTitlePt);
    });
}

void LC_HelpBrowserWidget::registerUnifiedHomePage() {
    const QList<LC_HelpHomePageSection> sections = collectUniqueHomeSections();
    if (sections.isEmpty()) {
        registerDefaultPlaceholderHome();
        return;
    }

    auto homePage = std::make_unique<LC_HelpPage>(
        QStringLiteral("home"),
        QString(),
        tr("Home"),
        ui->textBrowser);
    homePage->setSortWeight(0);
    homePage->setIcon(QIcon(QStringLiteral(":/icons/docs_home.lci")));
    homePage->setToolTip(tr("Documentation overview and tool categories"));
    homePage->setSearchKeywords({tr("Home"), tr("Overview"), tr("Documentation"), tr("Manual")});
    homePage->setActivationCallback([this, sections](LC_HelpPage*) {
        setHtmlContent(buildHomeHtml(sections));
    });
    applyHomeHighlightFilter(homePage.get());
    registerPage(std::move(homePage));
}


void LC_HelpBrowserWidget::exportManualToPdf() {
    ensureInitialized();

    LC_HelpPagesExporter::Context context;
    context.m_parentWidget = this;
    context.m_docsOptions = m_options;
    context.m_hasTransientPage = hasTransientPage();
    context.m_providers.reserve(static_cast<qsizetype>(m_providers.size()));
    for (const auto& provider : m_providers) {
        if (provider != nullptr) {
            context.m_providers.append(provider.get());
        }
    }

    if (ui->categoryBrowser != nullptr) {
        if (const LC_CategoryPageInterface* activePage = ui->categoryBrowser->activePage();
            activePage != nullptr) {
            context.m_activePageId = activePage->id();
            }
        context.m_pageById = [this](const QString& pageId) -> const LC_CategoryPageInterface* {
            return (ui->categoryBrowser != nullptr) ? ui->categoryBrowser->pageById(pageId) : nullptr;
            };
        context.m_childPageIds = [this](const QString& parentId) -> QStringList {
            return (ui->categoryBrowser != nullptr) ? ui->categoryBrowser->childPageIds(parentId) : QStringList{};
        };
    }

    context.m_navLinksBuilder = [this](const QString& pageId,
                                       const QString& upHref,
                                       const QString& upTargetTitle) {
        return navLinksForPage(pageId, upHref, upTargetTitle, true);
    };
    context.m_homeBodyBuilder = [this](const LC_HelpHtmlOptions& htmlOpts, bool includePlaceholderLegend) {
        return buildHomeBodyFragment(collectUniqueHomeSections(), htmlOpts, includePlaceholderLegend);
    };

    LC_HelpPagesExporter exporter(std::move(context));
    exporter.exportManual();
}

QString LC_HelpBrowserWidget::buildHomeBodyFragment(const QList<LC_HelpHomePageSection>& sections,
                                                    const LC_HelpHtmlOptions& htmlOpts,
                                                    bool includePlaceholderLegend) const {
    const int titleIconPx = LC_HelpHtmlRenderer::titleIconSizePx(htmlOpts);
    const int inlineIconPx = LC_HelpHtmlRenderer::inlineIconSizePx(htmlOpts);

    int totalItems = 0;
    for (const LC_HelpHomePageSection& section : sections) {
        totalItems += static_cast<int>(section.m_items.size());
    }

    const QString subtitleText = (sections.size() == 1)
                                     ? tr("%1 categories").arg(totalItems)
                                     : tr("%1 entries across %2 sections")
                                           .arg(totalItems)
                                           .arg(static_cast<int>(sections.size()));

    QString body;
    body += LC_HelpHtmlRenderer::renderHeader(
        QStringLiteral(":/icons/docs_home.lci"),
        titleIconPx,
        tr("LibreCAD Reference Manual"),
        QStringLiteral("<div class=\"doc-action-id\">%1</div>").arg(subtitleText.toHtmlEscaped()));

    body += QStringLiteral("<p class=\"doc-summary\">%1</p>")
                .arg(tr("Browse tools and guides by category or search by name, command, option, or keyword.")
                         .toHtmlEscaped());

    for (const LC_HelpHomePageSection& section : sections) {
        body += LC_HelpHtmlRenderer::renderSectionStart(
            QStringLiteral("home-sec-%1").arg(section.m_sectionId),
            section.m_title,
            section.m_intro);

        const bool hasMetaColumn = !section.m_metaColumnLabel.isEmpty();
        QList<LC_HelpTableColumn> columns;
        if (!htmlOpts.m_compactLayout) {
            const QString itemLabel = section.m_itemColumnLabel.isEmpty()
                                          ? tr("Topic")
                                          : section.m_itemColumnLabel;
            columns.append({itemLabel.toHtmlEscaped(), true, 0});
            if (hasMetaColumn) {
                columns.append({section.m_metaColumnLabel.toHtmlEscaped(), true, 0});
            }
            columns.append({tr("Description").toHtmlEscaped(), false, 0});
        }

        QList<LC_HelpTableRow> rows;
        rows.reserve(section.m_items.size());
        for (const LC_HelpHomePageItem& item : section.m_items) {
            QString href = item.m_href;
            if (href.isEmpty()) {
                href = QStringLiteral("page:") + item.m_pageId;
            }
            LC_HelpTableRow row;
            if (htmlOpts.m_compactLayout) {
                row.m_stackedTitleHtml = QStringLiteral("<a href=\"%1\"><strong>%2</strong></a>")
                                             .arg(href.toHtmlEscaped(), item.m_title.toHtmlEscaped());
                if (!item.m_metaText.isEmpty()) {
                    row.m_stackedTitleSuffixHtml = QStringLiteral(" <span class=\"doc-action-id\">(%1)</span>")
                                                       .arg(item.m_metaText.toHtmlEscaped());
                }
                if (!item.m_description.isEmpty()) {
                    row.m_stackedMetaHtml = QStringLiteral("<div class=\"stacked-meta\">%1</div>")
                                                .arg(item.m_description.toHtmlEscaped());
                }
            }
            else {
                const QString iconPrefix = LC_HelpHtmlRenderer::renderInlineIcon(item.m_iconPath, inlineIconPx);
                row.m_cellsHtml.append(QStringLiteral("%1<a href=\"%2\"><strong>%3</strong></a>")
                                           .arg(iconPrefix, href.toHtmlEscaped(), item.m_title.toHtmlEscaped()));
                if (hasMetaColumn) {
                    row.m_cellsHtml.append(item.m_metaText.toHtmlEscaped());
                }
                row.m_cellsHtml.append(item.m_description.toHtmlEscaped());
            }
            rows.append(std::move(row));
        }

        body += LC_HelpHtmlRenderer::renderDataTable(
            QStringLiteral("data-table"),
            columns,
            rows,
            htmlOpts.m_compactLayout);
    }

    if (includePlaceholderLegend) {
        body += LC_HelpHtmlRenderer::renderSectionStart(
            QStringLiteral("home-sec-legend"),
            tr("Formatting Legend"),
            tr("Visual styles used throughout this manual for keys, commands, prompts, and options."));
        body += LC_HelpHtmlRenderer::renderPlaceholderLegend();
    }

    return body;
}

QString LC_HelpBrowserWidget::buildHomeHtml(const QList<LC_HelpHomePageSection>& sections) const {
    const LC_HelpHtmlOptions htmlOpts = htmlOptions();
    const QString body = buildHomeBodyFragment(sections, htmlOpts, false);
    const QPalette pal = (ui->textBrowser != nullptr) ? ui->textBrowser->palette() : QApplication::palette();
    return LC_HelpHtmlRenderer::wrapStyledInAppDocument(
        tr("LibreCAD Reference Manual"),
        body,
        pal,
        htmlOpts);
}

bool LC_HelpBrowserWidget::doHasTopic(const QString& pageId) const {
    if (pageId.isEmpty() || ui->categoryBrowser == nullptr) {
        return false;
    }
    if (!m_finalized) {
        const_cast<LC_HelpBrowserWidget*>(this)->ensureInitialized();
    }
    return ui->categoryBrowser->pageById(pageId) != nullptr;
}

bool LC_HelpBrowserWidget::hasTopic(const QString& pageId) const {
    if (pageId.isEmpty()) {
        return false;
    }
    return doHasTopic(pageId);
}

bool LC_HelpBrowserWidget::hasPage(const QString& pageId) const {
    if (pageId.isEmpty()) {
        return false;
    }
    return doHasTopic(QStringLiteral("page:") + pageId);
}


bool LC_HelpBrowserWidget::hasAction(const QString& actionId) const {
    if (actionId.isEmpty()) {
        return false;
    }
    return doHasTopic(QStringLiteral("action:") + actionId);
}

void LC_HelpBrowserWidget::showWhatsThis(const QString& title, const QString& whatsThisText) {
    // fixme - complete
}

QString LC_HelpBrowserWidget::buildWhatsThisHtml(const QString& title, const QString& whatsThisText) const {
    // fixme - complete
  return "FIXME: Whats this?";
}


void LC_HelpBrowserWidget::setUIInspectorActive(bool on) {
    m_helpInspector->setActive(on);
}

void LC_HelpBrowserWidget::setHelpInspector(LC_HelpInspector* helpInspector) {
    m_helpInspector.reset(helpInspector);
}
