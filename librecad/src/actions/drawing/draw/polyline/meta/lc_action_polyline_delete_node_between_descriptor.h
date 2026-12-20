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

#ifndef LC_ACTIONPOLYLINEDELETENODEBETWEEN_DESCRIPTOR_H
#define LC_ACTIONPOLYLINEDELETENODEBETWEEN_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_polyline_delete_node_between.h"

namespace ActionPolylineDelBetween {
    inline constexpr auto NAME = "PolylineDelBetween";
    inline constexpr auto TYPE = RS2::ActionPolylineDelBetween;
    inline constexpr auto GROUP = LC_GroupNames::POLYLINE;
    inline constexpr auto ICON = ":/icons/delete_between_nodes.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Delete between two nodes", NAME), ICON, actions::tr("Deletes all polyline segments situated between two selected nodes."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "plinedeltwn", "polyline delete between nodes - command"),
            QT_TRANSLATE_NOOP3("cmd", "pb", "polyline delete between nodes - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "pdelbetween", "polyline delete between nodes - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionPolylineDeleteNodeBetween(ctx);
        });
        return d;
    }
}


#endif
