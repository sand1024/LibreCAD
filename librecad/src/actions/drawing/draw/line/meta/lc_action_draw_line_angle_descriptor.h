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

#ifndef LC_ACTIONDRAWLINEANGLE_DESCRIPTOR_H
#define LC_ACTIONDRAWLINEANGLE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_line_angle.h"

namespace ActionDrawLineAngle {
    inline constexpr auto NAME = "DrawLineAngle";
    inline constexpr auto TYPE = RS2::ActionDrawLineAngle;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_angle.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Angle", NAME), ICON, actions::tr("Draws a line at a defined angle and length from a base point."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "lineang", "line angle - command"),
            QT_TRANSLATE_NOOP3("cmd", "la", "line angle - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "lang", "line angle - alias"),
                QT_TRANSLATE_NOOP3("cmd", "angline", "line angle - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineAngle(ctx, false);
        });
        return d;
    }
}

namespace ActionDrawLineHorizontal {
    inline constexpr auto NAME = "DrawLineHorizontal";
    inline constexpr auto TYPE = RS2::ActionDrawLineHorizontal;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_horizontal.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Horizontal Line", NAME), ICON, actions::tr("Draws lines that are exactly horizontal."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "linehor", "line horizontal - command"),
            QT_TRANSLATE_NOOP3("cmd", "lh", "line horizontal - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "hor", "line horizontal - alias"),
                QT_TRANSLATE_NOOP3("cmd", "lhor", "line horizontal - alias"),
                QT_TRANSLATE_NOOP3("cmd", "horline", "line horizontal - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineAngle(ctx, true,RS2::ActionDrawLineHorizontal);
        });
        return d;
    }
}

namespace ActionDrawLineVertical {
    inline constexpr auto NAME = "DrawLineVertical";
    inline constexpr auto TYPE = RS2::ActionDrawLineVertical;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_vertical.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Vertical Line", NAME), ICON, actions::tr("Draws lines that are exactly vertical."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "linever", "line vertical - command"),
            QT_TRANSLATE_NOOP3("cmd", "lv", "line vertical - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "ver", "line vertical - alias"),
                QT_TRANSLATE_NOOP3("cmd", "lver", "line vertical - alias"),
                QT_TRANSLATE_NOOP3("cmd", "verline", "line vertical - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineAngle(ctx, true,RS2::ActionDrawLineVertical);
        });
        return d;
    }
}


#endif
