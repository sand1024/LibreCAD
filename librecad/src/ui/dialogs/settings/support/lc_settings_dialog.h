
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

#ifndef LC_SETTINGS_DIALOG_H
#define LC_SETTINGS_DIALOG_H

#include <QVariant>
#include <functional>
#include <map>
#include <memory>
#include <vector>

#include "lc_category_browser_widget.h"
#include "lc_dialog.h"
#include "lc_preset_manager_interface.h"
#include "lc_settings_page_interface.h"

class LC_PresetManagementBar;

namespace Ui {
    class LC_SettingsDialog;
}

class LC_SettingsDialog : public LC_Dialog {
    Q_OBJECT
public:
    explicit LC_SettingsDialog(QWidget* parent, const QString& dialogId, bool supportsCollapseExpandCategories = true);
    ~LC_SettingsDialog() override;

    void registerPage(std::unique_ptr<LC_SettingsPageInterface> pageRef);
    void registerPresetManager(const QString& groupPathId, std::unique_ptr<LC_PresetManagerInterface> manager);
    bool selectPage(const QString& pageId);
    void finalizeInitialization();
    QList<QPair<QString, QString>> gatherChildLinks(const QString& parentPageId) const;
    LC_PresetManagerInterface* getPresetManager(const QString& groupPathId) const;
    LC_PresetManagerInterface* getPresetManagerForPage(const QString& pageId) const;
    void forEachPresetManager(const std::function<void(LC_PresetManagerInterface*)>& callback) const;
    void forEachPage(const std::function<void(LC_SettingsPageInterface*)>& callback) const;
    QWidget* resolvePreviewWidget(LC_SettingsPageInterface* page) const;
    LC_CategoryBrowserWidget* browserWidget() const;

    void accept() override;
    void reject() override;

    LC_SettingsPageInterface* activePage() const;
    void setExpandAllCategories(bool expandAll);
    bool expandAllCategories() const;

    bool wasDirectlyAccepted() const {
        return m_wasDirectlyAccepted;
    }

    int customExitCode() const {
        return m_customResultCode;
    }

    bool shouldCommitTransaction() const {
        return (!m_wasDirectlyAccepted || m_saveModifiedPages);
    }

    void requestInitialPage(const QString& pageId, const QVariant& param = QVariant());

signals:
    void restartRequired();
    void categoryChanged(const QString& pageId);
    void livePreviewRequested(const QString& pageId);

protected:
    void closeEvent(QCloseEvent* event) override;
    void saveInnerDialogData(LC_SettingsGroupDialog& group, bool savePositions) const override;
    void loadInnerDialogData(LC_SettingsGroupDialog& group, bool savePositions) override;
    void onPresetSelected(const QString& key);
    void doUpdatePageLivePreview(LC_SettingsPageInterface* page) const;
    void updateGatingState();
    void showEvent(QShowEvent* event) override;

    bool isPageInitialized(const QString& pageId) const;
    bool isPageInitialized(LC_SettingsPageInterface* page) const;

private slots:
    void onScopeChanged(LC_CategoryScopeInterface* scope);
    void onDirectAcceptRequested(bool saveModifiedPages, int customResultCode);

private:
    void acceptInternal(bool skipValidation, bool saveModifiedPages, int customResultCode);
    bool confirmAndRollbackPresets();
    bool isPresetManagerScopeDirty(LC_PresetManagerInterface* manager) const;
    LC_PresetManagerInterface* findPresetManager(LC_CategoryScopeInterface* scope) const;

    std::unique_ptr<Ui::LC_SettingsDialog> ui;
    LC_PresetManagementBar* m_presetBar = nullptr;

    // Non-owning typed caches (lifetimes owned by ui->browserWidget)
    std::vector<LC_SettingsPageInterface*> m_settingsPages;
    std::map<QString, LC_SettingsPageInterface*> m_settingsPageMap;
    std::map<QString, LC_PresetManagerInterface*> m_presetManagers;
    std::map<LC_CategoryScopeInterface*, LC_PresetManagerInterface*> m_scopeToPresetManager;

    QString m_dialogId;
    bool m_wasDirectlyAccepted = false;
    bool m_saveModifiedPages = true;
    int m_customResultCode = 0;
    bool m_closing = false;

    LC_PresetManagerInterface* m_currentBoundPresetManager = nullptr;
};

#endif
