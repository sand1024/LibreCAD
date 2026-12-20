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

#ifndef LC_ACTIONDRAWRECTANGLE3POINTS_DESCRIPTOR_H
#define LC_ACTIONDRAWRECTANGLE3POINTS_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_rectangle_3points.h"

namespace ActionDrawRectangle3Points {
    inline constexpr auto NAME = "DrawLineRectangle3Points";
    inline constexpr auto TYPE = RS2::ActionDrawRectangle3Points;
    inline constexpr auto GROUP = LC_GroupNames::SHAPE;
    inline constexpr auto ICON = ":/icons/rectangle_3_points.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Rectangle (3 Points)", NAME), ICON, actions::tr("Draws a rectangle or a quadrangle from a picked base edge and a third point that sets its height."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "rect3", "rectangle 3 points - command"),
            QT_TRANSLATE_NOOP3("cmd", "r3", "rectangle 3 points - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "re3", "rectangle 3 points - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawRectangle3Points(ctx);
        });
        return d;
    }
}


#endif
