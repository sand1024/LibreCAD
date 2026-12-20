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

#ifndef LC_ACTIONDRAWCIRCLE2POINTSRADIUS_DESCRIPTOR_H
#define LC_ACTIONDRAWCIRCLE2POINTSRADIUS_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_circle_2points_radius.h"

namespace ActionDrawCircle2PointsRadius {
    inline constexpr auto NAME = "DrawCircle2PR";
    inline constexpr auto TYPE = RS2::ActionDrawCircle2PointsRadius;
    inline constexpr auto GROUP = LC_GroupNames::CIRCLE;
    inline constexpr auto ICON = ":/icons/circle_2_points_radius.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("2 Points, Radius", NAME), ICON, actions::tr("Draws a circle of a given radius through two points, with the center chosen from the two solutions."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "circle2pr", "circle 2 points radius - command"),
            QT_TRANSLATE_NOOP3("cmd", "cc", "circle 2 points radius - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "c2r", "circle 2 points radius - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawCircle2PointsRadius(ctx);
        });
        return d;
    }
}


#endif
