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

#ifndef LC_ACTIONDRAWLINEPOLYGONSIDESIDE_DESCRIPTOR_H
#define LC_ACTIONDRAWLINEPOLYGONSIDESIDE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_polygon_side_side.h"

namespace ActionDrawLinePolygonSideSide {
    inline constexpr auto NAME = "DrawLinePolygonSideSide";
    inline constexpr auto TYPE = RS2::ActionDrawLinePolygonSideSide;
    inline constexpr auto GROUP = LC_GroupNames::SHAPE;
    inline constexpr auto ICON = ":/icons/line_polygon_size_size.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Polygon (Tangent, Tangent)", NAME), ICON, actions::tr("Draws a regular polygon from two points on its sides, either two edge middles or two vertices."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "polygonvv", "polygon side side - command"),
            QT_TRANSLATE_NOOP3("cmd", "ps", "polygon side side - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "pvv", "polygon side side - alias"),
                QT_TRANSLATE_NOOP3("cmd", "polyside", "polygon side side - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLinePolygonSideSide(ctx);
        });
        return d;
    }
}


#endif
