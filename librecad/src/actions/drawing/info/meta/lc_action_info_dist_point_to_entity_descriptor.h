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

#ifndef LC_ACTIONINFODISTPOINTTOENTITY_DESCRIPTOR_H
#define LC_ACTIONINFODISTPOINTTOENTITY_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_info_dist_point_to_entity.h"

namespace ActionInfoDistEntity2Point {
    inline constexpr auto NAME = "InfoDist2";
    inline constexpr auto TYPE = RS2::ActionInfoDistEntity2Point;
    inline constexpr auto GROUP = LC_GroupNames::INFO;
    inline constexpr auto ICON = ":/icons/distance_entity_to_point.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Distance Entity to Point", NAME), ICON, actions::tr("Measures the distance between an entity and a point."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "distep", "distance entity to point - command"),
            QT_TRANSLATE_NOOP3("cmd", "i2", "distance entity to point - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "dep", "distance entity to point - alias"),
                QT_TRANSLATE_NOOP3("cmd", "infodistep", "distance entity to point - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionInfoDistPointToEntity(ctx);
        });
        return d;
    }
}

namespace ActionInfoDistPoint2Entity {
    inline constexpr auto NAME = "InfoDist3";
    inline constexpr auto TYPE = RS2::ActionInfoDistPoint2Entity;
    inline constexpr auto GROUP = LC_GroupNames::INFO;
    inline constexpr auto ICON = ":/icons/distance_point_to_entity.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Distance Point to Entity", NAME), ICON, actions::tr("Measures the distance between a point and an entity."));
        d->capabilities(ActionCheckable);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionInfoDistPointToEntity(ctx, true);
        });
        return d;
    }
}


#endif
