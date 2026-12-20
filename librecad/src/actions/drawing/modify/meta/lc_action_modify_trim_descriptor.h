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

#ifndef LC_ACTIONMODIFYTRIM_DESCRIPTOR_H
#define LC_ACTIONMODIFYTRIM_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_modify_trim.h"

namespace ActionModifyTrim {
    inline constexpr auto NAME = "ModifyTrim";
    inline constexpr auto TYPE = RS2::ActionModifyTrim;
    inline constexpr auto GROUP = LC_GroupNames::MODIFY;
    inline constexpr auto ICON = ":/icons/trim.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Trim", NAME), ICON, actions::tr("Trims or extends an entity up to an intersecting boundary line."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "trim", "trim - command"),
            QT_TRANSLATE_NOOP3("cmd", "tm", "trim - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "modtrim", "trim - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionModifyTrim(ctx, false);
        });
        return d;
    }
}

namespace ActionModifyTrim2 {
    inline constexpr auto NAME = "ModifyTrim2";
    inline constexpr auto TYPE = RS2::ActionModifyTrim2;
    inline constexpr auto GROUP = LC_GroupNames::MODIFY;
    inline constexpr auto ICON = ":/icons/trim2.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Trim Two", NAME), ICON, actions::tr("Trims two intersecting entities to form a clean joint corner."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "trim2", "trim two - command"),
            QT_TRANSLATE_NOOP3("cmd", "t2", "trim two - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "tm2", "trim two - alias"),
                QT_TRANSLATE_NOOP3("cmd", "modtrim2", "trim two - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionModifyTrim(ctx, true);
        });
        return d;
    }
}


#endif
