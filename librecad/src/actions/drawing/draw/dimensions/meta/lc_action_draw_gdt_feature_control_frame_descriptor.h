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

#ifndef LC_ACTIONDRAWGDTFEATURECONTROLFRAME_DESCRIPTOR_H
#define LC_ACTIONDRAWGDTFEATURECONTROLFRAME_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_actiondrawgdtfeaturecontrolframe.h"

namespace ActionGTDFCFrame {
    inline constexpr auto NAME = "GTDFeatureFrame";
    inline constexpr auto TYPE = RS2::ActionGTDFCFrame;
    inline constexpr auto GROUP = LC_GroupNames::DIMENSION;
    inline constexpr auto ICON = ":/icons/gdt_featurecontrolframe.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Feature Control Frame", NAME), ICON, actions::tr("Places a geometric tolerance frame: a boxed symbol with its tolerance value and up to three datum references, written out in a dialog and then positioned in the drawing."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionDrawGDTFeatureControlFrame(ctx);
        });
        return d;
    }
}


#endif
