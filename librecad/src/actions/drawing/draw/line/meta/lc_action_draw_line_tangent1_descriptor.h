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

#ifndef RS_ACTIONDRAWLINETANGENT1_DESCRIPTOR_H
#define RS_ACTIONDRAWLINETANGENT1_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "rs_actiondrawlinetangent1.h"

namespace ActionDrawLineTangent1 {
    inline constexpr auto NAME = "DrawLineTangent1";
    inline constexpr auto TYPE = RS2::ActionDrawLineTangent1;
    inline constexpr auto GROUP = LC_GroupNames::LINE;
    inline constexpr auto ICON = ":/icons/line_tangent_pc.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Tangent (P,C)", NAME), ICON, actions::tr("Draws lines tangent to an arc or circle from a point."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "linetancp", "tangent point circle - command"),
            QT_TRANSLATE_NOOP3("cmd", "lt", "tangent point circle - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "tanpc", "tangent point circle - alias"),
                QT_TRANSLATE_NOOP3("cmd", "tangentpc", "tangent point circle - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionDrawLineTangent1(ctx);
        });
        return d;
    }
}


#endif
