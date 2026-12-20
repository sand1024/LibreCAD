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

#ifndef LC_ACTIONLAYERSTOGGLECONSTRUCTION_DESCRIPTOR_H
#define LC_ACTIONLAYERSTOGGLECONSTRUCTION_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_actionlayerstoggleconstruction.h"
#include "lc_layer_actions_utils.h"

namespace ActionLayersToggleConstruction {
    inline constexpr auto NAME = "LayersToggleConstruction";
    inline constexpr auto TYPE = RS2::ActionLayersToggleConstruction;
    inline constexpr auto GROUP = LC_GroupNames::LAYER;
    inline constexpr auto ICON = ":/icons/construction_layer.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Toggle Construction Layer", NAME), ICON, actions::tr("Toggles construction line mode for active layer."));
        d->capabilities(ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void* data)->RS_ActionInterface* {
            RS_Layer *layer = LC_LayerActionsUtils::requestedLayer(ctx, data);
            if (layer == nullptr) {
                return nullptr;
            }
            return new LC_ActionLayersToggleConstruction(ctx, layer);
        });
        return d;
    }
}


#endif
