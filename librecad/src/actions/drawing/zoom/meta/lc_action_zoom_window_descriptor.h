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

#ifndef RS_ACTIONZOOMWINDOW_DESCRIPTOR_H
#define RS_ACTIONZOOMWINDOW_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "rs_actionzoomwindow.h"

namespace ActionZoomWindow {
    inline constexpr auto NAME = "ZoomWindow";
    inline constexpr auto TYPE = RS2::ActionZoomWindow;
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/zoom_window.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Window Zoom", NAME), ICON, actions::tr("Zooms the view to a rectangular window defined by two corners."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine | ActionExcludedFromRecentMenu);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "zoomwindow", "zoom window - command"),
            QT_TRANSLATE_NOOP3("cmd", "zw", "zoom window - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "zoomwin", "zoom window - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionZoomWindow(ctx);
        });
        return d;
    }
}


#endif
