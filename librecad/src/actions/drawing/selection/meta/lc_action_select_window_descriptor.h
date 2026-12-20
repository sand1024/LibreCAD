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

#ifndef LC_ACTIONSELECTWINDOW_DESCRIPTOR_H
#define LC_ACTIONSELECTWINDOW_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_select_window.h"
#include "lc_actioncontext.h"
#include "rs_graphicview.h"

namespace ActionDeselectWindow {
    inline constexpr auto NAME = "DeselectWindow";
    inline constexpr auto TYPE = RS2::ActionDeselectWindow;
    inline constexpr auto GROUP = LC_GroupNames::SELECT;
    inline constexpr auto ICON = ":/icons/deselect_window.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Deselect Area", NAME), ICON, actions::tr("Deselects entities via rectangle window or lasso area."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionSelectWindow(ctx, false);
        });
        return d;
    }
}

namespace ActionSelectWindow {
    inline constexpr auto NAME = "SelectWindow";
    inline constexpr auto TYPE = RS2::ActionSelectWindow;
    inline constexpr auto GROUP = LC_GroupNames::SELECT;
    inline constexpr auto ICON = ":/icons/select_window.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Select Area", NAME), ICON, actions::tr("Selects entities via rectangle window or lasso area."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            RS_GraphicView *view = ctx->getGraphicView();
            if (view == nullptr) {
                return nullptr;
            }
            // The view decides what an area pick asks for: a window or a lasso.
            return new LC_ActionSelectWindow(view->getTypeToSelect(), ctx);
        });
        return d;
    }
}


#endif
