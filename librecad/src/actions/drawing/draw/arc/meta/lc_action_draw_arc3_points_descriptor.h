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

#ifndef LC_ACTIONDRAWARC3POINTS_DESCRIPTOR_H
#define LC_ACTIONDRAWARC3POINTS_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_arc_3points.h"

namespace ActionDrawArc3P {
    inline constexpr auto NAME = "DrawArc3P";
    inline constexpr auto TYPE = RS2::ActionDrawArc3P;
    inline constexpr auto GROUP = LC_GroupNames::CURVE;
    inline constexpr auto ICON = ":/icons/arc_3_points.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("3 Points", NAME), ICON, actions::tr("Draws an arc through a start point, a point on the arc and an end point."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "arc3p", "arc 3 points - command"),
            QT_TRANSLATE_NOOP3("cmd", "a3", "arc 3 points - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "a3p", "arc 3 points - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawArc3Points(ctx);
        });
        return d;
    }
}


#endif
