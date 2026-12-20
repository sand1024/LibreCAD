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

#ifndef RS_ACTIONEDITCOPYPASTE_DESCRIPTOR_H
#define RS_ACTIONEDITCOPYPASTE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_edit_copy_cut.h"

namespace ActionEditCopy {
    inline constexpr auto NAME = "EditCopy";
    inline constexpr auto TYPE = RS2::ActionEditCopy;
    inline constexpr auto GROUP = LC_GroupNames::EDIT;
    inline constexpr auto ICON = ":/icons/copy.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Copy", NAME), ICON, actions::tr("Copies selected entities to clipboard with a base reference point."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionEditCopyPaste(ctx, RS2::ActionEditCopy);
        });
        return d;
    }
}

namespace ActionEditCopyQuick {
    inline constexpr auto NAME = "EditCopyQuick";
    inline constexpr auto TYPE = RS2::ActionEditCopyQuick;
    inline constexpr auto GROUP = LC_GroupNames::EDIT;
    inline constexpr auto ICON = ":/icons/copy.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Copy Quick", NAME), ICON, actions::tr("Copies selected entities to clipboard instantly without base point."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionEditCopyPaste(ctx, RS2::ActionEditCopyQuick);
        });
        return d;
    }
}

namespace ActionEditCut {
    inline constexpr auto NAME = "EditCut";
    inline constexpr auto TYPE = RS2::ActionEditCut;
    inline constexpr auto GROUP = LC_GroupNames::EDIT;
    inline constexpr auto ICON = ":/icons/cut.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Cut", NAME), ICON, actions::tr("Cuts selected entities to clipboard with a base reference point."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionEditCopyPaste(ctx, RS2::ActionEditCut);
        });
        return d;
    }
}

namespace ActionEditCutQuick {
    inline constexpr auto NAME = "EditCutQuick";
    inline constexpr auto TYPE = RS2::ActionEditCutQuick;
    inline constexpr auto GROUP = LC_GroupNames::EDIT;
    inline constexpr auto ICON = ":/icons/cut.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Cut Quick", NAME), ICON, actions::tr("Cuts selected entities to clipboard instantly without base point."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionEditCopyPaste(ctx, RS2::ActionEditCutQuick);
        });
        return d;
    }
}

namespace ActionEditPaste {
    inline constexpr auto NAME = "EditPaste";
    inline constexpr auto TYPE = RS2::ActionEditPaste;
    inline constexpr auto GROUP = LC_GroupNames::EDIT;
    inline constexpr auto ICON = ":/icons/paste.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Paste", NAME), ICON, actions::tr("Pastes clipboard entities into the drawing at a picked position."));
        d->capabilities(ActionCheckable | ActionExcludedFromRecentMenu);
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionEditCopyPaste(ctx, RS2::ActionEditPaste);
        });
        return d;
    }
}


#endif
