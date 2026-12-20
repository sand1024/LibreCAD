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

#ifndef LC_ACTIONPENAPPLY_DESCRIPTOR_H
#define LC_ACTIONPENAPPLY_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_actionpenapply.h"

namespace ActionPenApply {
    inline constexpr auto NAME = "PenApply";
    inline constexpr auto TYPE = RS2::ActionPenApply;
    inline constexpr auto GROUP = LC_GroupNames::PEN;
    inline constexpr auto ICON = ":/icons/pen_apply.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Apply Pen to Entity", NAME), ICON, actions::tr("Applies current active pen attributes to clicked entities."));
        d->capabilities(ActionCheckable);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionPenApply(ctx, false);
        });
        return d;
    }
}

namespace ActionPenCopy {
    inline constexpr auto NAME = "PenCopy";
    inline constexpr auto TYPE = RS2::ActionPenCopy;
    inline constexpr auto GROUP = LC_GroupNames::PEN;
    inline constexpr auto ICON = ":/icons/pen_copy.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Copy Pen", NAME), ICON, actions::tr("Copies pen attributes from one entity directly to another."));
        d->capabilities(ActionCheckable);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionPenApply(ctx, true);
        });
        return d;
    }
}


#endif
