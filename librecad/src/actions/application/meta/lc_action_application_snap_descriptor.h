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

#ifndef LC_ACTION_APPLICATION_SNAP_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_SNAP_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationSnapCenter {
    inline constexpr auto NAME = "SnapCenter";
    inline constexpr auto GROUP = LC_GroupNames::SNAP;
    inline constexpr auto ICON = ":/icons/snap_center_short.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Snap Center", NAME), ICON, actions::tr("Snaps cursor to center points of circles, arcs, and ellipses."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationSnapDistance {
    inline constexpr auto NAME = "SnapDistance";
    inline constexpr auto GROUP = LC_GroupNames::SNAP;
    inline constexpr auto ICON = ":/icons/snap_distance_short.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Snap Distance", NAME), ICON, actions::tr("Snaps cursor at a specified distance from entity endpoints."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationSnapEnd {
    inline constexpr auto NAME = "SnapEnd";
    inline constexpr auto GROUP = LC_GroupNames::SNAP;
    inline constexpr auto ICON = ":/icons/snap_endpoints_short.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Snap Endpoints", NAME), ICON, actions::tr("Snaps cursor to endpoints of lines, arcs, and polylines."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationSnapEntity {
    inline constexpr auto NAME = "SnapEntity";
    inline constexpr auto GROUP = LC_GroupNames::SNAP;
    inline constexpr auto ICON = ":/icons/snap_entity_short.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Snap Entity", NAME), ICON, actions::tr("Snaps cursor anywhere directly along an entity contour."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationSnapGrid {
    inline constexpr auto NAME = "SnapGrid";
    inline constexpr auto GROUP = LC_GroupNames::SNAP;
    inline constexpr auto ICON = ":/icons/snap_grid.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Snap Grid", NAME), ICON, actions::tr("Snaps cursor to the nearest drawing grid intersection."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationSnapIntersection {
    inline constexpr auto NAME = "SnapIntersection";
    inline constexpr auto GROUP = LC_GroupNames::SNAP;
    inline constexpr auto ICON = ":/icons/snap_intersection.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Snap Intersection", NAME), ICON, actions::tr("Snaps cursor to intersection points between entities."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationSnapMiddle {
    inline constexpr auto NAME = "SnapMiddle";
    inline constexpr auto GROUP = LC_GroupNames::SNAP;
    inline constexpr auto ICON = ":/icons/snap_middle_short.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Snap Middle", NAME), ICON, actions::tr("Snaps cursor to midpoints of lines, arcs, and segments."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}


#endif
