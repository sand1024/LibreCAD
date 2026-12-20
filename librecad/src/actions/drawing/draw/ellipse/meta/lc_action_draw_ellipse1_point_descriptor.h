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

#ifndef LC_ACTIONDRAWELLIPSE1POINT_DESCRIPTOR_H
#define LC_ACTIONDRAWELLIPSE1POINT_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_ellipse_1point.h"

namespace ActionDrawEllipse1Point {
    inline constexpr auto NAME = "DrawEllipse1Point";
    inline constexpr auto TYPE = RS2::ActionDrawEllipse1Point;
    inline constexpr auto GROUP = LC_GroupNames::ELLIPSE;
    inline constexpr auto ICON = ":/icons/ellipse_1_point.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Ellipse (1 Point)", NAME), ICON, actions::tr("Draws ellipses defined by center point and a perimeter point."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "ellipsec1p", "ellipse 1 point - command"),
            QT_TRANSLATE_NOOP3("cmd", "e1", "ellipse 1 point - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "ea1", "ellipse 1 point - alias"),
                QT_TRANSLATE_NOOP3("cmd", "el1", "ellipse 1 point - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawEllipse1Point(ctx, false);
        });
        return d;
    }
}

namespace ActionDrawEllipseArc1Point {
    inline constexpr auto NAME = "DrawEllipseArc1Point";
    inline constexpr auto TYPE = RS2::ActionDrawEllipseArc1Point;
    inline constexpr auto GROUP = LC_GroupNames::ELLIPSE;
    inline constexpr auto ICON = ":/icons/ellipse_arc_1_point.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Ellipse Arc (1 Point)", NAME), ICON, actions::tr("Draws elliptical arcs passing through a center point and boundary point."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "arcellc1ax", "ellipse arc 1 point - command"),
            QT_TRANSLATE_NOOP3("cmd", "ae1", "ellipse arc 1 point - alias"), {});
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawEllipse1Point(ctx, true);
        });
        return d;
    }
}


#endif
