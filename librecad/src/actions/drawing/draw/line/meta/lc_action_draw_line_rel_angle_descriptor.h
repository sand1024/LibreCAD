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

#ifndef LC_ACTIONDRAWLINERELANGLE_DESCRIPTOR_H
#define LC_ACTIONDRAWLINERELANGLE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_line_rel_angle.h"

namespace ActionDrawLineOrthogonal {
    inline constexpr auto NAME = "DrawLineOrthogonal";
    inline constexpr auto TYPE = RS2::ActionDrawLineOrthogonal;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_perpendicular.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Orthogonal", NAME), ICON, actions::tr("Draws lines perpendicular to an existing entity."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "perpendicular", "line orthogonal - command"),
            QT_TRANSLATE_NOOP3("cmd", "lo", "line orthogonal - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "ortho", "line orthogonal - alias"),
                QT_TRANSLATE_NOOP3("cmd", "lineperp", "line orthogonal - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineRelAngle(ctx, M_PI_2, true);
        });
        return d;
    }
}

namespace ActionDrawLineRelAngle {
    inline constexpr auto NAME = "DrawLineRelAngle";
    inline constexpr auto TYPE = RS2::ActionDrawLineRelAngle;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_relative_angle.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Relative angle", NAME), ICON, actions::tr("Draws lines at a relative angle to an existing entity."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "linerelang", "line relative angle - command"),
            QT_TRANSLATE_NOOP3("cmd", "lr", "line relative angle - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "relangle", "line relative angle - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineRelAngle(ctx, M_PI_2, false);
        });
        return d;
    }
}


#endif
