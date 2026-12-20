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

#ifndef RS_ACTIONZOOMPREVIOUS_DESCRIPTOR_H
#define RS_ACTIONZOOMPREVIOUS_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QAction>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "rs_actionzoomprevious.h"

namespace ActionZoomPrevious {
    inline constexpr auto NAME = "ZoomPrevious";
    inline constexpr auto TYPE = RS2::ActionZoomPrevious;
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/zoom_previous.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Zoom Previous", NAME), ICON, actions::tr("Restores the previous viewport zoom magnification and pan center."));
        d->capabilities(ActionInvocableViaCommandLine | ActionExcludedFromRecentMenu);
        // the view history starts empty, so there is nothing to return to until a zoom is recorded
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            action->setEnabled(false);
        });
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "zoomprevious", "zoom previous - command"),
            QT_TRANSLATE_NOOP3("cmd", "zv", "zoom previous - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "zoomprev", "zoom previous - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionZoomPrevious(ctx);
        });
        return d;
    }
}


#endif
