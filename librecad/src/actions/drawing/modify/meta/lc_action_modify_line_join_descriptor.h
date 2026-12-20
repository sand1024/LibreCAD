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

#ifndef LC_ACTIONMODIFYLINEJOIN_DESCRIPTOR_H
#define LC_ACTIONMODIFYLINEJOIN_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_modify_line_join.h"

namespace ActionModifyLineJoin {
    inline constexpr auto NAME = "ModifyLineJoin";
    inline constexpr auto TYPE = RS2::ActionModifyLineJoin;
    inline constexpr auto GROUP = LC_GroupNames::MODIFY;
    inline constexpr auto ICON = ":/icons/line_join.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Line Join", NAME), ICON, actions::tr("Joins two lines at their intersection, extending, trimming or bridging the ends that are kept."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "join", "line join - command"),
            QT_TRANSLATE_NOOP3("cmd", "lj", "line join - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "j", "line join - alias"),
                QT_TRANSLATE_NOOP3("cmd", "linejoin", "line join - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionModifyLineJoin(ctx);
        });
        return d;
    }
}


#endif
