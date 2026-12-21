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

#ifndef LC_ACTION_APPLICATION_SNAP_EXTRAS_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_SNAP_EXTRAS_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationExclusiveSnapMode {
    inline constexpr auto NAME = "ExclusiveSnapMode";
    inline constexpr auto GROUP = LC_GroupNames::SNAP_EXTRAS;
    inline constexpr auto ICON = ":/icons/exclusive.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Exclusive Snap Mode", NAME), ICON, actions::tr("Toggles exclusive snapping: activates single snap mode, disabling others."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationSnapAngle {
    inline constexpr auto NAME = "SnapAngle";
    inline constexpr auto GROUP = LC_GroupNames::SNAP_EXTRAS;
    inline constexpr auto ICON = ":/icons/line_angle.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Polar Snap", NAME), ICON, actions::tr("Snap to angle"));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationSnapFree {
    inline constexpr auto NAME = "SnapFree";
    inline constexpr auto GROUP = LC_GroupNames::SNAP_EXTRAS;
    inline constexpr auto ICON = ":/icons/snap_free.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Free Snap", NAME), ICON, actions::tr("Positions cursor freely without magnetic snapping."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}


#endif
