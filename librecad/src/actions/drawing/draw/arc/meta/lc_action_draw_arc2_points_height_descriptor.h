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

#ifndef LC_ACTIONDRAWARC2POINTSHEIGHT_DESCRIPTOR_H
#define LC_ACTIONDRAWARC2POINTSHEIGHT_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_arc_2points_height.h"

namespace ActionDrawArc2PHeight {
    inline constexpr auto NAME = "DrawArc2PHeight";
    inline constexpr auto TYPE = RS2::ActionDrawArc2PHeight;
    inline constexpr auto GROUP = LC_GroupNames::CURVE;
    inline constexpr auto ICON = ":/icons/arc_2p_height.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("2 Points, Height", NAME), ICON, actions::tr("Draws an arc between two points with a given height above their chord."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "arc2ph", "arc 2 points height - command"),
            QT_TRANSLATE_NOOP3("cmd", "ah", "arc 2 points height - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "a2h", "arc 2 points height - alias"),
                QT_TRANSLATE_NOOP3("cmd", "arc2h", "arc 2 points height - alias"),
                QT_TRANSLATE_NOOP3("cmd", "arcsagitta", "arc 2 points height - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawArc2PointsHeight(ctx);
        });
        return d;
    }
}


#endif
