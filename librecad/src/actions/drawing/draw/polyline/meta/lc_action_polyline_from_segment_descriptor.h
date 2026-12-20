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

#ifndef LC_ACTIONPOLYLINEFROMSEGMENT_DESCRIPTOR_H
#define LC_ACTIONPOLYLINEFROMSEGMENT_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_polyline_from_segment.h"
#include "rs_entity.h"

namespace ActionPolylineSegment {
    inline constexpr auto NAME = "PolylineSegment";
    inline constexpr auto TYPE = RS2::ActionPolylineSegment;
    inline constexpr auto GROUP = LC_GroupNames::POLYLINE;
    inline constexpr auto ICON = ":/icons/create_polyline_from_existing_segments.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Polyline from Existing Segments", NAME), ICON, actions::tr("Converts connected individual line and arc entities into a polyline."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "plinejoin", "polyline from segments - command"),
            QT_TRANSLATE_NOOP3("cmd", "pj", "polyline from segments - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "pjoin", "polyline from segments - alias")
            });
        d->factory([](LC_ActionContext* ctx, void* data)->RS_ActionInterface* {
            if (data == nullptr) {
                return new LC_ActionPolylineFromSegment(ctx);
            }
            return new LC_ActionPolylineFromSegment(ctx, static_cast<RS_Entity *>(data));
        });
        return d;
    }
}


#endif
