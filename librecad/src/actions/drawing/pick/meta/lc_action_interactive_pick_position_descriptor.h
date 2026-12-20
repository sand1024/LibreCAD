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

#ifndef LC_ACTIONINTERACTIVEPICKPOSITION_DESCRIPTOR_H
#define LC_ACTIONINTERACTIVEPICKPOSITION_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_actioninteractivepickposition.h"

namespace ActionInteractivePickPoint {
    inline constexpr auto NAME = "PickPoint";
    inline constexpr auto TYPE = RS2::ActionInteractivePickPoint;
    inline constexpr auto GROUP = LC_GroupNames::INTERACTIVE_PICK;
    inline constexpr auto ICON = ":/icons/interactive_pick_point.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Pick Point", NAME), ICON, actions::tr("Picks a point in the drawing and hands it to the option that asked for it."));
        d->capabilities(ActionCheckable | ActionShortcutNonEditable | ActionExcludedFromRecentMenu | ActionAvailableInPrintPreview);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionInteractivePickPosition(ctx, RS2::ActionInteractivePickPoint);
        });
        return d;
    }
}

namespace ActionInteractivePickPoint_X {
    inline constexpr auto NAME = "PickPointX";
    inline constexpr auto TYPE = RS2::ActionInteractivePickPoint_X;
    inline constexpr auto GROUP = LC_GroupNames::INTERACTIVE_PICK;
    inline constexpr auto ICON = ":/icons/interactive_pick_point_x.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Pick Point X", NAME), ICON, actions::tr("Picks a point in the drawing and hands its X coordinate to the option that asked for it."));
        d->capabilities(ActionCheckable | ActionShortcutNonEditable | ActionExcludedFromRecentMenu | ActionAvailableInPrintPreview);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionInteractivePickPosition(ctx,RS2::ActionInteractivePickPoint_X);
        });
        return d;
    }
}

namespace ActionInteractivePickPoint_Y {
    inline constexpr auto NAME = "PickPointY";
    inline constexpr auto TYPE = RS2::ActionInteractivePickPoint_Y;
    inline constexpr auto GROUP = LC_GroupNames::INTERACTIVE_PICK;
    inline constexpr auto ICON = ":/icons/interactive_pick_point_y.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Pick Point Y", NAME), ICON, actions::tr("Picks a point in the drawing and hands its Y coordinate to the option that asked for it."));
        d->capabilities(ActionCheckable | ActionShortcutNonEditable | ActionExcludedFromRecentMenu | ActionAvailableInPrintPreview);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionInteractivePickPosition(ctx,RS2::ActionInteractivePickPoint_Y);
        });
        return d;
    }
}


#endif
