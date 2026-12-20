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

#ifndef LC_ACTIONDRAWSLICEDIVIDE_DESCRIPTOR_H
#define LC_ACTIONDRAWSLICEDIVIDE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_slice_divide.h"

namespace ActionDrawSliceDivideCircle {
    inline constexpr auto NAME = "DrawSliceDivideCircle";
    inline constexpr auto TYPE = RS2::ActionDrawSliceDivideCircle;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/slice_divide_circle.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Slice Divide Circle", NAME), ICON, actions::tr("Adds ticks around a circle or an arc and can cut it at them."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "slicecircle", "slice circle - command"),
            QT_TRANSLATE_NOOP3("cmd", "cs", "slice circle - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "slc", "slice circle - alias"),
                QT_TRANSLATE_NOOP3("cmd", "slicec", "slice circle - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawSliceDivide(ctx, true);
        });
        return d;
    }
}

namespace ActionDrawSliceDivideLine {
    inline constexpr auto NAME = "DrawSliceDivideLine";
    inline constexpr auto TYPE = RS2::ActionDrawSliceDivideLine;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/slice_divide.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Slice Divide Line", NAME), ICON, actions::tr("Adds ticks along a line and can cut the line at them."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "sliceline", "slice line - command"),
            QT_TRANSLATE_NOOP3("cmd", "ls", "slice line - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "sll", "slice line - alias"),
                QT_TRANSLATE_NOOP3("cmd", "slicel", "slice line - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawSliceDivide(ctx, false);
        });
        return d;
    }
}


#endif
