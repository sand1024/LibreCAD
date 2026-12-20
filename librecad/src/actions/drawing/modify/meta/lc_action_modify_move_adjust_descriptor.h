/*******************************************************************************
 *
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
 ******************************************************************************/


#ifndef LC_ACTION_MODIFY_MOVE_ADJUST_H
#define LC_ACTION_MODIFY_MOVE_ADJUST_H

#include "lc_action_descriptor.h"
#include "rs.h"
#include "lc_group_names.h"
#include "lc_action_modify_move_adjust.h"

namespace ActionModifyMoveAdjust {
    inline constexpr auto NAME = "ActionModifyMoveAdjust";
    inline constexpr auto TYPE = RS2::ActionModifyMoveAdjust;
    inline constexpr auto GROUP = "";
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Move Entities", NAME), ICON,
            actions::tr("System action used for moving entities by keyboard"));
        d->capabilities(
            ActionExcludedFromRecentMenu | ActionNotVisibleInHelp | ActionProhibitedInContextMenu | ActionProhibitedInContextMenu |
            ActionProhibitedInMainMenu | ActionProhibitedInToolbar | ActionShortcutNonEditable);
        d->factory([](LC_ActionContext* ctx, void* data)->RS_ActionInterface* {
            if (data != nullptr) {
                   const auto* movementInfo = static_cast<LC_ActionModifyMoveAdjust::MovementInfo*>(data);
                   return new LC_ActionModifyMoveAdjust(ctx, *movementInfo);
            }
            return nullptr;
        });
        return d;
    }
}


#endif
