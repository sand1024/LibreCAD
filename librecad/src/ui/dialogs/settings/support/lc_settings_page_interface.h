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

#ifndef LC_SETTINGS_PAGE_INTERFACE_H
#define LC_SETTINGS_PAGE_INTERFACE_H

#include "lc_category_page_interface.h"
#include "lc_dialog.h"
#include "lc_settings_types.h"

class LC_PresetManagerInterface;

class LC_SettingsPageInterface : public virtual LC_CategoryPageInterface {
public:
    using LC_PageDialogAction = LC_CategoryShowAction;

    ~LC_SettingsPageInterface() override = default;

    // --- Settings Editing Widget Bridge ---
    virtual QWidget* getEditingWidget() = 0;
    QWidget* contentWidget() override { return getEditingWidget(); }

    // --- Settings Lifecycle ---
    void onFirstActivated() override {
        loadSettings();
    }

    virtual void onDialogShown() {}
    virtual LC_PageDialogAction onDialogShown([[maybe_unused]] const QVariant& actionParam) {
        onDialogShown();
        return LC_PageDialogAction::KeepOpen;
    }

    LC_CategoryShowAction onContainerShown(const QVariant& actionParam) override {
        return onDialogShown(actionParam);
    }

    // --- Settings Persistence & Validation ---
    virtual void loadSettings() = 0;
    virtual bool saveSettings() = 0;
    virtual void resetDefaults() = 0;

    virtual bool requiresRestart() const = 0;
    virtual void setRestartRequired(bool required) = 0;

    virtual void bindToPresetManager([[maybe_unused]] LC_PresetManagerInterface* manager) {}

    virtual void loadDialogData(LC_SettingsGroupDialog& group, bool loadPosition) {
        loadState(group, loadPosition);
    }

    virtual void saveDialogData(LC_SettingsGroupDialog& group, bool savePositions) const {
        saveState(group, savePositions);
    }
};

#endif
