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

#ifndef RS_ACTIONZOOMIN_DESCRIPTOR_H
#define RS_ACTIONZOOMIN_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "rs_actionzoomin.h"

namespace ActionZoomIn {
    inline constexpr auto NAME = "ZoomIn";
    inline constexpr auto TYPE = RS2::ActionZoomIn;
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/zoom_in.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Zoom In", NAME), ICON, actions::tr("Zooms viewport closer in to magnify drawing details."));
        d->capabilities(ActionInvocableViaCommandLine | ActionExcludedFromRecentMenu);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "zoomin", "zoom in - command"),
            QT_TRANSLATE_NOOP3("cmd", "zi", "zoom in - keycode"), {});
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionZoomIn(ctx, RS2::In, RS2::Both);
        });
        return d;
    }
}

namespace ActionZoomOut {
    inline constexpr auto NAME = "ZoomOut";
    inline constexpr auto TYPE = RS2::ActionZoomOut;
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/zoom_out.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Zoom Out", NAME), ICON, actions::tr("Zooms viewport further out to view a larger drawing area."));
        d->capabilities(ActionInvocableViaCommandLine | ActionExcludedFromRecentMenu);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "zoomout", "zoom out - command"),
            QT_TRANSLATE_NOOP3("cmd", "zo", "zoom out - keycode"), {});
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionZoomIn(ctx, RS2::Out, RS2::Both);
        });
        return d;
    }
}


#endif
