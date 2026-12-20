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

#ifndef LC_ACTIONORDER_DESCRIPTOR_H
#define LC_ACTIONORDER_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_modify_order.h"

namespace ActionOrderBottom {
    inline constexpr auto NAME = "OrderBottom";
    inline constexpr auto TYPE = RS2::ActionOrderBottom;
    inline constexpr auto GROUP = LC_GroupNames::ORDER;
    inline constexpr auto ICON = ":/icons/downmost.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Move to Bottom", NAME), ICON, actions::tr("Sends selected entities to the bottom of the visual draw order."));
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionOrder(ctx, RS2::ActionOrderBottom);
        });
        return d;
    }
}

namespace ActionOrderLower {
    inline constexpr auto NAME = "OrderLower";
    inline constexpr auto TYPE = RS2::ActionOrderLower;
    inline constexpr auto GROUP = LC_GroupNames::ORDER;
    inline constexpr auto ICON = ":/icons/down.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Lower After Entity", NAME), ICON, actions::tr("Lowers selected entities one step backward in visual draw order."));
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionOrder(ctx, RS2::ActionOrderLower);
        });
        return d;
    }
}

namespace ActionOrderRaise {
    inline constexpr auto NAME = "OrderRaise";
    inline constexpr auto TYPE = RS2::ActionOrderRaise;
    inline constexpr auto GROUP = LC_GroupNames::ORDER;
    inline constexpr auto ICON = ":/icons/up.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Raise Over Entity", NAME), ICON, actions::tr("Raises selected entities one step forward in visual draw order."));
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionOrder(ctx, RS2::ActionOrderRaise);
        });
        return d;
    }
}

namespace ActionOrderTop {
    inline constexpr auto NAME = "OrderTop";
    inline constexpr auto TYPE = RS2::ActionOrderTop;
    inline constexpr auto GROUP = LC_GroupNames::ORDER;
    inline constexpr auto ICON = ":/icons/upmost.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Move to Top", NAME), ICON, actions::tr("Brings selected entities to the top of the visual draw order."));
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionOrder(ctx, RS2::ActionOrderTop);
        });
        return d;
    }
}


#endif
