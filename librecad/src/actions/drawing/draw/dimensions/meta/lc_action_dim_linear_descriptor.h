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

#ifndef RS_ACTIONDIMLINEAR_DESCRIPTOR_H
#define RS_ACTIONDIMLINEAR_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "rs_actiondimlinear.h"

namespace ActionDimLinear {
    inline constexpr auto NAME = "DimLinear";
    inline constexpr auto TYPE = RS2::ActionDimLinear;
    inline constexpr auto GROUP = LC_GroupNames::DIMENSION;
    inline constexpr auto ICON = ":/icons/dim_linear.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Linear", NAME), ICON, actions::tr("Draws orthogonal linear dimensions at a specified angle."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "dimlinear", "dimension linear - command"),
            QT_TRANSLATE_NOOP3("cmd", "dl", "dimension linear - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "dli", "dimension linear - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionDimLinear(ctx);
        });
        return d;
    }
}

namespace ActionDimLinearHor {
    inline constexpr auto NAME = "DimLinearHor";
    inline constexpr auto TYPE = RS2::ActionDimLinearHor;
    inline constexpr auto GROUP = LC_GroupNames::DIMENSION;
    inline constexpr auto ICON = ":/icons/dim_horizontal.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Horizontal", NAME), ICON, actions::tr("Draws strictly horizontal linear dimension entities."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "dimhorizontal", "dimension horizontal - command"),
            QT_TRANSLATE_NOOP3("cmd", "dh", "dimension horizontal - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "dhor", "dimension horizontal - alias"),
                QT_TRANSLATE_NOOP3("cmd", "dimhor", "dimension horizontal - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionDimLinear(ctx, 0.0, true, RS2::ActionDimLinearHor);
        });
        return d;
    }
}

namespace ActionDimLinearVer {
    inline constexpr auto NAME = "DimLinearVer";
    inline constexpr auto TYPE = RS2::ActionDimLinearVer;
    inline constexpr auto GROUP = LC_GroupNames::DIMENSION;
    inline constexpr auto ICON = ":/icons/dim_vertical.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Vertical", NAME), ICON, actions::tr("Draws strictly vertical linear dimension entities."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine);
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "dimvertical", "dimension vertical - command"),
            QT_TRANSLATE_NOOP3("cmd", "dv", "dimension vertical - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "dver", "dimension vertical - alias"),
                QT_TRANSLATE_NOOP3("cmd", "dimver", "dimension vertical - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionDimLinear(ctx, M_PI_2, true, RS2::ActionDimLinearVer);
        });
        return d;
    }
}


#endif
