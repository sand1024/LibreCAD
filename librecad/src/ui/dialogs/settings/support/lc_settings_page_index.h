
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

#ifndef LC_INDEX_SETTINGS_PAGE_H
#define LC_INDEX_SETTINGS_PAGE_H

#include "lc_category_page_index.h"
#include "lc_settings_page_interface.h"

class LC_SettingsPageIndex : public LC_CategoryPageIndex, public LC_SettingsPageInterface {
    Q_OBJECT
public:
    LC_SettingsPageIndex(const QString& displayName,
                         const QString& description,
                         QWidget* parentWidget = nullptr);
    ~LC_SettingsPageIndex() override = default;

    QWidget* getEditingWidget() override { return LC_CategoryPageIndex::contentWidget(); }
    QWidget* contentWidget() override { return LC_CategoryPageIndex::contentWidget(); }

    void loadSettings() override {}
    bool saveSettings() override { return true; }
    void resetDefaults() override {}

    bool requiresRestart() const override { return false; }
    void setRestartRequired(bool required) override { Q_UNUSED(required); }
};

#endif
