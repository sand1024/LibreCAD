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

#ifndef LC_ACTIONDRAWLINESNAKE_DESCRIPTOR_H
#define LC_ACTIONDRAWLINESNAKE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_line_snake.h"

namespace ActionDrawSnakeLine {
    inline constexpr auto NAME = "DrawLineRel";
    inline constexpr auto TYPE = RS2::ActionDrawSnakeLine;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_rel.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Snake", NAME), ICON, actions::tr("Draws continuous connected perpendicular snake lines."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "sline", "draw snake line - command"),
            QT_TRANSLATE_NOOP3("cmd", "sl", "draw snake line - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "sli", "draw snake line - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineSnake(ctx, RS2::ActionDrawSnakeLine);
        });
        return d;
    }
}

namespace ActionDrawSnakeLineX {
    inline constexpr auto NAME = "DrawLineRelX";
    inline constexpr auto TYPE = RS2::ActionDrawSnakeLineX;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_rel_x.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Snake (X)", NAME), ICON, actions::tr("Draws snake lines aligned along the X axis."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "slinex", "draw snake line x - command"),
            QT_TRANSLATE_NOOP3("cmd", "sx", "draw snake line x - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "slx", "draw snake line x - alias"),
                QT_TRANSLATE_NOOP3("cmd", "slix", "draw snake line x - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineSnake(ctx, RS2::ActionDrawSnakeLineX);
        });
        return d;
    }
}

namespace ActionDrawSnakeLineY {
    inline constexpr auto NAME = "DrawLineRelY";
    inline constexpr auto TYPE = RS2::ActionDrawSnakeLineY;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_rel_y.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Snake (Y)", NAME), ICON, actions::tr("Draws snake lines aligned along the Y axis."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "sliney", "draw snake line y - command"),
            QT_TRANSLATE_NOOP3("cmd", "sy", "draw snake line y - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "sly", "draw snake line y - alias"),
                QT_TRANSLATE_NOOP3("cmd", "sliy", "draw snake line y - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawLineSnake(ctx, RS2::ActionDrawSnakeLineY);
        });
        return d;
    }
}


#endif
