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

#ifndef LC_ACTIONDRAWLINEPARALLEL_DESCRIPTOR_H
#define LC_ACTIONDRAWLINEPARALLEL_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_line_parallel.h"

namespace ActionDrawArcParallel {
    inline constexpr auto NAME = "DrawArcParallel";
    inline constexpr auto TYPE = RS2::ActionDrawArcParallel;
    inline constexpr auto GROUP = LC_GroupNames::CURVE;
    inline constexpr auto ICON = ":/icons/arc_concentric.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Concentric", NAME), ICON, actions::tr("Draws concentric offset arcs through a point or by distance."));
        d->capabilities(ActionCheckable);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineParallel(ctx, RS2::ActionDrawArcParallel);
        });
        return d;
    }
}

namespace ActionDrawCircleParallel {
    inline constexpr auto NAME = "DrawCircleParallel";
    inline constexpr auto TYPE = RS2::ActionDrawCircleParallel;
    inline constexpr auto GROUP = LC_GroupNames::CIRCLE;
    inline constexpr auto ICON = ":/icons/circle_concentric.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Concentric", NAME), ICON, actions::tr("Draws concentric offset circles through a point or by distance."));
        d->capabilities(ActionCheckable);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineParallel(ctx, RS2::ActionDrawCircleParallel);
        });
        return d;
    }
}

namespace ActionDrawLineParallel {
    inline constexpr auto NAME = "DrawLineParallel";
    inline constexpr auto TYPE = RS2::ActionDrawLineParallel;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_parallel.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Parallel", NAME), ICON, actions::tr("Draws parallel concentric entities at a specified offset distance."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "parallel", "parallel line - command"),
            QT_TRANSLATE_NOOP3("cmd", "pa", "parallel line - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "ll", "parallel line - alias"),
                QT_TRANSLATE_NOOP3("cmd", "linepar", "parallel line - alias"),
                QT_TRANSLATE_NOOP3("cmd", "lineoff", "parallel line - alias"),
                QT_TRANSLATE_NOOP3("cmd", "offsetline", "parallel line - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineParallel(ctx, RS2::ActionDrawLineParallel);
        });
        return d;
    }
}


#endif
