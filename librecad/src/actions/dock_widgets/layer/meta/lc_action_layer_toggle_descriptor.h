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

#ifndef LC_ACTIONLAYERTOGGLE_DESCRIPTOR_H
#define LC_ACTIONLAYERTOGGLE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_actionentitylayertoggle.h"

namespace ActionLayerEntityActivate {
    inline constexpr auto NAME = "EntityLayerActivate";
    inline constexpr auto TYPE = RS2::ActionLayerEntityActivate;
    inline constexpr auto GROUP = LC_GroupNames::ENTITY_LAYER;
    inline constexpr auto ICON = ":/icons/select_entity.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Activate Entity's Layer", NAME), ICON, actions::tr("Makes the layer of a clicked entity the current layer, so everything that is drawn next belongs to that layer."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu | ActionAvailableInPrintPreview);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionLayerToggle(ctx, TYPE);
        });
        return d;
    }
}

namespace ActionLayerEntityToggleConstruction {
    inline constexpr auto NAME = "EntityLayerConstruction";
    inline constexpr auto TYPE = RS2::ActionLayerEntityToggleConstruction;
    inline constexpr auto GROUP = LC_GroupNames::ENTITY_LAYER;
    inline constexpr auto ICON = ":/icons/construction_layer.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Toggle Entity's Layer Construction", NAME), ICON, actions::tr("Marks the layer of a clicked entity as a construction layer or takes that mark away, which changes how its entities are drawn."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionLayerToggle(ctx, TYPE);
        });
        return d;
    }
}

namespace ActionLayerEntityHideOthers {
    inline constexpr auto NAME = "EntityLayerHideOthers";
    inline constexpr auto TYPE = RS2::ActionLayerEntityHideOthers;
    inline constexpr auto GROUP = LC_GroupNames::ENTITY_LAYER;
    inline constexpr auto ICON = ":/icons/not_visible_all.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Hide Other Layers than Entity's", NAME), ICON, actions::tr("Leaves the layer of a clicked entity as the only shown layer and hides every other layer of the drawing."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionLayerToggle(ctx, TYPE);
        });
        return d;
    }
}

namespace ActionLayerEntityToggleLock {
    inline constexpr auto NAME = "EntityLayerLock";
    inline constexpr auto TYPE = RS2::ActionLayerEntityToggleLock;
    inline constexpr auto GROUP = LC_GroupNames::ENTITY_LAYER;
    inline constexpr auto ICON = ":/icons/locked.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Lock Entity's Layer", NAME), ICON, actions::tr("Locks or unlocks the layer of a clicked entity, so that the entities on that layer can be protected against changes or released again."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionLayerToggle(ctx, TYPE);
        });
        return d;
    }
}

namespace ActionLayerEntityTogglePrint {
    inline constexpr auto NAME = "EntityLayerPrint";
    inline constexpr auto TYPE = RS2::ActionLayerEntityTogglePrint;
    inline constexpr auto GROUP = LC_GroupNames::ENTITY_LAYER;
    inline constexpr auto ICON = ":/icons/print.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Toggle Entity's Layer Printing", NAME), ICON, actions::tr("Switches the printing of the layer of a clicked entity on or off, so that its entities are left out of the plot or put back into it."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionLayerToggle(ctx, TYPE);
        });
        return d;
    }
}

namespace ActionLayerEntityToggleView {
    inline constexpr auto NAME = "EntityLayerView";
    inline constexpr auto TYPE = RS2::ActionLayerEntityToggleView;
    inline constexpr auto GROUP = LC_GroupNames::ENTITY_LAYER;
    inline constexpr auto ICON = ":/icons/not_visible.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Hide Entity's Layer", NAME), ICON, actions::tr("Switches the layer of a clicked entity between shown and hidden, which takes the entities of that layer off the screen or brings them back."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionLayerToggle(ctx, TYPE);
        });
        return d;
    }
}


#endif
