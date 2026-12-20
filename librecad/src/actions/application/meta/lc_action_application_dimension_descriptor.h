/*
 * ********************************************************************************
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
 * ********************************************************************************
 */

#ifndef LC_ACTION_APPLICATION_DIMENSION_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_DIMENSION_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QAction>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_settings_manager_drawing.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationDimMeasuredValueCopy {
    inline constexpr auto NAME = "DimMeasuredValueCopy";
    inline constexpr auto GROUP = LC_GroupNames::DIMENSION;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Copy Measured Value", NAME), ICON, actions::tr("Copies measured dimension value (raw) to clipboard"));
        d->capabilities(ActionShortcutNonEditable | ActionProhibitedInMainMenu | ActionExcludedFromRecentMenu | ActionProhibitedInToolbar);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotCopyDimMeasuredValue(); });
        return d;
    }
}

namespace ActionApplicationDimMeasuredValueCopyFormatted {
    inline constexpr auto NAME = "DimMeasuredValueCopyFormatted";
    inline constexpr auto GROUP = LC_GroupNames::DIMENSION;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Copy Formatted Measured Value", NAME), ICON, actions::tr("Copies formatted measured dimension value (raw) to clipboard"));
        d->capabilities(ActionShortcutNonEditable | ActionProhibitedInMainMenu | ActionExcludedFromRecentMenu | ActionProhibitedInToolbar);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotCopyDimMeasuredValueFormatted(); });
        return d;
    }
}

namespace ActionApplicationDimModify {
    inline constexpr auto NAME = "DimModify";
    inline constexpr auto TYPE = RS2::ActionDimModify;
    inline constexpr auto GROUP = LC_GroupNames::DIMENSION;
    inline constexpr auto ICON = ":/icons/dim_modify_style.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Modify Style", NAME), ICON, actions::tr("Modifies existing dimension style variables."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        return d;
    }
}

namespace ActionApplicationDimStyles {
    inline constexpr auto NAME = "DimStyles";
    inline constexpr auto GROUP = LC_GroupNames::DIMENSION;
    inline constexpr auto ICON = ":/icons/dim_style_manager.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Dimension Styles", NAME), ICON, actions::tr("Opens dimension formatting and styles configuration editor."));
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->changeDrawingOptions(LC_SettingsPagesDrawing::PAGE_DIMENSIONS); });

        // the dialog is not a tool that becomes current in the view; the status bar keeps
        // showing the tool that was running before
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            action->setProperty("_SetAsCurrentActionInView", false);
        });
        return d;
    }
}


#endif
