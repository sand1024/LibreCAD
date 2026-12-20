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

#ifndef LC_ACTION_APPLICATION_NAMED_VIEWS_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_NAMED_VIEWS_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationZoomViewRestore {
    inline constexpr auto NAME = "ZoomViewRestore";
    inline constexpr auto GROUP = LC_GroupNames::NAMED_VIEWS;
    inline constexpr auto ICON = ":/icons/nview_visible.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Restore Current View", NAME), ICON, actions::tr("Restores currently selected named view in viewport."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->restoreNamedViewCurrent(); });
        return d;
    }
}

namespace ActionApplicationZoomViewRestore1 {
    inline constexpr auto NAME = "ZoomViewRestore1";
    inline constexpr auto GROUP = LC_GroupNames::NAMED_VIEWS;
    inline constexpr auto ICON = ":/icons/nview_visible.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Restore View 1", NAME), ICON, actions::tr("Restores named view #1 in viewport."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->restoreNamedView1(); });
        return d;
    }
}

namespace ActionApplicationZoomViewRestore2 {
    inline constexpr auto NAME = "ZoomViewRestore2";
    inline constexpr auto GROUP = LC_GroupNames::NAMED_VIEWS;
    inline constexpr auto ICON = ":/icons/nview_visible.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Restore View 2", NAME), ICON, actions::tr("Restores named view #2 in viewport."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->restoreNamedView2(); });
        return d;
    }
}

namespace ActionApplicationZoomViewRestore3 {
    inline constexpr auto NAME = "ZoomViewRestore3";
    inline constexpr auto GROUP = LC_GroupNames::NAMED_VIEWS;
    inline constexpr auto ICON = ":/icons/nview_visible.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Restore View 3", NAME), ICON, actions::tr("Restores named view #3 in viewport."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->restoreNamedView3(); });
        return d;
    }
}

namespace ActionApplicationZoomViewRestore4 {
    inline constexpr auto NAME = "ZoomViewRestore4";
    inline constexpr auto GROUP = LC_GroupNames::NAMED_VIEWS;
    inline constexpr auto ICON = ":/icons/nview_visible.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Restore View 4", NAME), ICON, actions::tr("Restores named view #4 in viewport."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->restoreNamedView4(); });
        return d;
    }
}

namespace ActionApplicationZoomViewRestore5 {
    inline constexpr auto NAME = "ZoomViewRestore5";
    inline constexpr auto GROUP = LC_GroupNames::NAMED_VIEWS;
    inline constexpr auto ICON = ":/icons/nview_visible.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Restore View 5", NAME), ICON, actions::tr("Restores named view #5 in viewport."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->restoreNamedView5(); });
        return d;
    }
}

namespace ActionApplicationZoomViewSave {
    inline constexpr auto NAME = "ZoomViewSave";
    inline constexpr auto GROUP = LC_GroupNames::NAMED_VIEWS;
    inline constexpr auto ICON = ":/icons/nview_add.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Save View", NAME), ICON, actions::tr("Saves current viewport center and zoom level as a named view."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->saveNamedView(); });
        return d;
    }
}


#endif
