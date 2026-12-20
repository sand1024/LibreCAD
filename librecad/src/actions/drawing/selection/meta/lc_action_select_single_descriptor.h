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

#ifndef LC_ACTIONSELECTSINGLE_DESCRIPTOR_H
#define LC_ACTIONSELECTSINGLE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_select_single.h"
#include "lc_actioncontext.h"
#include "rs_actioninterface.h"

namespace ActionSelectSingle {
    inline constexpr auto NAME = "SelectSingle";
    inline constexpr auto TYPE = RS2::ActionSelectSingle;
    inline constexpr auto GROUP = LC_GroupNames::SELECT;
    inline constexpr auto ICON = ":/icons/select_entity.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Select Entity", NAME), ICON, actions::tr("Selects or deselects individual clicked entities."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            RS_ActionInterface *currentAction = ctx->getCurrentAction();
            if (currentAction == nullptr || currentAction->rtti() == RS2::ActionSelectSingle) {
                // Nothing to hand the click over to, or single picking already runs:
                // there is nothing the caller could change.
                return nullptr;
            }
            return new LC_ActionSelectSingle(ctx, currentAction);
        });
        return d;
    }
}


#endif
