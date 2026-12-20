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

#ifndef LC_ACTIONDRAWARCCENTERPOINTPARAM_DESCRIPTOR_H
#define LC_ACTIONDRAWARCCENTERPOINTPARAM_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_arc_center_point_param.h"

namespace ActionDrawArc {
    inline constexpr auto NAME = "DrawArc";
    inline constexpr auto TYPE = RS2::ActionDrawArc;
    inline constexpr auto GROUP = LC_GroupNames::CURVE;
    inline constexpr auto ICON = ":/icons/arc_center_point_angle.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Center, Point, Angles", NAME), ICON, actions::tr("Draws an arc from its center, its radius, a start angle and an end angle."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "arc", "draw arc - command"),
            QT_TRANSLATE_NOOP3("cmd", "ar", "draw arc - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "a", "draw arc - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawArcCenterPointParam(ctx, RS2::ActionDrawArc);
        });
        return d;
    }
}

namespace ActionDrawArcAngleLen {
    inline constexpr auto NAME = "DrawArcAngleLen";
    inline constexpr auto TYPE = RS2::ActionDrawArcAngleLen;
    inline constexpr auto GROUP = LC_GroupNames::CURVE;
    inline constexpr auto ICON = ":/icons/arc_center_point_anglelen.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Center, Radius, Included Angle", NAME), ICON, actions::tr("Draws an arc from its center, a start direction and the angle it has to turn through."));
        d->capabilities(ActionCheckable);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawArcCenterPointParam(ctx, RS2::ActionDrawArcAngleLen);
        });
        return d;
    }
}

namespace ActionDrawArcChord {
    inline constexpr auto NAME = "DrawArcChord";
    inline constexpr auto TYPE = RS2::ActionDrawArcChord;
    inline constexpr auto GROUP = LC_GroupNames::CURVE;
    inline constexpr auto ICON = ":/icons/arc_center_point_chord.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Center, Radius, Chord", NAME), ICON, actions::tr("Draws an arc from its center, a start direction and the length of its chord."));
        d->capabilities(ActionCheckable);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawArcCenterPointParam(ctx, RS2::ActionDrawArcChord);
        });
        return d;
    }
}


#endif
