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

#ifndef RS_ACTIONDRAWELLIPSEAXIS_DESCRIPTOR_H
#define RS_ACTIONDRAWELLIPSEAXIS_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_ellipse_axis.h"

namespace ActionDrawEllipseArcAxis {
    inline constexpr auto NAME = "DrawEllipseArcAxis";
    inline constexpr auto TYPE = RS2::ActionDrawEllipseArcAxis;
    inline constexpr auto GROUP = LC_GroupNames::ELLIPSE;
    inline constexpr auto ICON = ":/icons/ellipse_arc_axis.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Ellipse Arc (Axis)", NAME), ICON, actions::tr("Draws elliptical arcs defined by major/minor axes and angles."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "arcellc2ax", "ellipse arc axis - command"),
            QT_TRANSLATE_NOOP3("cmd", "ea", "ellipse arc axis - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "ellipsearc", "ellipse arc axis - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionDrawEllipseAxis(ctx, true);
        });
        return d;
    }
}

namespace ActionDrawEllipseAxis {
    inline constexpr auto NAME = "DrawEllipseAxis";
    inline constexpr auto TYPE = RS2::ActionDrawEllipseAxis;
    inline constexpr auto GROUP = LC_GroupNames::ELLIPSE;
    inline constexpr auto ICON = ":/icons/ellipse_axis.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Ellipse (Axis)", NAME), ICON, actions::tr("Draws full ellipses defined by center point and major/minor axes."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "ellipse", "ellipse axis - command"),
            QT_TRANSLATE_NOOP3("cmd", "el", "ellipse axis - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "ellipsec2p", "ellipse axis - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionDrawEllipseAxis(ctx, false);
        });
        return d;
    }
}


#endif
