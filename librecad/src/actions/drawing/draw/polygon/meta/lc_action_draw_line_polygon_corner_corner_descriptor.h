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

#ifndef LC_ACTIONDRAWLINEPOLYGONCORNERCORNER_DESCRIPTOR_H
#define LC_ACTIONDRAWLINEPOLYGONCORNERCORNER_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_polygon_corner_corner.h"

namespace ActionDrawLinePolygonCorCor {
    inline constexpr auto NAME = "DrawLinePolygonCorCor";
    inline constexpr auto TYPE = RS2::ActionDrawLinePolygonCorCor;
    inline constexpr auto GROUP = LC_GroupNames::SHAPE;
    inline constexpr auto ICON = ":/icons/line_polygon_cor_cor.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Polygon (Corner, Corner)", NAME), ICON, actions::tr("Draws a regular polygon from two neighboring corners, which fix one edge and the rotation."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "polygon2v", "polygon 2 corners - command"),
            QT_TRANSLATE_NOOP3("cmd", "p2", "polygon 2 corners - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "p2v", "polygon 2 corners - alias"),
                QT_TRANSLATE_NOOP3("cmd", "poly2", "polygon 2 corners - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLinePolygonCornerCorner(ctx);
        });
        return d;
    }
}


#endif
