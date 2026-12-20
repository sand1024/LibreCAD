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

#ifndef LC_ACTIONEDITUNDOREDO_DESCRIPTOR_H
#define LC_ACTIONEDITUNDOREDO_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_edit_undo_redo.h"
#include "lc_actioncontext.h"
#include "rs_graphicview.h"

namespace ActionEditRedo {
    inline constexpr auto NAME = "EditRedo";
    inline constexpr auto TYPE = RS2::ActionEditRedo;
    inline constexpr auto GROUP = LC_GroupNames::EDIT;
    inline constexpr auto ICON = ":/icons/redo.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Redo", NAME), ICON, actions::tr("Re-applies the most recently reverted drawing operation."));
        d->capabilities(ActionInvocableViaCommandLine | ActionExcludedFromRecentMenu | ActionAvailableInPrintPreview);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "redo", "redo cycle - command"),
            QT_TRANSLATE_NOOP3("cmd", "rd", "redo cycle - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "r", "redo cycle - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionEditUndoRedo(false, ctx);
        });
        return d;
    }
}

namespace ActionEditUndo {
    inline constexpr auto NAME = "EditUndo";
    inline constexpr auto TYPE = RS2::ActionEditUndo;
    inline constexpr auto GROUP = LC_GroupNames::EDIT;
    inline constexpr auto ICON = ":/icons/undo.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Undo", NAME), ICON, actions::tr("Reverts the most recent drawing or editing operation."));
        d->capabilities(ActionInvocableViaCommandLine | ActionExcludedFromRecentMenu | ActionAvailableInPrintPreview);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "undo", "undo cycle - command"),
            QT_TRANSLATE_NOOP3("cmd", "un", "undo cycle - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "u", "undo cycle - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            // Undo drops the entities the suspended actions still point at, so those
            // actions are killed before the undo document takes over.
            RS_GraphicView *view = ctx->getGraphicView();
            if (view == nullptr) {
                return nullptr;
            }
            view->killAllActions();
            return new LC_ActionEditUndoRedo(true, ctx);
        });
        return d;
    }
}


#endif
