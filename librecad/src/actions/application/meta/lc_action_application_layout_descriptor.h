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

#ifndef LC_ACTION_APPLICATION_LAYOUT_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_LAYOUT_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QAction>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationBottomDockAreaToggle {
    inline constexpr auto NAME = "BottomDockAreaToggle";
    inline constexpr auto GROUP = LC_GroupNames::DOCK_AREAS;
    inline constexpr auto ICON = ":/icons/dockwidgets_bottom.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Bottom Dock Area", NAME), ICON, actions::tr("Toggles visibility of tool windows in the bottom dock area."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleBottomDockArea(checked); });
        return d;
    }
}

namespace ActionApplicationBottomTBAreaToggle {
    inline constexpr auto NAME = "BottomTBAreaToggle";
    inline constexpr auto GROUP = LC_GroupNames::TB_AREAS;
    inline constexpr auto ICON = ":/icons/dockwidgets_bottom.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Bottom Toolbar Area", NAME), ICON, actions::tr("Toggles visibility of toolbars in the bottom dock area."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleBottomToolbarArea(checked); });
        return d;
    }
}

namespace ActionApplicationFloatingDockwidgetsToggle {
    inline constexpr auto NAME = "FloatingDockwidgetsToggle";
    inline constexpr auto GROUP = LC_GroupNames::DOCK_AREAS;
    inline constexpr auto ICON = ":/icons/dockwidgets_floating.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Floating Tools", NAME), ICON, actions::tr("Toggles visibility of all floating tool windows."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleFloatingDockwidgets(checked); });
        return d;
    }
}

namespace ActionApplicationLeftDockAreaToggle {
    inline constexpr auto NAME = "LeftDockAreaToggle";
    inline constexpr auto GROUP = LC_GroupNames::DOCK_AREAS;
    inline constexpr auto ICON = ":/icons/dockwidgets_left.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Left Dock Area", NAME), ICON, actions::tr("Toggles visibility of tool windows in the left dock area."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleLeftDockArea(checked); });
        return d;
    }
}

namespace ActionApplicationLeftTBAreaToggle {
    inline constexpr auto NAME = "LeftTBAreaToggle";
    inline constexpr auto GROUP = LC_GroupNames::TB_AREAS;
    inline constexpr auto ICON = ":/icons/dockwidgets_left.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Left Toolbar Area", NAME), ICON, actions::tr("Toggles visibility of toolbars in the left dock area."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleLeftToolbarArea(checked); });
        return d;
    }
}

namespace ActionApplicationRightDockAreaToggle {
    inline constexpr auto NAME = "RightDockAreaToggle";
    inline constexpr auto GROUP = LC_GroupNames::DOCK_AREAS;
    inline constexpr auto ICON = ":/icons/dockwidgets_right.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Right Dock Area", NAME), ICON, actions::tr("Toggles visibility of tool windows in the right dock area."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleRightDockArea(checked); });

        // the right edge shows its tool windows whenever the window is laid out for the first time
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            action->setChecked(true);
        });
        return d;
    }
}

namespace ActionApplicationRightTBAreaToggle {
    inline constexpr auto NAME = "RightTBAreaToggle";
    inline constexpr auto GROUP = LC_GroupNames::TB_AREAS;
    inline constexpr auto ICON = ":/icons/dockwidgets_right.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Right Toolbar Area", NAME), ICON, actions::tr("Toggles visibility of toolbars in the right dock area."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleRightToolbarArea(checked); });
        return d;
    }
}

namespace ActionApplicationTopDockAreaToggle {
    inline constexpr auto NAME = "TopDockAreaToggle";
    inline constexpr auto GROUP = LC_GroupNames::DOCK_AREAS;
    inline constexpr auto ICON = ":/icons/dockwidgets_top.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Top Dock Area", NAME), ICON, actions::tr("Toggles visibility of tool windows in the top dock area."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleTopDockArea(checked); });
        return d;
    }
}

namespace ActionApplicationTopTBAreaToggle {
    inline constexpr auto NAME = "TopTBAreaToggle";
    inline constexpr auto GROUP = LC_GroupNames::TB_AREAS;
    inline constexpr auto ICON = ":/icons/dockwidgets_top.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Top Toolbar Area", NAME), ICON, actions::tr("Toggles visibility of toolbars in the top dock area."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleTopToolbarArea(checked); });
        return d;
    }
}


#endif
