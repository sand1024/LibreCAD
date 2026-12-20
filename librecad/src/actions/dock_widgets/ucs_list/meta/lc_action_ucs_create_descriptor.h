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

#ifndef LC_ACTIONUCSCREATE_DESCRIPTOR_H
#define LC_ACTIONUCSCREATE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_actionucscreate.h"

namespace ActionUCSCreate {
    inline constexpr auto NAME = "UCSCreate";
    inline constexpr auto TYPE = RS2::ActionUCSCreate;
    inline constexpr auto GROUP = LC_GroupNames::UCS;
    inline constexpr auto ICON = ":/icons/ucs_add.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Create UCS", NAME), ICON, actions::tr("Defines a new User Coordinate System (UCS) by origin and axes."));
        d->capabilities(ActionCheckable);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionUCSCreate(ctx);
        });
        return d;
    }
}

namespace ActionUCSSetWCS {
    inline constexpr auto NAME = "UCSSetWCS";
    inline constexpr auto TYPE = RS2::ActionUCSCreate;
    inline constexpr auto GROUP = LC_GroupNames::UCS;
    inline constexpr auto ICON = ":/icons/ucs_set_wcs.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("To WCS", NAME), ICON, actions::tr("Resets active coordinate system to World Coordinate System (WCS)."));
        d->capabilities(ActionCheckable);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionUCSCreate(ctx);
        });
        return d;
    }
}


#endif
