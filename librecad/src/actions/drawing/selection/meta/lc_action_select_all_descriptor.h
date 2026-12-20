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

#ifndef LC_ACTIONSELECTALL_DESCRIPTOR_H
#define LC_ACTIONSELECTALL_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_select_all.h"

namespace ActionDeselectAll {
    inline constexpr auto NAME = "DeselectAll";
    inline constexpr auto TYPE = RS2::ActionDeselectAll;
    inline constexpr auto GROUP = LC_GroupNames::SELECT;
    inline constexpr auto ICON = ":/icons/deselect_all.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Deselect All", NAME), ICON, actions::tr("Clears selection across all entities in the active drawing."));
        d->capabilities(ActionInvocableViaCommandLine | ActionExcludedFromRecentMenu);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "deselectall", "deselect all - command"),
            QT_TRANSLATE_NOOP3("cmd", "dx", "deselect all - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "tn", "deselect all - alias"),
                QT_TRANSLATE_NOOP3("cmd", "deselall", "deselect all - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionSelectAll(ctx, false);
        });
        return d;
    }
}

namespace ActionSelectAll {
    inline constexpr auto NAME = "SelectAll";
    inline constexpr auto TYPE = RS2::ActionSelectAll;
    inline constexpr auto GROUP = LC_GroupNames::SELECT;
    inline constexpr auto ICON = ":/icons/select_all.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Select All", NAME), ICON, actions::tr("Selects all visible and unlocked entities in the active drawing."));
        d->capabilities(ActionInvocableViaCommandLine | ActionExcludedFromRecentMenu);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "selectall", "select all - command"),
            QT_TRANSLATE_NOOP3("cmd", "sa", "select all - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "selall", "select all - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionSelectAll(ctx, true);
        });
        return d;
    }
}


#endif
