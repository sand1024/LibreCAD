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

#ifndef LC_ACTIONDRAWPOINTSLINE_DESCRIPTOR_H
#define LC_ACTIONDRAWPOINTSLINE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_points_line.h"

namespace ActionDrawPointsLine {
    inline constexpr auto NAME = "DrawLinePoints";
    inline constexpr auto TYPE = RS2::ActionDrawPointsLine;
    inline constexpr auto GROUP = LC_GroupNames::POINT;
    inline constexpr auto ICON = ":/icons/line_points.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Line of Points", NAME), ICON, actions::tr("Places multiple equally spaced point entities along a line."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "linepoints", "line of points - command"),
            QT_TRANSLATE_NOOP3("cmd", "ln", "line of points - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "lpoints", "line of points - alias"),
                QT_TRANSLATE_NOOP3("cmd", "ptsline", "line of points - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawPointsLine(ctx, false);
        });
        return d;
    }
}

namespace ActionDrawPointsMiddle {
    inline constexpr auto NAME = "DrawPointsMiddle";
    inline constexpr auto TYPE = RS2::ActionDrawPointsMiddle;
    inline constexpr auto GROUP = LC_GroupNames::POINT;
    inline constexpr auto ICON = ":/icons/points_middle.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Middle Points", NAME), ICON, actions::tr("Places point entities at the midpoint between clicked locations."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "midpoint", "middle points - command"),
            QT_TRANSLATE_NOOP3("cmd", "pm", "middle points - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "mpoint", "middle points - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawPointsLine(ctx, true);
        });
        return d;
    }
}


#endif
