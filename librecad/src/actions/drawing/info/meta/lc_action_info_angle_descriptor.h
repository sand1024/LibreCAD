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

#ifndef RS_ACTIONINFOANGLE_DESCRIPTOR_H
#define RS_ACTIONINFOANGLE_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "rs_actioninfoangle.h"

namespace ActionInfoAngle {
    inline constexpr auto NAME = "InfoAngle";
    inline constexpr auto TYPE = RS2::ActionInfoAngle;
    inline constexpr auto GROUP = LC_GroupNames::INFO;
    inline constexpr auto ICON = ":/icons/angle_line_to_line.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Angle between Lines", NAME), ICON, actions::tr("Reports the angle between two lines, or the angle of a single line."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "infoangle", "measure angle - command"),
            QT_TRANSLATE_NOOP3("cmd", "ia", "measure angle - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "ang", "measure angle - alias"),
                QT_TRANSLATE_NOOP3("cmd", "measang", "measure angle - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionInfoAngle(ctx);
        });
        return d;
    }
}


#endif
