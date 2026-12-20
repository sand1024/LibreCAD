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

#ifndef RS_ACTIONDRAWELLIPSECENTER3POINTS_DESCRIPTOR_H
#define RS_ACTIONDRAWELLIPSECENTER3POINTS_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "rs_actiondrawellipsecenter3points.h"

namespace ActionDrawEllipseCenter3Points {
    inline constexpr auto NAME = "DrawEllipseCenter3Points";
    inline constexpr auto TYPE = RS2::ActionDrawEllipseCenter3Points;
    inline constexpr auto GROUP = LC_GroupNames::ELLIPSE;
    inline constexpr auto ICON = ":/icons/ellipse_center_3_points.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Ellipse Center and 3 Points", NAME), ICON, actions::tr("Draws ellipses defined by center point and three perimeter points."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "ellipsec3p", "ellipse center 3 points - command"),
            QT_TRANSLATE_NOOP3("cmd", "e3", "ellipse center 3 points - keycode"), {});
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionDrawEllipseCenter3Points(ctx);
        });
        return d;
    }
}


#endif
