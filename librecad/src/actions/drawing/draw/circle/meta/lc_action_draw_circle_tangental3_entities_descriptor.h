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

#ifndef LC_ACTIONDRAWCIRCLETANGENTAL3ENTITIES_DESCRIPTOR_H
#define LC_ACTIONDRAWCIRCLETANGENTAL3ENTITIES_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_circle_tangental_3entities.h"

namespace ActionDrawCircleTan3Entities {
    inline constexpr auto NAME = "DrawCircleTan3";
    inline constexpr auto TYPE = RS2::ActionDrawCircleTan3Entities;
    inline constexpr auto GROUP = LC_GroupNames::CIRCLE;
    inline constexpr auto ICON = ":/icons/circle_tangential_3entities.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Tangential, 3 Entities", NAME), ICON, actions::tr("Draws the circle that touches three picked entities, with the size coming from the geometry."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "circletan3", "circle tangent 3 entities - command"),
            QT_TRANSLATE_NOOP3("cmd", "t3", "circle tangent 3 entities - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "ct3", "circle tangent 3 entities - alias"),
                QT_TRANSLATE_NOOP3("cmd", "ttt", "circle tangent 3 entities - alias"),
                QT_TRANSLATE_NOOP3("cmd", "tan3", "circle tangent 3 entities - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawCircleTangental3Entities(ctx);
        });
        return d;
    }
}


#endif
