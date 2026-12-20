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

#ifndef LC_ACTIONDRAWDIMBASELINE_DESCRIPTOR_H
#define LC_ACTIONDRAWDIMBASELINE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_actiondrawdimbaseline.h"

namespace ActionDimBaseline {
    inline constexpr auto NAME = "DimBaseline";
    inline constexpr auto TYPE = RS2::ActionDimBaseline;
    inline constexpr auto GROUP = LC_GroupNames::DIMENSION;
    inline constexpr auto ICON = ":/icons/dim_baseline.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Baseline", NAME), ICON, actions::tr("Adds stacked dimensions that all start at the same extension point and step outwards from the dimension line they continue."));
        d->capabilities(ActionCheckable);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawDimBaseline(ctx, RS2::ActionDimBaseline);
        });
        return d;
    }
}

namespace ActionDimContinue {
    inline constexpr auto NAME = "DimContinue";
    inline constexpr auto TYPE = RS2::ActionDimContinue;
    inline constexpr auto GROUP = LC_GroupNames::DIMENSION;
    inline constexpr auto ICON = ":/icons/dim_continue.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Continue", NAME), ICON, actions::tr("Adds chained dimensions that follow each other along one dimension line, each starting where the previous one ended."));
        d->capabilities(ActionCheckable);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawDimBaseline(ctx, RS2::ActionDimContinue);
        });
        return d;
    }
}


#endif
