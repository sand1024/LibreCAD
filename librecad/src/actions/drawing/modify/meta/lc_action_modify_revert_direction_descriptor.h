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

#ifndef LC_ACTIONMODIFYREVERTDIRECTION_DESCRIPTOR_H
#define LC_ACTIONMODIFYREVERTDIRECTION_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_modify_revert_direction.h"

namespace ActionModifyRevertDirection {
    inline constexpr auto NAME = "ModifyRevertDirection";
    inline constexpr auto TYPE = RS2::ActionModifyRevertDirection;
    inline constexpr auto GROUP = LC_GroupNames::MODIFY;
    inline constexpr auto ICON = ":/icons/revert_direction.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Revert Direction", NAME), ICON, actions::tr("Reverses the direction of the selected lines, arcs and curves."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "reverse", "reverse - command"),
            QT_TRANSLATE_NOOP3("cmd", "vr", "reverse - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "rev", "reverse - alias"),
                QT_TRANSLATE_NOOP3("cmd", "modrevert", "reverse - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionModifyRevertDirection(ctx);
        });
        return d;
    }
}


#endif
