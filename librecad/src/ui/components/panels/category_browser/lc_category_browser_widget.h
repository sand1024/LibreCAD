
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

#ifndef LC_CATEGORY_BROWSER_WIDGET_H
#define LC_CATEGORY_BROWSER_WIDGET_H

#include <QMap>
#include <QModelIndex>
#include <QScrollArea>
#include <QSet>
#include <QShortcut>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QStringList>
#include <QVariant>
#include <QWidget>
#include <functional>
#include <map>
#include <memory>
#include <vector>

#include "lc_category_filter_model.h"
#include "lc_category_page_interface.h"
#include "lc_category_scope_interface.h"

class QLineEdit;
class LC_SettingsGroupBase;
class QBoxLayout;
class QPoint;

namespace Ui {
    class LC_CategoryBrowserWidget;
}

class LC_CategoryBrowserWidget : public QWidget {
    Q_OBJECT
public:
    struct ValidationResult {
        bool valid = true;
        QString pageId;
        QString displayName;
        QString errorMessage;
    };

    explicit LC_CategoryBrowserWidget(QWidget* parent = nullptr);
    ~LC_CategoryBrowserWidget() override;

    // --- Registration & Initialization ---
    void registerPage(std::unique_ptr<LC_CategoryPageInterface> pageRef);
    void registerScopeManager(const QString& groupPathId, std::unique_ptr<LC_CategoryScopeInterface> scope);
    void finalizeInitialization();
    void rebuildSearchIndex();
    void refreshSearchFilter();

    // --- Navigation & Lookup ---
    bool selectPage(const QString& pageId);
    void requestInitialPage(const QString& pageId, const QVariant& param = QVariant());
    QList<QPair<QString, QString>> gatherChildLinks(const QString& parentPageId) const;
    QStringList childPageIds(const QString& parentPageId) const;

    LC_CategoryPageInterface* activePage() const { return m_activePage; }
    LC_CategoryPageInterface* pageById(const QString& pageId) const;
    bool isPageInitialized(const QString& pageId) const;
    bool isPageInitialized(const LC_CategoryPageInterface* page) const;

    LC_CategoryScopeInterface* getScopeManager(const QString& groupPathId) const;
    LC_CategoryScopeInterface* getScopeManagerForPage(const QString& pageId) const;

    void forEachScopeManager(const std::function<void(LC_CategoryScopeInterface*)>& callback) const;
    void forEachPage(const std::function<void(LC_CategoryPageInterface*)>& callback) const;

    // --- Shared Top Bar & Auxiliary Slots ---
    void setSharedTopBarWidget(QWidget* topBar, bool showOnlyWithScope = true);
    void setTopBarVisible(bool visible);
    void setGatedFallbackAction(std::function<void(LC_CategoryScopeInterface*)> fallback);

    // --- Configuration ---
    void setSupportsCollapseExpandCategories(bool supports);
    bool supportsCollapseExpandCategories() const { return m_supportsCollapseExpandCategories; }

    void setTreeVisible(bool visible);
    bool isTreeVisible() const;
    QLineEdit* searchLineEdit() const;

    void setExpandAllCategories(bool expandAll) { m_expandAllCategories = expandAll; }
    bool expandAllCategories() const { return m_expandAllCategories; }

    void setReadOnly(bool readOnly);
    bool isReadOnly() const { return m_readOnly; }

    void setFindShortcutContext(Qt::ShortcutContext context);
    void setNavigationShortcutContext(Qt::ShortcutContext context);
    void setSearchPlaceholder(const QString& placeholder, const QString& toolTipBase = QString());

    LC_CategoryFilterModel* filterModel() const;
    bool matchesSearchIndex(const QString& pageId, const QString& filterText) const;
    QString breadcrumbPath(const QString& pageId, bool includeSelf = false) const;
    void attachSearchLineEditToLayout(QBoxLayout* targetLayout, int insertIndex = -1, int stretch = 0);
    void restoreSearchLineEditLayout();

    // --- Validation, Preview & State ---
    std::vector<LC_CategoryPageInterface*> collectModifiedPages() const;
    ValidationResult validatePages(const std::vector<LC_CategoryPageInterface*>& pages);
    ValidationResult validateModifiedPages();
    bool isScopeDirty(LC_CategoryScopeInterface* scope) const;

    QWidget* resolvePreviewWidget(LC_CategoryPageInterface* page) const;
    void updatePageLivePreview(LC_CategoryPageInterface* page) const;
    void updateGatingState();

    LC_CategoryPageInterface::LC_CategoryShowAction handleParentShown();
    void saveState(LC_SettingsGroupBase& group, bool savePositions) const;
    void loadState(LC_SettingsGroupBase& group, bool loadPosition);

signals:
    void categoryChanged(const QString& pageId);
    void categoryClicked(const QString& pageId);
    void pageInitialized(LC_CategoryPageInterface* page);
    void scopeChanged(LC_CategoryScopeInterface* scope);
    void searchFilterApplied(const QString& text);
    void searchShortcutActivated();

protected:
    void hideEvent(QHideEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onSearchTextChanged(const QString& text);
    void onSearchReturnPressed();
    void onCategorySelected(const QModelIndex& index);
    void setEmbeddedPreviewVisible(bool visible);
    void onNavigateBack();
    void onNavigateForward();
    void onCategoriesTreeContextMenuRequested(const QPoint& pos);

private:
    QModelIndex findFirstVisibleIndex(const QModelIndex& parent = QModelIndex()) const;
    void buildCategoryTree();
    QStandardItem* createTreeItem(const LC_CategoryPageInterface* page) const;
    void sortItemsByWeight(std::vector<QStandardItem*>& items) const;
    void sortChildrenByWeight(QStandardItem* parentItem) const;

    void expandAllCategoryItems();
    void collapseAllCategoryItems();
    void expandCategoryItemRecursively(const QModelIndex& index);
    void collapseCategoryItemRecursively(const QModelIndex& index);

    void switchPageContent(LC_CategoryPageInterface* page, const QModelIndex& index);
    void mountContainerWidget(QWidget* container, QWidget* targetWidget, bool updateVisibility);
    void updateTopBarSection(LC_CategoryPageInterface* page, LC_CategoryScopeInterface* scope);
    void updateHeaderSection(LC_CategoryPageInterface* page, LC_CategoryScopeInterface* scope);
    void updateBottomSection(LC_CategoryPageInterface* page, LC_CategoryScopeInterface* scope, QWidget*& outTargetBottom);
    void updatePreviewSection(LC_CategoryPageInterface* page, LC_CategoryPageInterface* previousPage, QWidget* targetBottom);
    void recordNavigationHistory(const QString& pageId);
    void updateBreadcrumbs(const QModelIndex& index);
    void highlightPageContent(LC_CategoryPageInterface* page, const QString& filterText) const;
    void updateHistoryButtons() const;
    void navigateToHistoryIndex(int index);
    void restoreTreeExpandedState() const;
    void updateSearchToolTip(const QString& toolTipBase);
    void setupNavigationShortcuts();
    QShortcut* createNavigationShortcut(const QList<QKeySequence>& keys, QToolButton* targetButton);

    std::unique_ptr<Ui::LC_CategoryBrowserWidget> ui;

    QStandardItemModel* m_treeModel = nullptr;
    LC_CategoryFilterModel* m_filterModel = nullptr;
    QShortcut* m_findShortcut = nullptr;
    QShortcut* m_backShortcut = nullptr;
    QShortcut* m_forwardShortcut = nullptr;

    std::map<QString, QWidget*> m_pageStackedWidgets;
    std::map<QString, QScrollArea*> m_pageScrollAreas;

    std::vector<std::unique_ptr<LC_CategoryPageInterface>> m_pages;
    std::map<QString, LC_CategoryPageInterface*> m_pageMapByPageId;
    std::map<QString, QStandardItem*> m_treeItemMapByPageId;
    QMap<QString, QStringList> m_searchIndex;

    std::map<QString, std::unique_ptr<LC_CategoryScopeInterface>> m_scopes;

    std::vector<QString> m_history;
    int m_historyIndex = -1;
    bool m_isNavigatingHistory = false;
    bool m_expandAllCategories = false;
    bool m_supportsCollapseExpandCategories = true;
    bool m_readOnly = false;
    bool m_isSwitchingCategory = false;

    QSet<QString> m_initializedPages;
    LC_CategoryPageInterface* m_activePage = nullptr;
    LC_CategoryScopeInterface* m_activeScope = nullptr;

    QWidget* m_sharedTopBarWidget = nullptr;
    bool m_showSharedTopBarOnlyWithScope = true;
    std::function<void(LC_CategoryScopeInterface*)> m_gatedFallbackAction;

    mutable int m_savedPreviewWidth = 250;
    QString m_pendingPageIdToOpen;
    QVariant m_pendingPageActionParam;
};

#endif
