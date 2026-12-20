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

#ifndef LC_ACTIONDRAWLINEANGLEREL_DESCRIPTOR_H
#define LC_ACTIONDRAWLINEANGLEREL_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_line_angle_rel.h"

namespace ActionDrawLineAngleRel {
    inline constexpr auto NAME = "DrawLineAngleRel";
    inline constexpr auto TYPE = RS2::ActionDrawLineAngleRel;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_angle_rel.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Angle from Line", NAME), ICON, actions::tr("Draws lines at a relative angle from an existing reference line."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "angleline", "line angle from line - command"),
            QT_TRANSLATE_NOOP3("cmd", "ag", "line angle from line - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "aline", "line angle from line - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineAngleRel(ctx, 0.0, false);
        });
        return d;
    }
}

namespace ActionDrawLineOrthogonalRel {
    inline constexpr auto NAME = "DrawLineOrthogonalRel";
    inline constexpr auto TYPE = RS2::ActionDrawLineOrthogonalRel;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_ortho_rel.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Orthogonal from Line", NAME), ICON, actions::tr("Draws perpendicular lines starting from a relative offset point."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "ortline", "line orthogonal from line - command"),
            QT_TRANSLATE_NOOP3("cmd", "ol", "line orthogonal from line - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "oline", "line orthogonal from line - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineAngleRel(ctx, 90.0, true);
        });
        return d;
    }
}


#endif
