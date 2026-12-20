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

#ifndef LC_ACTIONSNAPMIDDLEMANUAL_DESCRIPTOR_H
#define LC_ACTIONSNAPMIDDLEMANUAL_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_actionsnapmiddlemanual.h"
#include "lc_actioncontext.h"
#include "rs_actioninterface.h"

namespace ActionSnapMiddleManual {
    inline constexpr auto NAME = "SnapMiddleManual";
    inline constexpr auto TYPE = RS2::ActionSnapMiddleManual;
    inline constexpr auto GROUP = LC_GroupNames::SNAP;
    inline constexpr auto ICON = ":/icons/snap_middle_manual.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Snap Middle Manual", NAME), ICON, actions::tr("Snaps to the calculated midpoint between two picked points."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "snapmiddlemanual", "snap middle manual - command"),
            QT_TRANSLATE_NOOP3("cmd", "mm", "snap middle manual - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "smm", "snap middle manual - alias"),
                QT_TRANSLATE_NOOP3("cmd", "snapmanual", "snap middle manual - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            RS_ActionInterface *currentAction = ctx->getCurrentAction();
            if (currentAction == nullptr) {
                // Nothing runs to restart, and nothing to hand the snap over to.
                return nullptr;
            }
            if (currentAction->rtti() == RS2::ActionSnapMiddleManual) {
                // Asking again restarts the two-point pick instead of stacking a
                // second copy of the snap on top of the running one.
                currentAction->init(-1);
                return nullptr;
            }
            return new LC_ActionSnapMiddleManual(ctx);
        });
        return d;
    }
}


#endif
