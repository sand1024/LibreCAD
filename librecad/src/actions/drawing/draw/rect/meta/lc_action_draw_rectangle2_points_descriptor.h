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

#ifndef LC_ACTIONDRAWRECTANGLE2POINTS_DESCRIPTOR_H
#define LC_ACTIONDRAWRECTANGLE2POINTS_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_rectangle_2points.h"

namespace ActionDrawRectangle2Points {
    inline constexpr auto NAME = "DrawLineRectangle2Points";
    inline constexpr auto TYPE = RS2::ActionDrawRectangle2Points;
    inline constexpr auto GROUP = LC_GroupNames::SHAPE;
    inline constexpr auto ICON = ":/icons/rectangle_2_points.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Rectangle (2 Points)", NAME), ICON, actions::tr("Draws a rectangle from two points, at a fixed angle when needed, with square corners forced by a modifier."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "rect2", "rectangle 2 points - command"),
            QT_TRANSLATE_NOOP3("cmd", "r2", "rectangle 2 points - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "rc", "rectangle 2 points - alias"),
                QT_TRANSLATE_NOOP3("cmd", "re2", "rectangle 2 points - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawRectangle2Points(ctx);
        });
        return d;
    }
}


#endif
