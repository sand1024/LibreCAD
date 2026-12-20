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

#ifndef LC_ACTION_APPLICATION_WORKSPACES_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_WORKSPACES_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationInvokeMenuCreator {
    inline constexpr auto NAME = "InvokeMenuCreator";
    inline constexpr auto GROUP = LC_GroupNames::WORKSPACES;
    inline constexpr auto ICON = ":/icons/create_menu.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Custom Menu Creator", NAME), ICON, actions::tr("Opens custom context menu editor dialog."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->invokeMenuCreator(); });
        return d;
    }
}

namespace ActionApplicationInvokeToolbarCreator {
    inline constexpr auto NAME = "InvokeToolbarCreator";
    inline constexpr auto GROUP = LC_GroupNames::WORKSPACES;
    inline constexpr auto ICON = ":/icons/create_toolbar.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Custom Toolbar Creator", NAME), ICON, actions::tr("Opens main menu and toolbars customization dialog."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->invokeToolbarCreator(); });
        return d;
    }
}

namespace ActionApplicationLockWidgetCoordinatesToggle {
    inline constexpr auto NAME = "LockWidgetCoordinatesToggle";
    inline constexpr auto GROUP = LC_GroupNames::WORKSPACES;
    inline constexpr auto ICON = ":/icons/info_point.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Toggle Coordinates Widget Lock", NAME), ICON, actions::tr("Toggles locked state for coordinates widget."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleCoordinatesWidgetLock(checked); });
        return d;
    }
}

namespace ActionApplicationLockWidgetRelZeroToggle {
    inline constexpr auto NAME = "LockWidgetRelZeroToggle";
    inline constexpr auto GROUP = LC_GroupNames::WORKSPACES;
    inline constexpr auto ICON = ":/icons/set_rel_zero.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Toggle Relative Zero Widget Lock", NAME), ICON, actions::tr("Toggles locked state for relative zero widget."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleCoordinatesWidgetLock(checked); });
        return d;
    }
}

namespace ActionApplicationRedockWidgets {
    inline constexpr auto NAME = "RedockWidgets";
    inline constexpr auto GROUP = LC_GroupNames::WORKSPACES;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Re-dock Tool Windows", NAME), ICON, actions::tr("Re-docks all floating tools back to default dock areas."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotRedockWidgets(); });
        return d;
    }
}

namespace ActionApplicationWorkspaceCreate {
    inline constexpr auto NAME = "WorkspaceCreate";
    inline constexpr auto GROUP = LC_GroupNames::WORKSPACES;
    inline constexpr auto ICON = ":/icons/workspace_save.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Save Workspace", NAME), ICON, actions::tr("Saves current window and dock configuration as a workspace layout."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->saveWorkspace(checked); });
        return d;
    }
}

namespace ActionApplicationWorkspaceRemove {
    inline constexpr auto NAME = "WorkspaceRemove";
    inline constexpr auto GROUP = LC_GroupNames::WORKSPACES;
    inline constexpr auto ICON = ":/icons/workspace_remove.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Remove Workspace", NAME), ICON, actions::tr("Deletes a saved workspace layout from disk."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->removeWorkspace(checked); });
        return d;
    }
}

namespace ActionApplicationWorkspaceRestore {
    inline constexpr auto NAME = "WorkspaceRestore";
    inline constexpr auto GROUP = LC_GroupNames::WORKSPACES;
    inline constexpr auto ICON = ":/icons/workspace.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Restore Workspace", NAME), ICON, actions::tr("Restores a saved workspace window and dock configuration."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->restoreWorkspace(checked); });
        return d;
    }
}


#endif
