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

#ifndef RS_ACTIONBLOCKSATTRIBUTES_DESCRIPTOR_H
#define RS_ACTIONBLOCKSATTRIBUTES_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "rs_actionblocksattributes.h"

namespace ActionBlocksAttributes {
    inline constexpr auto NAME = "BlocksAttributes";
    inline constexpr auto TYPE = RS2::ActionBlocksAttributes;
    inline constexpr auto GROUP = LC_GroupNames::BLOCK;
    inline constexpr auto ICON = ":/icons/rename_active_block.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Rename Block", NAME), ICON, actions::tr("Renames active block definition."));
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionBlocksAttributes(ctx);
        });
        return d;
    }
}


#endif
