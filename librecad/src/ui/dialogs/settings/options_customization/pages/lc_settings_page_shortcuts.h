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

#ifndef LC_SETTINGS_PAGE_SHORTCUTS_H
#define LC_SETTINGS_PAGE_SHORTCUTS_H

#include <memory>
#include "lc_settings_page_base.h"

class LC_ShortcutInfo;

namespace Ui {
class LC_SettingsPageShortcuts;
}

class LC_ActionGroupManager;
class LC_ShortcutsTreeModel;
class LC_ShortcutTreeItem;
class LC_PresetManagerShortcuts;
class LC_ShortcutSearchPopup;

class LC_SettingsPageShortcuts : public LC_SettingsPageBase {
    Q_OBJECT
public:
    explicit LC_SettingsPageShortcuts(LC_ActionGroupManager* groupManager, QObject* parent = nullptr);
    ~LC_SettingsPageShortcuts() override;
    void loadSettings() override;
    bool saveSettings() override;
    bool isModified() const override;
    bool validate(QString& outErrorMessage) override;
    bool acceptsSharedPreview() override { return false; }
    void autoIndexLabels() override;
    void highlightSearchPattern(const QString& pattern) override;
    void clearSearchHighlight() override;
    void bindToPresetManager(LC_PresetManagerInterface* manager) override;
    bool requiresScrollArea() const override {return false;}
    LC_PageDialogAction onDialogShown(const QVariant& actionParam) override;
protected:
    void setupUi() override;
    void setupBehavior() override;
    void setReadOnly(bool readOnly) override;
private slots:
    void onFilteringMaskChanged();
    void onShortcutFilterChanged(const QKeySequence& sequence);
    void onTreeSelectionChanged();
    void onTreeContextMenuRequested(const QPoint& pos);
    void onKeySequenceRecorded(const QKeySequence& key);
    void onRecordToggled(bool recording);
    void onResetItemClicked();
    void onClearItemClicked();
    void onResetAllClicked();
    void tryToSelectAction(QString val) const;
    void onShowConflictsRequested();
    void onClearConflictsFilterRequested();
    void onControlChanged();
    void onExportCheatsheetClicked();
private:
    void rebuildTree(bool restoreSelection);
    void selectItem(LC_ShortcutTreeItem* item, int row, int parentRow);
    bool validateCollisions();

    std::unique_ptr<Ui::LC_SettingsPageShortcuts> ui;
    LC_ActionGroupManager* m_actionGroupManager = nullptr;
    LC_ShortcutsTreeModel* m_mappingTreeModel = nullptr;
    LC_PresetManagerShortcuts* m_presetManager = nullptr;
    LC_ShortcutSearchPopup* m_searchPopup = nullptr;

    LC_ShortcutTreeItem* m_currentItem = nullptr;
    QKeySequence m_editingKeySequence;
    int m_selectedRow = -1;
    int m_selectedParentRow = -1;
    bool m_isReadOnly{false};
};

#endif // LC_SETTINGS_PAGE_SHORTCUTS_H
