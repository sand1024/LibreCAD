/*******************************************************************************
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

#include "lc_settings_dialog.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QSet>
#include <QTimer>

#include "lc_abstract_preset_manager.h"
#include "lc_preset_management_bar.h"
#include "lc_settings_page_base.h"
#include "rs_settings.h"
#include "ui_lc_settings_dialog.h"

LC_SettingsDialog::LC_SettingsDialog(QWidget* parent, const QString& dialogId, bool supportsCollapseExpandCategories)
    : LC_Dialog(parent, "Settings." + dialogId)
    , ui(std::make_unique<Ui::LC_SettingsDialog>())
    , m_dialogId(dialogId) {
    ui->setupUi(this);

    m_presetBar = new LC_PresetManagementBar(this);
    m_presetBar->setVisible(false);

    ui->browserWidget->setSupportsCollapseExpandCategories(supportsCollapseExpandCategories);
    ui->browserWidget->setFindShortcutContext(Qt::WindowShortcut);
    ui->browserWidget->setSearchPlaceholder(tr("Search settings..."), tr("Search settings... (%1)"));
    ui->browserWidget->setSharedTopBarWidget(m_presetBar, true);

    ui->browserWidget->setGatedFallbackAction([this](LC_CategoryScopeInterface* scope) {
        LC_PresetManagerInterface* manager = findPresetManager(scope);
        if (manager != nullptr && manager->isReadOnlyDefault() && m_presetBar != nullptr) {
            if (m_presetBar->savePresetAs()) {
                if (auto* page = activePage(); page != nullptr) {
                    page->loadSettings();
                }
            }
        }
    });

    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &LC_SettingsDialog::accept);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &LC_Dialog::reject);

    connect(m_presetBar, &LC_PresetManagementBar::presetSelected, this, &LC_SettingsDialog::onPresetSelected);
    connect(m_presetBar, &LC_PresetManagementBar::dirtyStateChanged, this, [this](bool) {
        if (!m_closing) {
            updateGatingState();
        }
    });

    connect(ui->browserWidget, &LC_CategoryBrowserWidget::categoryChanged,
            this, &LC_SettingsDialog::categoryChanged);
    connect(ui->browserWidget, &LC_CategoryBrowserWidget::scopeChanged,
            this, &LC_SettingsDialog::onScopeChanged);
}

LC_SettingsDialog::~LC_SettingsDialog() = default;

LC_CategoryBrowserWidget* LC_SettingsDialog::browserWidget() const {
    return ui->browserWidget;
}

void LC_SettingsDialog::showEvent(QShowEvent* event) {
    LC_Dialog::showEvent(event);
    QApplication::restoreOverrideCursor();

    const auto action = ui->browserWidget->handleParentShown();
    if (action == LC_CategoryPageInterface::LC_CategoryShowAction::CloseAccept) {
        QTimer::singleShot(0, this, [this]() {
            accept();
        });
    }
    else if (action == LC_CategoryPageInterface::LC_CategoryShowAction::CloseReject) {
        QTimer::singleShot(0, this, [this]() {
            reject();
        });
    }
}

void LC_SettingsDialog::registerPage(std::unique_ptr<LC_SettingsPageInterface> pageRef) {
    if (pageRef == nullptr) {
        return;
    }

    LC_SettingsPageInterface* page = pageRef.get();
    const QString pageId = page->id();
    m_settingsPages.push_back(page);
    m_settingsPageMap[pageId] = page;

    if (const auto* basePage = dynamic_cast<LC_SettingsPageBase*>(page); basePage != nullptr) {
        connect(basePage, &LC_SettingsPageBase::livePreviewRequested, this, [this, page]() {
            LC_PresetManagerInterface* manager = getPresetManagerForPage(page->id());
            if (manager != nullptr) {
                const bool isDirty = isPresetManagerScopeDirty(manager);
                m_presetBar->setDirty(isDirty);

                if (isDirty) {
                    if (auto* abstractMgr = dynamic_cast<LC_AbstractPresetManager*>(manager); abstractMgr != nullptr) {
                        abstractMgr->notifyWorkingConfigChanged();
                    }
                }
            }

            if (ui->browserWidget->activePage() == page) {
                doUpdatePageLivePreview(page);
            }

            updateGatingState();
            emit livePreviewRequested(page->id());
        });

        if (basePage->allowsDirectAccept()) {
            connect(basePage, &LC_SettingsPageBase::directAcceptRequested,
                    this, &LC_SettingsDialog::onDirectAcceptRequested);
        }
    }

    ui->browserWidget->registerPage(std::move(pageRef));
}

void LC_SettingsDialog::registerPresetManager(const QString& groupPathId, std::unique_ptr<LC_PresetManagerInterface> manager) {
    if (manager == nullptr) {
        return;
    }

    LC_PresetManagerInterface* rawPtr = manager.get();
    m_presetManagers[groupPathId] = rawPtr;
    m_scopeToPresetManager[static_cast<LC_CategoryScopeInterface*>(rawPtr)] = rawPtr;

    rawPtr->setResetCallback([this, rawPtr]() {
        for (auto* page : m_settingsPages) {
            if (page != nullptr && isPageInitialized(page->id()) && getPresetManagerForPage(page->id()) == rawPtr) {
                page->loadSettings();
            }
        }
        doUpdatePageLivePreview(activePage());
        RS_Settings::instance()->emitOptionsChanged();
    });

    rawPtr->setSaveCommitCallback([this, rawPtr]() {
        for (auto* page : m_settingsPages) {
            if (page != nullptr && isPageInitialized(page->id()) && getPresetManagerForPage(page->id()) == rawPtr) {
                page->saveSettings();
            }
        }
        RS_Settings::instance()->emitOptionsChanged();
    });

    ui->browserWidget->registerScopeManager(groupPathId, std::move(manager));
}

QList<QPair<QString, QString>> LC_SettingsDialog::gatherChildLinks(const QString& parentPageId) const {
    return ui->browserWidget->gatherChildLinks(parentPageId);
}

LC_PresetManagerInterface* LC_SettingsDialog::findPresetManager(LC_CategoryScopeInterface* scope) const {
    if (scope == nullptr) {
        return nullptr;
    }
    const auto it = m_scopeToPresetManager.find(scope);
    if (it != m_scopeToPresetManager.end()) {
        return it->second;
    }
    return dynamic_cast<LC_PresetManagerInterface*>(scope);
}

LC_PresetManagerInterface* LC_SettingsDialog::getPresetManagerForPage(const QString& pageId) const {
    return findPresetManager(ui->browserWidget->getScopeManagerForPage(pageId));
}

LC_PresetManagerInterface* LC_SettingsDialog::getPresetManager(const QString& groupPathId) const {
    const auto it = m_presetManagers.find(groupPathId);
    if (it != m_presetManagers.end()) {
        return it->second;
    }
    return nullptr;
}

void LC_SettingsDialog::finalizeInitialization() {
    ui->browserWidget->finalizeInitialization();

    for (const auto& [id, page] : m_settingsPageMap) {
        if (page != nullptr) {
            if (auto* manager = getPresetManagerForPage(id); manager != nullptr) {
                page->bindToPresetManager(manager);
            }
        }
    }
}

void LC_SettingsDialog::requestInitialPage(const QString& pageId, const QVariant& param) {
    ui->browserWidget->requestInitialPage(pageId, param);
}

bool LC_SettingsDialog::selectPage(const QString& pageId) {
    return ui->browserWidget->selectPage(pageId);
}

LC_SettingsPageInterface* LC_SettingsDialog::activePage() const {
    auto* page = ui->browserWidget->activePage();
    if (page == nullptr) {
        return nullptr;
    }
    const auto it = m_settingsPageMap.find(page->id());
    if (it != m_settingsPageMap.end()) {
        return it->second;
    }
    return dynamic_cast<LC_SettingsPageInterface*>(page);
}

void LC_SettingsDialog::setExpandAllCategories(bool expandAll) {
    ui->browserWidget->setExpandAllCategories(expandAll);
}

bool LC_SettingsDialog::expandAllCategories() const {
    return ui->browserWidget->expandAllCategories();
}

bool LC_SettingsDialog::isPageInitialized(const QString& pageId) const {
    return ui->browserWidget->isPageInitialized(pageId);
}

bool LC_SettingsDialog::isPageInitialized(LC_SettingsPageInterface* page) const {
    return ui->browserWidget->isPageInitialized(page);
}

void LC_SettingsDialog::onScopeChanged(LC_CategoryScopeInterface* scope) {
    LC_PresetManagerInterface* manager = findPresetManager(scope);
    if (manager == nullptr) {
        return;
    }

    if (manager != m_currentBoundPresetManager) {
        m_currentBoundPresetManager = manager;
        m_presetBar->bindToManager(manager);
    }

    const bool isDirty = isPresetManagerScopeDirty(manager);
    m_presetBar->setDirty(isDirty);
}

void LC_SettingsDialog::updateGatingState() {
    ui->browserWidget->updateGatingState();
}

void LC_SettingsDialog::onDirectAcceptRequested(bool saveModifiedPages, int customResultCode) {
    acceptInternal(true, saveModifiedPages, customResultCode);
}

void LC_SettingsDialog::accept() {
    acceptInternal(false, true, 0);
}

void LC_SettingsDialog::acceptInternal(bool skipValidation, bool saveModifiedPages, int customResultCode) {
    if (auto* focusWidget = QApplication::focusWidget(); focusWidget != nullptr) {
        focusWidget->clearFocus();
    }

    const std::vector<LC_CategoryPageInterface*> modifiedCategoryPages = ui->browserWidget->collectModifiedPages();

    if (!skipValidation) {
        const auto validation = ui->browserWidget->validatePages(modifiedCategoryPages);
        if (!validation.valid) {
            QMessageBox::critical(this, tr("Invalid Input"),
                                  tr("Error in '%1':\n%2").arg(validation.displayName, validation.errorMessage));
            return;
        }
    }

    QSet<LC_PresetManagerInterface*> visitedManagers;
    for (const auto& [id, page] : m_settingsPageMap) {
        if (isPageInitialized(id)) {
            if (auto* manager = getPresetManagerForPage(id); manager != nullptr) {
                if (!visitedManagers.contains(manager)) {
                    visitedManagers.insert(manager);

                    if (isPresetManagerScopeDirty(manager)) {
                        if (auto* abstractMgr = dynamic_cast<LC_AbstractPresetManager*>(manager); abstractMgr != nullptr) {
                            abstractMgr->notifyWorkingConfigChanged();
                        }
                    }

                    if (!manager->onDialogAccept(this)) {
                        return;
                    }
                }
            }
        }
    }

    bool restartNeeded = false;
    if (saveModifiedPages) {
        for (auto* catPage : modifiedCategoryPages) {
            if (catPage == nullptr) {
                continue;
            }
            const auto it = m_settingsPageMap.find(catPage->id());
            if (it != m_settingsPageMap.end() && it->second != nullptr) {
                LC_SettingsPageInterface* page = it->second;
                if (page->saveSettings()) {
                    if (page->requiresRestart()) {
                        restartNeeded = true;
                    }
                }
            }
        }

        if (restartNeeded) {
            QMessageBox::warning(this, tr("Preferences"), tr("Please restart the application to apply all changes."));
            emit restartRequired();
        }
    }

    m_wasDirectlyAccepted = skipValidation;
    m_saveModifiedPages = saveModifiedPages;
    m_customResultCode = customResultCode;

    LC_Dialog::accept();
}

bool LC_SettingsDialog::confirmAndRollbackPresets() {
    QSet<LC_PresetManagerInterface*> visitedManagers;
    for (const auto& [id, page] : m_settingsPageMap) {
        if (isPageInitialized(id)) {
            if (auto* manager = getPresetManagerForPage(id); manager != nullptr) {
                if (!visitedManagers.contains(manager)) {
                    visitedManagers.insert(manager);
                    if (!manager->onDialogReject(this)) {
                        return false;
                    }
                }
            }
        }
    }

    for (const auto& [key, mgr] : m_presetManagers) {
        if (mgr != nullptr) {
            mgr->rollbackState();
        }
    }
    return true;
}

void LC_SettingsDialog::reject() {
    m_closing = true;
    if (!confirmAndRollbackPresets()) {
        return;
    }
    LC_Dialog::reject();
}

void LC_SettingsDialog::closeEvent(QCloseEvent* event) {
    m_closing = true;
    if (!confirmAndRollbackPresets()) {
        event->ignore();
        return;
    }
    event->accept();
    LC_Dialog::reject();
}

void LC_SettingsDialog::saveInnerDialogData(LC_SettingsGroupDialog& group, bool savePositions) const {
    ui->browserWidget->saveState(group, savePositions);
}

void LC_SettingsDialog::loadInnerDialogData(LC_SettingsGroupDialog& group, bool loadPosition) {
    ui->browserWidget->loadState(group, loadPosition);
}

#define DEBUT_GATING_

void LC_SettingsDialog::onPresetSelected(const QString& key) {
    LC_SettingsPageInterface* currentPage = activePage();
    if (currentPage == nullptr) {
        return;
    }

    LC_PresetManagerInterface* manager = getPresetManagerForPage(currentPage->id());
    if (manager == nullptr) {
        return;
    }

    if (manager->getActivePresetKey() == key) {
        for (auto* page : m_settingsPages) {
            if (page != nullptr && isPageInitialized(page->id())) {
                page->loadSettings();
            }
        }
        doUpdatePageLivePreview(currentPage);
        m_presetBar->setDirty(false);
        updateGatingState();
        return;
    }

    const bool hasUnsavedChanges = isPresetManagerScopeDirty(manager) || manager->isPresetModified();
    if (hasUnsavedChanges) {
        const auto result = QMessageBox::question(this, tr("Unsaved Changes"),
                                                  tr("There are unsaved modifications. "
                                                     "Switching will discard these changes.\n\n"
                                                     "Do you want to proceed?"),
                                                  QMessageBox::Yes | QMessageBox::No);

        if (result == QMessageBox::No) {
            m_presetBar->setCurrentPresetKey(manager->getActivePresetKey());
            return;
        }
    }

    if (manager->loadPreset(key)) {
        for (auto* page : m_settingsPages) {
            if (page != nullptr && isPageInitialized(page->id())) {
                page->loadSettings();
            }
        }
        doUpdatePageLivePreview(currentPage);

#ifdef DEBUG_GATING
        LC_ERR << "[PRESET_SELECTED] key:" << key
               << "| isReadOnlyDefault:" << manager->isReadOnlyDefault()
               << "| isReadOnly:" << manager->isReadOnly()
               << "| isGated:" << manager->isGated()
               << "| presetBar enabled:" << (m_presetBar != nullptr ? m_presetBar->isEnabled() : false);
#endif

        m_presetBar->setDirty(false);
        updateGatingState();
    }
}

bool LC_SettingsDialog::isPresetManagerScopeDirty(LC_PresetManagerInterface* manager) const {
    return ui->browserWidget->isScopeDirty(manager);
}

void LC_SettingsDialog::forEachPresetManager(const std::function<void(LC_PresetManagerInterface*)>& callback) const {
    if (callback == nullptr) {
        return;
    }
    for (const auto& [key, mgr] : m_presetManagers) {
        if (mgr != nullptr) {
            callback(mgr);
        }
    }
}

void LC_SettingsDialog::forEachPage(const std::function<void(LC_SettingsPageInterface*)>& callback) const {
    if (callback == nullptr) {
        return;
    }
    for (auto* page : m_settingsPages) {
        if (page != nullptr) {
            callback(page);
        }
    }
}

QWidget* LC_SettingsDialog::resolvePreviewWidget(LC_SettingsPageInterface* page) const {
    return ui->browserWidget->resolvePreviewWidget(page);
}

void LC_SettingsDialog::doUpdatePageLivePreview(LC_SettingsPageInterface* page) const {
    ui->browserWidget->updatePageLivePreview(page);
}
