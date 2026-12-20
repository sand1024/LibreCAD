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

#ifndef LC_ACTIONMODIFYMOVE_DESCRIPTOR_H
#define LC_ACTIONMODIFYMOVE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_modify_move.h"

namespace ActionModifyCopy {
    inline constexpr auto NAME = "ModifyCopy";
    inline constexpr auto TYPE = RS2::ActionModifyCopy;
    inline constexpr auto GROUP = LC_GroupNames::MODIFY;
    inline constexpr auto ICON = ":/icons/move_copy_only.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Copy", NAME), ICON, actions::tr("Copies the selected entities to another place by the offset between a reference point and a target point, leaving the originals where they are."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "copy", "copy - command"),
            QT_TRANSLATE_NOOP3("cmd", "cp", "copy - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "co", "copy - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionModifyMove(ctx, false);
        });
        return d;
    }
}

namespace ActionModifyMove {
    inline constexpr auto NAME = "ModifyMove";
    inline constexpr auto TYPE = RS2::ActionModifyMove;
    inline constexpr auto GROUP = LC_GroupNames::MODIFY;
    inline constexpr auto ICON = ":/icons/move_copy.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Move", NAME), ICON, actions::tr("Shifts the selected entities by the offset between a reference point and a target point, optionally leaving copies behind."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "move", "move - command"),
            QT_TRANSLATE_NOOP3("cmd", "mv", "move - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "m", "move - alias"),
                QT_TRANSLATE_NOOP3("cmd", "modmove", "move - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionModifyMove(ctx, true);
        });
        return d;
    }
}


#endif
