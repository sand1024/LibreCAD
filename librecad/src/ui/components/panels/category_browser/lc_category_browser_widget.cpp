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

#include "lc_category_browser_widget.h"

#include <QElapsedTimer>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QKeySequence>
#include <QLayout>
#include <QResizeEvent>
#include <QSplitter>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <QElapsedTimer>

#include "lc_breadcrumb_bar.h"
#include "lc_preview_visibility_controller.h"
#include "lc_setting.h"
#include "qc_applicationwindow.h"
#include "rs_debug.h"
#include "ui_lc_category_browser_widget.h"

namespace {
    class LC_CategoryBrowserStateData {
    public:
        explicit LC_CategoryBrowserStateData(const LC_SettingsGroupBase* original)
            : o_CategoriesTreeWidth(original, "CategoriesTreeWidth", 150)
            , o_PreviewWidth(original, "PreviewWidth", 150)
            , o_SearchHistory(original, "SearchHistory", "")
            , o_ActiveCategory(original, "ActiveCategory", "") {
        }

        LC_Setting<int> o_CategoriesTreeWidth;
        LC_Setting<int> o_PreviewWidth;
        LC_Setting<QString> o_SearchHistory;
        LC_Setting<QString> o_ActiveCategory;
    };
}

LC_CategoryBrowserWidget::LC_CategoryBrowserWidget(QWidget* parent)
    : QWidget(parent)
    , ui(std::make_unique<Ui::LC_CategoryBrowserWidget>()) {
    ui->setupUi(this);

    ui->wContainerTopBar->setVisible(false);
    ui->wContainerHeader->setVisible(false);
    ui->wContainerPreview->setVisible(false);
    ui->bannerWidget->setVisible(false);
    ui->wContainerBottom->setVisible(false);

    ui->splMain->setChildrenCollapsible(false);
    ui->splMain->setStretchFactor(0, 0);
    ui->splMain->setStretchFactor(1, 3);

    ui->tvCategoriesTree->setHeaderHidden(true);
    ui->tvCategoriesTree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tvCategoriesTree->setMinimumWidth(150);
    ui->tvCategoriesTree->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

    m_treeModel = new QStandardItemModel(this);
    m_filterModel = new LC_CategoryFilterModel(this, [this](const QString& pageId, const QString& filterText) {
        return matchesSearchIndex(pageId, filterText);
    });
    m_filterModel->setSourceModel(m_treeModel);
    ui->tvCategoriesTree->setModel(m_filterModel);

    int idealLeftWidth = ui->tvCategoriesTree->sizeHint().width();
    if (idealLeftWidth < 150) {
        idealLeftWidth = 150;
    }
    ui->splMain->setSizes(QList<int>() << idealLeftWidth << 10000);

    m_findShortcut = new QShortcut(QKeySequence(QKeySequence::Find), this);
    m_findShortcut->setContext(Qt::WidgetWithChildrenShortcut);

    /*
     fixme  - remove, but not now - let is stay for a while

     debug code, let it be there for now for some time, useful to track clash in shortcuts

    connect(m_findShortcut, &QShortcut::activatedAmbiguously, this, []() {
        LC_ERR << "=== Ambiguous QKeySequence::Find detected! ===";
     const QKeySequence targetSeq(QKeySequence::Find);

     // 1. Check all QShortcut instances in the window
     for (QShortcut* sc : QC_ApplicationWindow::getAppWindow()->findChildren<QShortcut*>()) {
         if (sc->key() == targetSeq) {
             LC_ERR << "Conflicting QShortcut:" << sc
                        << "ObjectName:" << sc->objectName()
                        << "Context:" << sc->context()
                        << "Parent:" << sc->parent();
         }
     }

     // 2. Check all QAction instances in the window (menus, toolbars, widgets)
     for (QAction* act : QC_ApplicationWindow::getAppWindow()->findChildren<QAction*>()) {
         if (act->shortcuts().contains(targetSeq)) {
             LC_ERR << "Conflicting QAction:" << act
                        << "ObjectName:" << act->objectName()
                        << "Text:" << act->text()
                        << "Context:" << act->shortcutContext()
                        << "Parent:" << act->parent();
         }
     }
    });
    */

    connect(m_findShortcut, &QShortcut::activated, this, [this]() {
         ui->leSearch->setFocus(Qt::ShortcutFocusReason);
         ui->leSearch->selectAll();
         emit searchShortcutActivated();
     });

    setSearchPlaceholder(tr("Search..."), tr("Search... (%1)"));

    connect(ui->leSearch, &QLineEdit::textChanged, this, &LC_CategoryBrowserWidget::onSearchTextChanged);
    connect(ui->leSearch, &QLineEdit::returnPressed, this, &LC_CategoryBrowserWidget::onSearchReturnPressed);

    connect(ui->tvCategoriesTree, &QTreeView::activated, this, &LC_CategoryBrowserWidget::onCategorySelected);
    connect(ui->tvCategoriesTree, &QTreeView::clicked, this, [this](const QModelIndex& index) {
        if (index.isValid()) {
            emit categoryClicked(index.data(Qt::UserRole).toString());
        }
    });

    connect(ui->tvCategoriesTree, &QTreeView::customContextMenuRequested,
            this, &LC_CategoryBrowserWidget::onCategoriesTreeContextMenuRequested);

    connect(ui->tvCategoriesTree->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &LC_CategoryBrowserWidget::onCategorySelected);


    connect(ui->wBreadcrumbs, &LC_BreadcrumbBar::breadcrumbClicked, this, [this](const QString& pageId) {
        emit categoryClicked(pageId);
        selectPage(pageId);
    });

    connect(ui->btnBack, &QToolButton::clicked, this, &LC_CategoryBrowserWidget::onNavigateBack);
    connect(ui->btnForward, &QToolButton::clicked, this, &LC_CategoryBrowserWidget::onNavigateForward);
    setupNavigationShortcuts();

    ui->splPreview->setChildrenCollapsible(false);
    ui->splPreview->setStretchFactor(0, 1);
    ui->splPreview->setStretchFactor(1, 0);

    connect(ui->splPreview, &QSplitter::splitterMoved, this, [this](int, int) {
        if (ui->wContainerPreview->isVisible()) {
            const QList<int> sizes = ui->splPreview->sizes();
            if (sizes.size() >= 2 && sizes[1] > 50) {
                m_savedPreviewWidth = sizes[1];
            }
        }
    });

     connect(ui->tbCollapseAllCategories, &QToolButton::clicked,
        this, &LC_CategoryBrowserWidget::collapseAllCategoryItems);
    connect(ui->tbCategoriesExpandAllCategories, &QToolButton::clicked,
            this, &LC_CategoryBrowserWidget::expandAllCategoryItems);


    setSupportsCollapseExpandCategories(true);
}

LC_CategoryBrowserWidget::~LC_CategoryBrowserWidget() = default;

void LC_CategoryBrowserWidget::setSupportsCollapseExpandCategories(bool supports) {
    m_supportsCollapseExpandCategories = supports;
    ui->tbCategoriesExpandAllCategories->setVisible(supports);
    ui->tbCollapseAllCategories->setVisible(supports);
    if (ui->tvCategoriesTree != nullptr) {
        ui->tvCategoriesTree->setContextMenuPolicy(supports ? Qt::CustomContextMenu : Qt::NoContextMenu);
    }
}

void LC_CategoryBrowserWidget::setReadOnly(bool readOnly) {
    m_readOnly = readOnly;
    updateGatingState();
}

void LC_CategoryBrowserWidget::setFindShortcutContext(Qt::ShortcutContext context) {
    if (m_findShortcut != nullptr) {
        m_findShortcut->setContext(context);
    }
}

void LC_CategoryBrowserWidget::setNavigationShortcutContext(Qt::ShortcutContext context) {
    if (m_backShortcut != nullptr) {
        m_backShortcut->setContext(context);
    }
    if (m_forwardShortcut != nullptr) {
        m_forwardShortcut->setContext(context);
    }
}

void LC_CategoryBrowserWidget::setupNavigationShortcuts() {
    const QKeySequence backKey(Qt::ALT | Qt::Key_Left);
    const QKeySequence forwardKey(Qt::ALT | Qt::Key_Right);

    m_backShortcut = createNavigationShortcut({backKey, QKeySequence(Qt::Key_Back)}, ui->btnBack);
    m_forwardShortcut = createNavigationShortcut({forwardKey, QKeySequence(Qt::Key_Forward)}, ui->btnForward);

    if (ui->btnBack != nullptr) {
        ui->btnBack->setToolTip(
            tr("Back Button\n\nNavigates backward in the list\nof previously visited pages (%1)")
                .arg(backKey.toString(QKeySequence::NativeText)));
    }
    if (ui->btnForward != nullptr) {
        ui->btnForward->setToolTip(
            tr("Forward Button\n\nNavigates forward in the list\nof previously visited pages (%1)")
                .arg(forwardKey.toString(QKeySequence::NativeText)));
    }
}

QShortcut* LC_CategoryBrowserWidget::createNavigationShortcut(const QList<QKeySequence>& keys,
                                                              QToolButton* targetButton) {
    auto* shortcut = new QShortcut(this);
    shortcut->setKeys(keys);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    shortcut->setEnabled(targetButton != nullptr && targetButton->isEnabled());
    connect(shortcut, &QShortcut::activated, this, [targetButton]() {
        if (targetButton != nullptr && targetButton->isEnabled() && targetButton->isVisible()) {
            targetButton->animateClick();
        }
    });
    return shortcut;
}

void LC_CategoryBrowserWidget::setSearchPlaceholder(const QString& placeholder, const QString& toolTipBase) {
    if (ui->leSearch != nullptr) {
        ui->leSearch->setPlaceholderText(placeholder);
        const QString base = toolTipBase.isEmpty() ? (placeholder + QStringLiteral(" (%1)")) : toolTipBase;
        updateSearchToolTip(base);
    }
}

void LC_CategoryBrowserWidget::updateSearchToolTip(const QString& toolTipBase) {
    const QString nativeShortcut = QKeySequence(QKeySequence::Find).toString(QKeySequence::NativeText);
    ui->leSearch->setToolTip(toolTipBase.arg(nativeShortcut));
}

void LC_CategoryBrowserWidget::setSharedTopBarWidget(QWidget* topBar, bool showOnlyWithScope) {
    m_sharedTopBarWidget = topBar;
    m_showSharedTopBarOnlyWithScope = showOnlyWithScope;
    if (m_activePage != nullptr) {
        updateTopBarSection(m_activePage, getScopeManagerForPage(m_activePage->id()));
    }
}

void LC_CategoryBrowserWidget::setTopBarVisible(bool visible) {
    ui->wContainerTopBar->setVisible(visible);
}

void LC_CategoryBrowserWidget::setGatedFallbackAction(std::function<void(LC_CategoryScopeInterface*)> fallback) {
    m_gatedFallbackAction = std::move(fallback);
}

void LC_CategoryBrowserWidget::hideEvent(QHideEvent* event) {
    if (m_activePage != nullptr) {
        m_activePage->onAboutToHide();
    }
    QWidget::hideEvent(event);
}

void LC_CategoryBrowserWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (m_activePage != nullptr) {
        m_activePage->onPageResized();
    }
}

LC_CategoryPageInterface::LC_CategoryShowAction LC_CategoryBrowserWidget::handleParentShown() {
    if (m_activePage == nullptr) {
        m_pendingPageActionParam.clear();
        m_pendingPageIdToOpen.clear();
        return LC_CategoryPageInterface::LC_CategoryShowAction::KeepOpen;
    }

    QVariant param;
    if (m_pendingPageIdToOpen.isEmpty() || m_activePage->id() == m_pendingPageIdToOpen) {
        param = m_pendingPageActionParam;
    }
    m_pendingPageActionParam.clear();
    m_pendingPageIdToOpen.clear();

    return m_activePage->onContainerShown(param);
}

void LC_CategoryBrowserWidget::registerPage(std::unique_ptr<LC_CategoryPageInterface> pageRef) {
    if (pageRef == nullptr) {
        return;
    }

    LC_CategoryPageInterface* page = pageRef.get();
    m_pages.push_back(std::move(pageRef));

    const QString pageId = page->id();
    m_pageMapByPageId[pageId] = page;

    page->setNavigationHandler([this](const QString& targetPageId) {
        selectPage(targetPageId);
    });

    if (page->contentWidget() != nullptr) {
        QWidget* contentWidget = page->contentWidget();
        QWidget* widgetToStack = contentWidget;

        if (page->requiresScrollArea()) {
            auto* scrollArea = new QScrollArea(ui->swContent);
            scrollArea->setWidgetResizable(true);
            scrollArea->setFrameShape(QFrame::NoFrame);
            scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
            scrollArea->setWidget(contentWidget);

            m_pageScrollAreas[pageId] = scrollArea;
            widgetToStack = scrollArea;
        }

        m_pageStackedWidgets[pageId] = widgetToStack;
        if (ui->swContent->indexOf(widgetToStack) == -1) {
            ui->swContent->addWidget(widgetToStack);
        }
    }
}

void LC_CategoryBrowserWidget::registerScopeManager(const QString& groupPathId, std::unique_ptr<LC_CategoryScopeInterface> scope) {
    if (scope != nullptr) {
        m_scopes[groupPathId] = std::move(scope);
    }
}

QList<QPair<QString, QString>> LC_CategoryBrowserWidget::gatherChildLinks(const QString& parentPageId) const {
    QList<QPair<QString, QString>> links;
    for (const auto& page : m_pages) {
        if (page != nullptr && page->parentId() == parentPageId) {
            links.append({page->id(), page->displayName()});
        }
    }
    return links;
}

LC_CategoryPageInterface* LC_CategoryBrowserWidget::pageById(const QString& pageId) const {
    const auto it = m_pageMapByPageId.find(pageId);

    if (it != m_pageMapByPageId.end()) {
        return it->second;
    }
    return nullptr;
}

bool LC_CategoryBrowserWidget::isPageInitialized(const QString& pageId) const {
    return m_initializedPages.contains(pageId);
}

bool LC_CategoryBrowserWidget::isPageInitialized(const LC_CategoryPageInterface* page) const {
    if (page == nullptr) {
        return false;
    }
    return m_initializedPages.contains(page->id());
}

LC_CategoryScopeInterface* LC_CategoryBrowserWidget::getScopeManager(const QString& groupPathId) const {
    const auto it = m_scopes.find(groupPathId);
    if (it != m_scopes.end()) {
        return it->second.get();
    }
    return nullptr;
}

LC_CategoryScopeInterface* LC_CategoryBrowserWidget::getScopeManagerForPage(const QString& pageId) const {
    const auto itPage = m_pageMapByPageId.find(pageId);
    if (itPage == m_pageMapByPageId.end()) {
        return nullptr;
    }

    const LC_CategoryPageInterface* page = itPage->second;
    const QString parentId = page->parentId();

    QString bestMatchGroup;
    for (const auto& [group, scope] : m_scopes) {
        if (pageId == group || pageId.startsWith(group + ".") || parentId == group || parentId.startsWith(group + ".")) {
            if (group.length() > bestMatchGroup.length()) {
                bestMatchGroup = group;
            }
        }
    }

    if (!bestMatchGroup.isEmpty()) {
        return m_scopes.at(bestMatchGroup).get();
    }
    return nullptr;
}

void LC_CategoryBrowserWidget::forEachScopeManager(const std::function<void(LC_CategoryScopeInterface*)>& callback) const {
    if (callback == nullptr) {
        return;
    }
    for (const auto& [key, scope] : m_scopes) {
        if (scope != nullptr) {
            callback(scope.get());
        }
    }
}

void LC_CategoryBrowserWidget::forEachPage(const std::function<void(LC_CategoryPageInterface*)>& callback) const {
    if (callback == nullptr) {
        return;
    }
    for (const auto& page : m_pages) {
        if (page != nullptr) {
            callback(page.get());
        }
    }
}

void LC_CategoryBrowserWidget::finalizeInitialization() {
    buildCategoryTree();

    for (const auto& [id, page] : m_pageMapByPageId) {
        const auto pageIt = m_treeItemMapByPageId.find(id);
        if (pageIt != m_treeItemMapByPageId.end()) {
            QList<LC_CategoryPageInterface*> childPages;

            const QStandardItem* pageItem = pageIt->second;
            const int count = pageItem->rowCount();
            for (int i = 0; i < count; ++i) {
                const QStandardItem* childItem = pageItem->child(i, 0);
                if (childItem == nullptr) {
                    continue;
                }
                const QVariant childPageIdVariant = childItem->data(Qt::UserRole);
                if (childPageIdVariant.isValid()) {
                    const QString childPageId = childPageIdVariant.toString();
                    const auto childPageIt = m_pageMapByPageId.find(childPageId);
                    if (childPageIt != m_pageMapByPageId.end()) {
                        childPages.append(childPageIt->second);
                    }
                }
            }

            if (!childPages.isEmpty()) {
                page->setChildPages(childPages);
            }
        }
    }

    rebuildSearchIndex();
    restoreTreeExpandedState();
}

void LC_CategoryBrowserWidget::rebuildSearchIndex() {
    m_searchIndex.clear();
    for (const auto& [id, page] : m_pageMapByPageId) {
        if (page != nullptr) {
            m_searchIndex[page->id()] = page->searchKeywords();
        }
    }
}

void LC_CategoryBrowserWidget::refreshSearchFilter() {
    if (ui->leSearch != nullptr) {
        onSearchTextChanged(ui->leSearch->text());
    }
}

bool LC_CategoryBrowserWidget::matchesSearchIndex(const QString& pageId, const QString& filterText) const {
    const QStringList tokens = LC_CategoryPageInterface::tokenizeSearchQuery(filterText);
    if (tokens.isEmpty()) {
        return true;
    }

    const auto it = m_pageMapByPageId.find(pageId);
    const LC_CategoryPageInterface* page = (it != m_pageMapByPageId.end()) ? it->second : nullptr;
    const QString displayName = (page != nullptr) ? page->displayName() : QString();

    if (m_searchIndex.contains(pageId)) {
        if (LC_CategoryPageInterface::matchesSearchTokens(displayName, m_searchIndex.value(pageId), tokens)) {
            return true;
        }
    }

    if (page != nullptr) {
        return page->matchesFilter(filterText);
    }
    return false;
}

void LC_CategoryBrowserWidget::sortItemsByWeight(std::vector<QStandardItem*>& items) const {
    std::stable_sort(items.begin(), items.end(), [this](QStandardItem* a, QStandardItem* b) {
        int weightA = 0;
        int weightB = 0;
        if (a != nullptr) {
            const auto itA = m_pageMapByPageId.find(a->data(Qt::UserRole).toString());
            if (itA != m_pageMapByPageId.end() && itA->second != nullptr) {
                weightA = itA->second->sortWeight();
            }
        }
        if (b != nullptr) {
            const auto itB = m_pageMapByPageId.find(b->data(Qt::UserRole).toString());
            if (itB != m_pageMapByPageId.end() && itB->second != nullptr) {
                weightB = itB->second->sortWeight();
            }
        }
        return weightA < weightB;
    });
}

void LC_CategoryBrowserWidget::sortChildrenByWeight(QStandardItem* parentItem) const {
    if (parentItem == nullptr) {
        return;
    }

    if (parentItem->rowCount() <= 1) {
        if (parentItem->rowCount() == 1) {
            sortChildrenByWeight(parentItem->child(0));
        }
        return;
    }

    std::vector<QStandardItem*> children;
    while (parentItem->rowCount() > 0) {
        children.push_back(parentItem->takeRow(0).at(0));
    }

    sortItemsByWeight(children);

    for (auto* child : children) {
        parentItem->appendRow(child);
        sortChildrenByWeight(child);
    }
}

QStandardItem* LC_CategoryBrowserWidget::createTreeItem(const LC_CategoryPageInterface* page) const {
    auto* item = new QStandardItem(page->displayName());
    item->setData(page->id(), Qt::UserRole);

    const QIcon pageIcon = page->icon();
    if (!pageIcon.isNull()) {
        item->setIcon(pageIcon);
    }

    const QString pageToolTip = page->toolTip();
    if (!pageToolTip.isEmpty()) {
        item->setToolTip(pageToolTip);
    }

    if (page->isMuted()) {
        item->setForeground(QApplication::palette().brush(QPalette::Disabled, QPalette::Text));
    }

    return item;
}

void LC_CategoryBrowserWidget::buildCategoryTree() {
    m_treeModel->clear();
    m_treeItemMapByPageId.clear();

    std::vector<LC_CategoryPageInterface*> pending;
    for (const auto& page : m_pages) {
        if (page != nullptr) {
            pending.push_back(page.get());
        }
    }

    bool insertedAny = true;
    while (!pending.empty() && insertedAny) {
        insertedAny = false;
        for (auto it = pending.begin(); it != pending.end();) {
            const LC_CategoryPageInterface* page = *it;
            const QString parentId = page->parentId();
            const QString pageId = page->id();

            if (parentId.isEmpty()) {
                QStandardItem* item = createTreeItem(page);
                m_treeModel->appendRow(item);
                m_treeItemMapByPageId[pageId] = item;
                it = pending.erase(it);
                insertedAny = true;
            }
            else {
                const auto parentIt = m_treeItemMapByPageId.find(parentId);
                if (parentIt != m_treeItemMapByPageId.end()) {
                    auto* parentItem = parentIt->second;
                    QStandardItem* item = createTreeItem(page);
                    parentItem->appendRow(item);
                    m_treeItemMapByPageId[pageId] = item;
                    it = pending.erase(it);
                    insertedAny = true;
                }
                else {
                    ++it;
                }
            }
        }
    }


    if (!pending.empty()) {
        for (const auto* orphan : pending) {
            if (orphan != nullptr) {
                LC_ERR << "LC_CategoryBrowserWidget::buildCategoryTree(): Orphaned page detected!"
                       << " ID: '" << orphan->id() << "'"
                       << " parentId: '" << orphan->parentId() << "'"
                       << " displayName: '" << orphan->displayName() << "'";
            }
        }
        Q_ASSERT_X(pending.empty(), "LC_CategoryBrowserWidget::buildCategoryTree()",
                   "Orphaned or unprocessed category pages found! Check LC_ERR log for invalid parentId references.");
    }

    std::vector<QStandardItem*> rootItems;
    while (m_treeModel->rowCount() > 0) {
        rootItems.push_back(m_treeModel->takeRow(0).at(0));
    }

    sortItemsByWeight(rootItems);

    for (auto* rootItem : rootItems) {
        m_treeModel->appendRow(rootItem);
        sortChildrenByWeight(rootItem);
    }
}

void LC_CategoryBrowserWidget::requestInitialPage(const QString& pageId, const QVariant& param) {
    m_pendingPageIdToOpen = pageId;
    m_pendingPageActionParam = param;
}

bool LC_CategoryBrowserWidget::selectPage(const QString& pageId) {
    if (pageId.isEmpty()) {
        const QModelIndex firstIdx = m_filterModel->index(0, 0);
        ui->tvCategoriesTree->setCurrentIndex(firstIdx);
        if (m_activePage == nullptr || m_activePage->id() != firstIdx.data(Qt::UserRole).toString()) {
            onCategorySelected(firstIdx);
        }
        return true;
    }

    const auto itPage = m_pageMapByPageId.find(pageId);
    if (itPage == m_pageMapByPageId.end()) {
        return false;
    }

    const LC_CategoryPageInterface* page = itPage->second;
    const auto itItem = m_treeItemMapByPageId.find(page->id());
    if (itItem == m_treeItemMapByPageId.end()) {
        return false;
    }

    const QStandardItem* item = itItem->second;
    const QModelIndex sourceIndex = item->index();
    const QModelIndex proxyIndex = m_filterModel->mapFromSource(sourceIndex);

    if (proxyIndex.isValid()) {
        QModelIndex parent = proxyIndex.parent();
        while (parent.isValid()) {
            ui->tvCategoriesTree->expand(parent);
            parent = parent.parent();
        }
        ui->tvCategoriesTree->setCurrentIndex(proxyIndex);
        ui->tvCategoriesTree->scrollTo(proxyIndex);

        if (m_activePage == nullptr || m_activePage->id() != pageId) {
            onCategorySelected(proxyIndex);
        }
        return true;
    }
    return false;
}

#define DEBUG_CLEAR_

void LC_CategoryBrowserWidget::onSearchTextChanged(const QString& text) {
    m_filterModel->setFilterText(text);
    const bool hasFilterText = !text.trimmed().isEmpty();

    if (hasFilterText) {
        ui->tvCategoriesTree->expandAll();

        const bool hasMatches = m_filterModel->rowCount() > 0;
        ui->leSearch->setErrorState(!hasMatches);

        if (m_activePage != nullptr) {
            highlightPageContent(m_activePage, text);
        }
    }
    else {
        restoreTreeExpandedState();
        ui->leSearch->setErrorState(false);
#ifdef DEBUG_CLEAR
        LC_ERR << "[SEARCH_CLEAR] Filter cleared. Resetting highlights across all pages.";
#endif
        for (const auto& page : m_pages) {
            if (page != nullptr) {
#ifdef DEBUG_CLEAR
                LC_ERR << "[SEARCH_CLEAR] Clearing page:" << page->id();
#endif
                page->clearSearchHighlight();
            }
        }
    }

    emit searchFilterApplied(text);
}

void LC_CategoryBrowserWidget::onSearchReturnPressed() {
    if (ui->leSearch->text().trimmed().isEmpty() || ui->leSearch->isErrorState()) {
        return;
    }

    const QModelIndex firstIdx = findFirstVisibleIndex();
    if (firstIdx.isValid()) {
        const QString pageId = firstIdx.data(Qt::UserRole).toString();
        selectPage(pageId);
    }
}

QModelIndex LC_CategoryBrowserWidget::findFirstVisibleIndex(const QModelIndex& parent) const {
    if (m_filterModel == nullptr) {
        return QModelIndex();
    }

    if (m_filterModel->rowCount(parent) == 0) {
        return parent;
    }

    return findFirstVisibleIndex(m_filterModel->index(0, 0, parent));
}

#define DEBUG_CATEGORY_SWITCH_TIMERS_

void LC_CategoryBrowserWidget::onCategorySelected(const QModelIndex& index) {
    if (!index.isValid()) {
        return;
    }

    const QString pageId = index.data(Qt::UserRole).toString();
    const auto it = m_pageMapByPageId.find(pageId);
    if (it == m_pageMapByPageId.end()) {
        return;
    }

    LC_CategoryPageInterface* page = it->second;
    LC_CategoryScopeInterface* scope = getScopeManagerForPage(pageId);

    if (m_activePage == page && m_initializedPages.contains(pageId)) {
        return;
    }

    m_isSwitchingCategory = true;

#ifdef DEBUG_CATEGORY_SWITCH_TIMERS
    QElapsedTimer totalTimer;
    totalTimer.start();
    QElapsedTimer stepTimer;
    stepTimer.start();
#endif

    setUpdatesEnabled(false);

    LC_CategoryPageInterface* previousPage = m_activePage;
    if (previousPage != nullptr && previousPage != page) {
        previousPage->onAboutToHide();
    }
    m_activePage = page;
    m_activeScope = scope;

#ifdef DEBUG_CATEGORY_SWITCH_TIMERS
    const qint64 t_prevHide = stepTimer.restart();
#endif

    switchPageContent(page, index);

#ifdef DEBUG_CATEGORY_SWITCH_TIMERS
    const qint64 t_pageSection = stepTimer.restart();
#endif

    QLayout* rightLayout = (ui->wContainerRight != nullptr) ? ui->wContainerRight->layout() : nullptr;
    if (rightLayout != nullptr) {
        rightLayout->setEnabled(false);
    }

    updateTopBarSection(page, scope);
    emit scopeChanged(scope);

#ifdef DEBUG_CATEGORY_SWITCH_TIMERS
    const qint64 t_topBar = stepTimer.restart();
#endif

    updateHeaderSection(page, scope);

#ifdef DEBUG_CATEGORY_SWITCH_TIMERS
    const qint64 t_header = stepTimer.restart();
#endif

    QWidget* targetBottom = nullptr;
    updateBottomSection(page, scope, targetBottom);

#ifdef DEBUG_CATEGORY_SWITCH_TIMERS
    const qint64 t_bottom = stepTimer.restart();
#endif

    updatePreviewSection(page, previousPage, targetBottom);

    if (rightLayout != nullptr) {
        rightLayout->setEnabled(true);
        rightLayout->activate();
    }

#ifdef DEBUG_CATEGORY_SWITCH_TIMERS
    const qint64 t_previewSection = stepTimer.restart();
#endif

    updateGatingState();

#ifdef DEBUG_CATEGORY_SWITCH_TIMERS
    const qint64 t_gating = stepTimer.restart();
#endif

    recordNavigationHistory(pageId);

#ifdef DEBUG_CATEGORY_SWITCH_TIMERS
    const qint64 t_history = stepTimer.restart();
    QElapsedTimer paintTimer;
    paintTimer.start();
#endif

    setUpdatesEnabled(true);
    m_isSwitchingCategory = false;

#ifdef DEBUG_CATEGORY_SWITCH_TIMERS
    const qint64 t_paintFlush = paintTimer.elapsed();
    const qint64 t_total = totalTimer.elapsed();

    LC_ERR << "[PAGE SWITCH DETAILS]" << pageId
           << "\n  |- PrevHide:            " << t_prevHide << "ms"
           << "\n  |- PageSection:         " << t_pageSection << "ms"
           << "\n  |- TopBar:              " << t_topBar << "ms"
           << "\n  |- HeaderMount:         " << t_header << "ms"
           << "\n  |- BottomMount:         " << t_bottom << "ms"
           << "\n  |- PreviewSection:      " << t_previewSection << "ms"
           << "\n  |- GatingState:         " << t_gating << "ms"
           << "\n  |- History:             " << t_history << "ms"
           << "\n  |- PaintFlush:          " << t_paintFlush << "ms"
           << "\n  `- TOTAL TIME:          " << t_total << "ms";
#endif

    emit categoryChanged(pageId);
}

void LC_CategoryBrowserWidget::switchPageContent(LC_CategoryPageInterface* page, const QModelIndex& index) {
    if (page == nullptr || page->contentWidget() == nullptr) {
        return;
    }

    const QString pageId = page->id();
    const auto itWidget = m_pageStackedWidgets.find(pageId);
    if (itWidget != m_pageStackedWidgets.end() && itWidget->second != nullptr) {
        ui->swContent->setCurrentWidget(itWidget->second);
    }

    if (!m_initializedPages.contains(pageId)) {
        m_initializedPages.insert(pageId);
        page->onFirstActivated();
        emit pageInitialized(page);
    }

    page->onAboutToShow();
    updateBreadcrumbs(index);

    if (ui->leSearch != nullptr && !ui->leSearch->text().trimmed().isEmpty()) {
        highlightPageContent(page, ui->leSearch->text());
    }
    else {
        page->clearSearchHighlight();
    }
}

void LC_CategoryBrowserWidget::mountContainerWidget(QWidget* container, QWidget* targetWidget, bool updateVisibility) {
    if (container == nullptr || container->layout() == nullptr) {
        return;
    }

    QLayout* layout = container->layout();
    QWidget* currentWidget = (layout->count() > 0) ? layout->itemAt(0)->widget() : nullptr;

    if (targetWidget != currentWidget) {
        while (layout->count() > 0) {
            const QLayoutItem* item = layout->takeAt(0);
            if (item != nullptr) {
                if (item->widget() != nullptr) {
                    item->widget()->hide();
                    layout->removeWidget(item->widget());
                }
                delete item;
            }
        }

        if (targetWidget != nullptr) {
            layout->addWidget(targetWidget);
        }
    }

    if (targetWidget != nullptr) {
        targetWidget->show();
    }

    if (updateVisibility) {
        container->setVisible(targetWidget != nullptr);
    }
}

void LC_CategoryBrowserWidget::updateTopBarSection(LC_CategoryPageInterface* page, LC_CategoryScopeInterface* scope) {
    QWidget* targetTopBar = (page != nullptr) ? page->getTopBarWidget() : nullptr;
    if (targetTopBar == nullptr && scope != nullptr) {
        targetTopBar = scope->getSharedTopBarWidget();
    }
    if (targetTopBar == nullptr && m_sharedTopBarWidget != nullptr) {
        if (scope != nullptr || !m_showSharedTopBarOnlyWithScope) {
            targetTopBar = m_sharedTopBarWidget;
        }
    }

    mountContainerWidget(ui->wContainerTopBar, targetTopBar, true);
}

void LC_CategoryBrowserWidget::updateHeaderSection(LC_CategoryPageInterface* page, LC_CategoryScopeInterface* scope) {
    QWidget* targetHeader = (page != nullptr) ? page->getHeaderWidget() : nullptr;
    if (targetHeader == nullptr && scope != nullptr) {
        targetHeader = scope->getSharedHeaderWidget();
    }

    mountContainerWidget(ui->wContainerHeader, targetHeader, true);
}

void LC_CategoryBrowserWidget::updateBottomSection(LC_CategoryPageInterface* page,
                                                   LC_CategoryScopeInterface* scope,
                                                   QWidget*& outTargetBottom) {
    QWidget* targetBottom = (page != nullptr) ? page->getBottomWidget() : nullptr;
    if (targetBottom == nullptr && scope != nullptr && page != nullptr && page->acceptsSharedPreview()) {
        targetBottom = scope->getSharedBottomWidget();
    }

    outTargetBottom = targetBottom;
    mountContainerWidget(ui->wContainerBottom, targetBottom, true);

    if (targetBottom != nullptr) {
        if (auto* previewController = dynamic_cast<LC_PreviewVisibilityController*>(targetBottom); previewController != nullptr) {
            previewController->setOnPreviewVisibilityChanged([this](bool visible) {
                setEmbeddedPreviewVisible(visible);
            });
        }
    }
}

void LC_CategoryBrowserWidget::updatePreviewSection(LC_CategoryPageInterface* page,
                                                    LC_CategoryPageInterface* previousPage,
                                                    QWidget* targetBottom) {
    if (page == nullptr) {
        return;
    }

    QLayout* previewLayout = ui->wContainerPreview->layout();
    QWidget* currentPreview = (previewLayout != nullptr && previewLayout->count() > 0)
                                  ? previewLayout->itemAt(0)->widget()
                                  : nullptr;
    QWidget* targetPreview = resolvePreviewWidget(page);

    if (currentPreview != nullptr) {
        auto* livePreview = dynamic_cast<LC_LivePreview*>(currentPreview);
        if (livePreview != nullptr && previousPage != nullptr && previousPage != page) {
            livePreview->cleanupPreviewForContentCategory(previousPage->id());
        }
    }

    mountContainerWidget(ui->wContainerPreview, targetPreview, false);

    bool shouldShowPreview = (targetPreview != nullptr);
    if (shouldShowPreview && targetBottom != nullptr) {
        if (const auto* controller = dynamic_cast<const LC_PreviewVisibilityController*>(targetBottom); controller != nullptr) {
            shouldShowPreview = controller->isPreviewVisible();
        }
    }

    setEmbeddedPreviewVisible(shouldShowPreview);

    if (shouldShowPreview && targetPreview != nullptr) {
        auto* livePreview = dynamic_cast<LC_LivePreview*>(targetPreview);
        if (livePreview != nullptr) {
            livePreview->updatePreviewForContentCategory(page->id());
        }
    }
}

void LC_CategoryBrowserWidget::recordNavigationHistory(const QString& pageId) {
    if (m_isNavigatingHistory) {
        return;
    }

    bool isDuplicate = false;
    if (m_historyIndex >= 0 && m_historyIndex < static_cast<int>(m_history.size())) {
        isDuplicate = (m_history[m_historyIndex] == pageId);
    }

    if (!isDuplicate) {
        if (m_historyIndex < static_cast<int>(m_history.size()) - 1) {
            m_history.erase(m_history.begin() + m_historyIndex + 1, m_history.end());
        }
        m_history.push_back(pageId);
        m_historyIndex = static_cast<int>(m_history.size()) - 1;
    }
    updateHistoryButtons();
}

void LC_CategoryBrowserWidget::setEmbeddedPreviewVisible(bool visible) {
    if (m_activePage == nullptr) {
        return;
    }

    QWidget* targetPreview = resolvePreviewWidget(m_activePage);
    const bool shouldShow = visible && (targetPreview != nullptr);
    const bool wasVisible = ui->wContainerPreview->isVisible();

    if (shouldShow == wasVisible) {
        if (shouldShow && targetPreview != nullptr) {
            targetPreview->show();
        }
        return;
    }

    if (shouldShow) {
        if (targetPreview != nullptr) {
            targetPreview->setUpdatesEnabled(false);
        }

        ui->wContainerPreview->setVisible(true);

        int previewWidth = m_savedPreviewWidth;
        if (previewWidth < 150) {
            previewWidth = 250;
        }

        const int totalWidth = ui->splPreview->width();
        const int leftWidth = (totalWidth > previewWidth + 150) ? (totalWidth - previewWidth) : 500;
        ui->splPreview->setSizes(QList<int>{leftWidth, previewWidth});

        if (targetPreview != nullptr) {
            targetPreview->setUpdatesEnabled(true);
            targetPreview->show();
        }
    }
    else {
        const QList<int> currentSizes = ui->splPreview->sizes();
        if (currentSizes.size() >= 2 && currentSizes[1] > 50) {
            m_savedPreviewWidth = currentSizes[1];
        }
        ui->wContainerPreview->setVisible(false);
    }
}

#define DEBUT_GATING_

void LC_CategoryBrowserWidget::updateGatingState() {
    if (m_activePage == nullptr) {
        ui->bannerWidget->setVisible(false);
        ui->bannerWidget->clearAction();
        return;
    }

    LC_CategoryScopeInterface* scope = getScopeManagerForPage(m_activePage->id());

    const bool isScopeGated = (scope != nullptr && scope->isGated());
    const bool isScopeReadOnly = (scope != nullptr && scope->isReadOnly());
    const bool isPageGated = m_activePage->isPageGated();
    const bool isSystemGated = (isScopeGated && !isScopeReadOnly) || isPageGated;
    const bool effectiveReadOnly = m_readOnly || isScopeReadOnly;

#ifdef DEBUT_GATING
    LC_ERR << "[GATING_STATE] page:" << m_activePage->id()
          << "| scope:" << (scope != nullptr)
          << "| isScopeGated:" << isScopeGated
          << "| isScopeReadOnly:" << isScopeReadOnly
          << "| isPageGated:" << isPageGated
          << "| isSystemGated:" << isSystemGated
          << "| m_readOnly:" << m_readOnly
          << "| effectiveReadOnly:" << effectiveReadOnly;
#endif

    QString gatedMsg;
    QString actionTxt;
    QString gatedIcon;
    std::function<void()> actionCb;

    if (scope != nullptr && !scope->gatedMessage().isEmpty()) {
        gatedMsg = scope->gatedMessage();
        gatedIcon = scope->gatedIcon();
        actionTxt = scope->gatedActionText();
        actionCb = scope->gatedActionCallback();
    }
    else if (!m_activePage->gatedMessage().isEmpty()) {
        gatedMsg = m_activePage->gatedMessage();
        gatedIcon = m_activePage->gatedIcon();
        actionTxt = m_activePage->gatedActionText();
        actionCb = m_activePage->gatedActionCallback();
    }

    if (!gatedMsg.isEmpty()) {
        auto wrappedActionCb = [this, actionCb, scope]() {
            if (actionCb != nullptr) {
                actionCb();
            }
            else if (scope != nullptr && scope->isReadOnly() && m_gatedFallbackAction != nullptr) {
                m_gatedFallbackAction(scope);
            }
            updateGatingState();
        };

        ui->bannerWidget->setBanner(gatedMsg, gatedIcon, actionTxt, wrappedActionCb);
        ui->bannerWidget->setVisible(true);
    }
    else {
        ui->bannerWidget->setVisible(false);
        ui->bannerWidget->clearAction();
    }

    QWidget* content = m_activePage->contentWidget();
    if (content != nullptr) {
        if (!m_activePage->disablesWidgetOnGating() && !m_readOnly) {
            content->setEnabled(true);
        }
        else if (isSystemGated) {
            content->setEnabled(false);
        }
        else {
            content->setEnabled(true);
            m_activePage->setReadOnly(effectiveReadOnly);
        }
    }

    ui->wContainerTopBar->setEnabled(!isSystemGated && !m_readOnly);
    const bool disableHeaderOnReadOnly = (scope != nullptr) ? scope->disablesHeaderOnReadOnly() : true;
    ui->wContainerHeader->setEnabled(!isSystemGated && !(effectiveReadOnly && disableHeaderOnReadOnly));
    ui->wContainerBottom->setEnabled(!isSystemGated);

#ifdef DEBUT_GATING
    LC_ERR << "[GATING_RESULT] wContainerTopBar enabled:" << ui->wContainerTopBar->isEnabled()
           << "| visible:" << ui->wContainerTopBar->isVisible()
           << "| sharedTopBar enabled:" << (m_sharedTopBarWidget != nullptr ? m_sharedTopBarWidget->isEnabled() : false);
#endif
}

void LC_CategoryBrowserWidget::updateBreadcrumbs(const QModelIndex& index) {
    QList<LC_BreadcrumbBar::BreadcrumbItem> items;
    QModelIndex current = index;

    while (current.isValid()) {
        LC_BreadcrumbBar::BreadcrumbItem item;
        item.pageId = current.data(Qt::UserRole).toString();
        item.displayName = current.data(Qt::DisplayRole).toString();
        items.prepend(item);
        current = current.parent();
    }

    if (ui->wBreadcrumbs != nullptr) {
        ui->wBreadcrumbs->setBreadcrumbs(items);
    }
}

void LC_CategoryBrowserWidget::highlightPageContent(LC_CategoryPageInterface* page, const QString& filterText) const {
    if (page == nullptr) {
        return;
    }
    if (filterText.isEmpty()) {
        page->clearSearchHighlight();
        return;
    }

    page->highlightSearchPattern(filterText);

    for (const auto& target : page->searchTargets()) {
        if (target.targetWidget != nullptr && target.originalText.contains(filterText, Qt::CaseInsensitive)) {
            const auto it = m_pageScrollAreas.find(page->id());
            if (it != m_pageScrollAreas.end() && it->second != nullptr) {
                it->second->ensureWidgetVisible(target.targetWidget);
            }
            break;
        }
    }
}

void LC_CategoryBrowserWidget::onNavigateBack() {
    if (m_historyIndex > 0) {
        m_historyIndex--;
        navigateToHistoryIndex(m_historyIndex);
    }
}

void LC_CategoryBrowserWidget::onNavigateForward() {
    if (m_historyIndex >= 0 && m_historyIndex < static_cast<int>(m_history.size()) - 1) {
        m_historyIndex++;
        navigateToHistoryIndex(m_historyIndex);
    }
}

void LC_CategoryBrowserWidget::navigateToHistoryIndex(int index) {
    if (index < 0 || index >= static_cast<int>(m_history.size())) {
        return;
    }

    const QString pageId = m_history[index];

    m_isNavigatingHistory = true;
    selectPage(pageId);
    m_isNavigatingHistory = false;

    updateHistoryButtons();
}

void LC_CategoryBrowserWidget::updateHistoryButtons() const {
    const bool canGoBack = (m_historyIndex > 0);
    const bool canGoForward = (m_historyIndex >= 0 && m_historyIndex < static_cast<int>(m_history.size()) - 1);

    ui->btnBack->setEnabled(canGoBack);
    ui->btnForward->setEnabled(canGoForward);

    if (m_backShortcut != nullptr) {
        m_backShortcut->setEnabled(canGoBack);
    }
    if (m_forwardShortcut != nullptr) {
        m_forwardShortcut->setEnabled(canGoForward);
    }
}

void LC_CategoryBrowserWidget::restoreTreeExpandedState() const {
    ui->tvCategoriesTree->collapseAll();

    if (m_expandAllCategories) {
        ui->tvCategoriesTree->expandAll();
        return;
    }

    const int rootCount = m_treeModel->rowCount();
    for (int i = 0; i < rootCount; ++i) {
        const QModelIndex sourceRootIdx = m_treeModel->index(i, 0);
        const QModelIndex proxyRootIdx = m_filterModel->mapFromSource(sourceRootIdx);
        if (proxyRootIdx.isValid()) {
            ui->tvCategoriesTree->expand(proxyRootIdx);
        }
    }
}

void LC_CategoryBrowserWidget::saveState(LC_SettingsGroupBase& group, bool savePositions) const {
    LC_CategoryBrowserStateData stateData(&group);
    if (savePositions) {
        const QList<int> currentMainSplitterSizes = ui->splMain->sizes();
        if (!currentMainSplitterSizes.isEmpty()) {
            stateData.o_CategoriesTreeWidth = currentMainSplitterSizes[0];
        }

        if (ui->wContainerPreview->isVisible()) {
            const QList<int> currentPreviewSplitterSizes = ui->splPreview->sizes();
            if (currentPreviewSplitterSizes.size() >= 2 && currentPreviewSplitterSizes[1] > 50) {
                m_savedPreviewWidth = currentPreviewSplitterSizes[1];
            }
        }

        if (m_savedPreviewWidth > 50) {
            stateData.o_PreviewWidth = m_savedPreviewWidth;
        }
    }

    stateData.o_SearchHistory = ui->leSearch->history().join(";");

    for (const auto& page : m_pages) {
        if (page != nullptr) {
            page->saveState(group, savePositions);
        }
    }

    QString activeCategory;
    if (m_activePage != nullptr) {
        activeCategory = m_activePage->id();
    }
    stateData.o_ActiveCategory = activeCategory;
}

void LC_CategoryBrowserWidget::loadState(LC_SettingsGroupBase& group, bool loadPosition) {
    const LC_CategoryBrowserStateData stateData(&group);
    if (loadPosition) {
        int treeViewWidth = stateData.o_CategoriesTreeWidth;
        if (treeViewWidth < 150) {
            treeViewWidth = 150;
        }
        ui->splMain->setSizes(QList<int>() << treeViewWidth << 10000);

        int previewWidth = stateData.o_PreviewWidth;
        if (previewWidth < 150) {
            previewWidth = 250;
        }
        m_savedPreviewWidth = previewWidth;
    }

    const QString searchHistory = stateData.o_SearchHistory;
    if (!searchHistory.isEmpty()) {
        const QStringList historyItems = searchHistory.split(";");
        ui->leSearch->setHistory(historyItems);
    }

    for (const auto& page : m_pages) {
        if (page != nullptr) {
            page->loadState(group, loadPosition);
        }
    }

    QString pageToActivate;
    if (m_pendingPageIdToOpen.isEmpty()) {
        pageToActivate = stateData.o_ActiveCategory;
    }
    else {
        pageToActivate = m_pendingPageIdToOpen;
    }
    selectPage(pageToActivate);
}

std::vector<LC_CategoryPageInterface*> LC_CategoryBrowserWidget::collectModifiedPages() const {
    std::vector<LC_CategoryPageInterface*> modifiedPages;
    for (const auto& [id, page] : m_pageMapByPageId) {
        if (page != nullptr && isPageInitialized(id)) {
            if (page->isModified()) {
                modifiedPages.push_back(page);
            }
        }
    }
    return modifiedPages;
}

LC_CategoryBrowserWidget::ValidationResult LC_CategoryBrowserWidget::validatePages(
    const std::vector<LC_CategoryPageInterface*>& pages) {
    ValidationResult result;
    for (auto* page : pages) {
        if (page == nullptr) {
            continue;
        }
        QString errMsg;
        if (!page->validate(errMsg)) {
            selectPage(page->id());
            result.valid = false;
            result.pageId = page->id();
            result.displayName = page->displayName();
            result.errorMessage = errMsg;
            return result;
        }
    }
    return result;
}

LC_CategoryBrowserWidget::ValidationResult LC_CategoryBrowserWidget::validateModifiedPages() {
    return validatePages(collectModifiedPages());
}

bool LC_CategoryBrowserWidget::isScopeDirty(LC_CategoryScopeInterface* scope) const {
    if (scope == nullptr) {
        return false;
    }

    for (const auto& page : m_pages) {
        if (page == nullptr) {
            continue;
        }
        const QString pageId = page->id();
        if (isPageInitialized(pageId)) {
            if (getScopeManagerForPage(pageId) == scope) {
                if (page->isModified()) {
                    return true;
                }
            }
        }
    }
    return false;
}

QWidget* LC_CategoryBrowserWidget::resolvePreviewWidget(LC_CategoryPageInterface* page) const {
    if (page == nullptr) {
        return nullptr;
    }
    QWidget* preview = page->getPreviewWidget();
    if (preview == nullptr && page->acceptsSharedPreview()) {
        LC_CategoryScopeInterface* scope = getScopeManagerForPage(page->id());
        if (scope != nullptr) {
            preview = scope->getSharedPreviewWidget();
        }
    }
    return preview;
}

void LC_CategoryBrowserWidget::updatePageLivePreview(LC_CategoryPageInterface* page) const {
    QWidget* preview = resolvePreviewWidget(page);
    if (preview != nullptr) {
        auto* livePreview = dynamic_cast<LC_LivePreview*>(preview);
        if (livePreview != nullptr) {
            livePreview->updateLivePreview();
        }
        else {
            preview->update();
        }
    }
}

void LC_CategoryBrowserWidget::setTreeVisible(bool visible) {
    if (ui->wContainerLeft != nullptr) {
        ui->wContainerLeft->setVisible(visible);
    }
}

bool LC_CategoryBrowserWidget::isTreeVisible() const {
    if (ui->wContainerLeft != nullptr) {
        return ui->wContainerLeft->isVisible();
    }
    return true;
}

QLineEdit* LC_CategoryBrowserWidget::searchLineEdit() const {
    return ui->leSearch;
}

LC_CategoryFilterModel* LC_CategoryBrowserWidget::filterModel() const {
    return m_filterModel;
}

QString LC_CategoryBrowserWidget::breadcrumbPath(const QString& pageId, bool includeSelf) const {
    const LC_CategoryPageInterface* page = pageById(pageId);
    if (page == nullptr) {
        return QString();
    }

    QStringList segments;
    if (includeSelf) {
        segments.prepend(page->displayName());
    }

    QString currentParentId = page->parentId();
    while (!currentParentId.isEmpty()) {
        const LC_CategoryPageInterface* parentPage = pageById(currentParentId);
        if (parentPage == nullptr) {
            break;
        }
        segments.prepend(parentPage->displayName());
        currentParentId = parentPage->parentId();
    }

    return segments.join(QStringLiteral(" > "));
}

void LC_CategoryBrowserWidget::attachSearchLineEditToLayout(QBoxLayout* targetLayout,
                                                            int insertIndex,
                                                            int stretch) {
    if (ui->leSearch == nullptr || targetLayout == nullptr) {
        return;
    }

    if (QWidget* currentParent = ui->leSearch->parentWidget(); currentParent != nullptr) {
        if (QLayout* currentLayout = currentParent->layout(); currentLayout != nullptr) {
            currentLayout->removeWidget(ui->leSearch);
        }
    }

    if (QWidget* targetParent = targetLayout->parentWidget(); targetParent != nullptr) {
        ui->leSearch->setParent(targetParent);
    }

    if (insertIndex < 0 || insertIndex > targetLayout->count()) {
        targetLayout->addWidget(ui->leSearch, stretch);
    }
    else {
        targetLayout->insertWidget(insertIndex, ui->leSearch, stretch);
    }
    ui->leSearch->show();
}

void LC_CategoryBrowserWidget::restoreSearchLineEditLayout() {
    if (ui->leSearch == nullptr || ui->gridLayout == nullptr || ui->wContainerLeft == nullptr) {
        return;
    }

    if (QWidget* currentParent = ui->leSearch->parentWidget(); currentParent != nullptr) {
        if (QLayout* currentLayout = currentParent->layout(); currentLayout != nullptr) {
            currentLayout->removeWidget(ui->leSearch);
        }
    }

    ui->leSearch->setParent(ui->wContainerLeft);
    ui->gridLayout->addWidget(ui->leSearch, 0, 0);
    ui->leSearch->show();
}

QStringList LC_CategoryBrowserWidget::childPageIds(const QString& parentPageId) const {
    QStringList result;
    if (m_treeModel == nullptr) {
        return result;
    }

    if (parentPageId.isEmpty()) {
        const int rowCount = m_treeModel->rowCount();
        result.reserve(rowCount);
        for (int r = 0; r < rowCount; ++r) {
            const QStandardItem* item = m_treeModel->item(r, 0);
            if (item == nullptr) {
                continue;
            }
            const QString pageId = item->data(Qt::UserRole).toString();
            if (!pageId.isEmpty() && pageId != QStringLiteral("home")) {
                result.append(pageId);
            }
        }
        return result;
    }

    const auto it = m_treeItemMapByPageId.find(parentPageId);
    if (it == m_treeItemMapByPageId.end() || it->second == nullptr) {
        return result;
    }

    const QStandardItem* parentItem = it->second;
    const int rowCount = parentItem->rowCount();
    result.reserve(rowCount);
    for (int r = 0; r < rowCount; ++r) {
        const QStandardItem* childItem = parentItem->child(r, 0);
        if (childItem == nullptr) {
            continue;
        }
        const QString childId = childItem->data(Qt::UserRole).toString();
        if (!childId.isEmpty()) {
            result.append(childId);
        }
    }
    return result;
}

void LC_CategoryBrowserWidget::onCategoriesTreeContextMenuRequested(const QPoint& pos) {
    if (!m_supportsCollapseExpandCategories || ui->tvCategoriesTree == nullptr) {
        return;
    }

    QMenu menu(this);
    const QIcon expandIcon = ui->tbCategoriesExpandAllCategories->icon();
    const QIcon collapseIcon = ui->tbCollapseAllCategories->icon();

    const QModelIndex index = ui->tvCategoriesTree->indexAt(pos);
    const bool hasChildren = index.isValid() && m_filterModel != nullptr && m_filterModel->rowCount(index) > 0;
    if (hasChildren) {
        const QPersistentModelIndex persistentIndex(index);

        QAction* expandChildrenAction = menu.addAction(expandIcon, tr("Expand Children"));
        connect(expandChildrenAction, &QAction::triggered, this, [this, persistentIndex]() {
            if (persistentIndex.isValid()) {
                expandCategoryItemRecursively(persistentIndex);
            }
        });

        QAction* collapseAction = menu.addAction(collapseIcon, tr("Collapse"));
        connect(collapseAction, &QAction::triggered, this, [this, persistentIndex]() {
            if (persistentIndex.isValid()) {
                collapseCategoryItemRecursively(persistentIndex);
            }
        });

        menu.addSeparator();
    }

    QAction* expandAllAction = menu.addAction(expandIcon, tr("Expand All"));
    connect(expandAllAction, &QAction::triggered, this, &LC_CategoryBrowserWidget::expandAllCategoryItems);

    QAction* collapseAllAction = menu.addAction(collapseIcon, tr("Collapse All"));
    connect(collapseAllAction, &QAction::triggered, this, &LC_CategoryBrowserWidget::collapseAllCategoryItems);

    QWidget* viewport = ui->tvCategoriesTree->viewport();
    const QPoint globalPos = (viewport != nullptr) ? viewport->mapToGlobal(pos) : ui->tvCategoriesTree->mapToGlobal(pos);
    menu.exec(globalPos);
}

void LC_CategoryBrowserWidget::expandAllCategoryItems() {
    if (ui->tvCategoriesTree != nullptr) {
        ui->tvCategoriesTree->expandAll();
    }
}

void LC_CategoryBrowserWidget::collapseAllCategoryItems() {
    if (ui->tvCategoriesTree != nullptr) {
        ui->tvCategoriesTree->collapseAll();
    }
}

void LC_CategoryBrowserWidget::expandCategoryItemRecursively(const QModelIndex& index) {
    if (!index.isValid() || ui->tvCategoriesTree == nullptr) {
        return;
    }
    ui->tvCategoriesTree->expandRecursively(index);
}

void LC_CategoryBrowserWidget::collapseCategoryItemRecursively(const QModelIndex& index) {
    if (!index.isValid() || m_filterModel == nullptr || ui->tvCategoriesTree == nullptr) {
        return;
    }

    const int rowCount = m_filterModel->rowCount(index);
    for (int r = 0; r < rowCount; ++r) {
        const QModelIndex childIndex = m_filterModel->index(r, 0, index);
        if (childIndex.isValid()) {
            collapseCategoryItemRecursively(childIndex);
        }
    }
    ui->tvCategoriesTree->collapse(index);
}
