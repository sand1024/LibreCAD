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

#ifndef LC_ACTIONMODIFYDELETE_DESCRIPTOR_H
#define LC_ACTIONMODIFYDELETE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_modify_delete.h"

namespace ActionModifyDelete {
    inline constexpr auto NAME = "ModifyDelete";
    inline constexpr auto TYPE = RS2::ActionModifyDelete;
    inline constexpr auto GROUP = LC_GroupNames::MODIFY;
    inline constexpr auto ICON = ":/icons/delete.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Delete", NAME), ICON, actions::tr("Permanently removes selected entities from the drawing."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "erase", "delete erase - command"),
            QT_TRANSLATE_NOOP3("cmd", "er", "delete erase - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "e", "delete erase - alias"),
                QT_TRANSLATE_NOOP3("cmd", "del", "delete erase - alias"),
                QT_TRANSLATE_NOOP3("cmd", "delete", "delete erase - alias"),
                QT_TRANSLATE_NOOP3("cmd", "moddelete", "delete erase - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionModifyDelete(ctx);
        });
        return d;
    }
}

namespace ActionModifyDeleteQuick {
    inline constexpr auto NAME = "ModifyDeleteQuick";
    inline constexpr auto TYPE = RS2::ActionModifyDeleteQuick;
    inline constexpr auto GROUP = LC_GroupNames::EDIT;
    inline constexpr auto ICON = ":/icons/delete.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Delete Selected", NAME), ICON, actions::tr("Erases currently selected entities instantly."));
        d->capabilities(ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionModifyDelete(ctx);
        });
        return d;
    }
}


#endif
