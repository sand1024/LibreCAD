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

#ifndef LC_ACTIONDRAWBOUNDINGBOX_DESCRIPTOR_H
#define LC_ACTIONDRAWBOUNDINGBOX_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_draw_bounding_box.h"

namespace ActionDrawBoundingBox {
    inline constexpr auto NAME = "DrawBoundingBox";
    inline constexpr auto TYPE = RS2::ActionDrawBoundingBox;
    inline constexpr auto GROUP = LC_GroupNames::OTHER;
    inline constexpr auto ICON = ":/icons/bounding_box.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Bounding Box", NAME), ICON, actions::tr("Calculates and draws the rectangular boundary box of entities."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "bbox", "bounding box - command"),
            QT_TRANSLATE_NOOP3("cmd", "bb", "bounding box - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "boundingbox", "bounding box - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawBoundingBox(ctx);
        });
        return d;
    }
}


#endif
