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

#ifndef LC_ACTION_APPLICATION_RELATIVE_INPUT_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_RELATIVE_INPUT_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_actioncontext.h"
#include "rs_previewactioninterface.h"
#include "rs_actioninterface.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationRelativeAddCircle {
    inline constexpr auto NAME = "RelativeAddCircle";
    inline constexpr auto GROUP = LC_GroupNames::RELATIVE_INPUT;
    inline constexpr auto ICON = ":/icons/guiding_circle.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Add Guiding Circle", NAME), ICON, actions::tr("Creates an interactive guiding construction circle."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { if (const auto current = dynamic_cast<RS_PreviewActionInterface*>(w->getActionContext()->getCurrentAction())) { current->tryAddVisualGuidingPointForCurrentPoint(true, false, false, false, false); } });
        return d;
    }
}

namespace ActionApplicationRelativeAddLine {
    inline constexpr auto NAME = "RelativeAddLine";
    inline constexpr auto GROUP = LC_GroupNames::RELATIVE_INPUT;
    inline constexpr auto ICON = ":/icons/guiding_line.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Add Guiding Line", NAME), ICON, actions::tr("Creates an interactive guiding construction line."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { if (const auto current = dynamic_cast<RS_PreviewActionInterface*>(w->getActionContext()->getCurrentAction())) { current->tryAddVisualGuidingPointForCurrentPoint(false, true, false, false, true); } });
        return d;
    }
}

namespace ActionApplicationRelativeAddPoint {
    inline constexpr auto NAME = "RelativeAddPoint";
    inline constexpr auto GROUP = LC_GroupNames::RELATIVE_INPUT;
    inline constexpr auto ICON = ":/icons/guiding_point.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Add Guiding Point", NAME), ICON, actions::tr("Creates an interactive guiding construction point."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { if (const auto current = dynamic_cast<RS_PreviewActionInterface*>(w->getActionContext()->getCurrentAction())) { current->tryAddVisualGuidingPointForCurrentPoint(true, true, true, true, true); } });
        return d;
    }
}

namespace ActionApplicationRelativeInputAngle {
    inline constexpr auto NAME = "RelativeInputAngle";
    inline constexpr auto GROUP = LC_GroupNames::RELATIVE_INPUT;
    inline constexpr auto ICON = ":/icons/relative_angle.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Relative By Angle", NAME), ICON, actions::tr("Inputs next point using fixed angle relative to previous point."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { if (const auto current = w->getActionContext()->getCurrentAction()) { current->tryShowRelativeInput(RS2::REL_POINT_ANGLE); } });
        return d;
    }
}

namespace ActionApplicationRelativeInputDX {
    inline constexpr auto NAME = "RelativeInputDX";
    inline constexpr auto GROUP = LC_GroupNames::RELATIVE_INPUT;
    inline constexpr auto ICON = ":/icons/relative_dx.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Relative By X Offset", NAME), ICON, actions::tr("Inputs next point using relative X delta coordinate."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { if (const auto current = w->getActionContext()->getCurrentAction()) { current->tryShowRelativeInput(RS2::REL_POINT_DX); } });
        return d;
    }
}

namespace ActionApplicationRelativeInputDY {
    inline constexpr auto NAME = "RelativeInputDY";
    inline constexpr auto GROUP = LC_GroupNames::RELATIVE_INPUT;
    inline constexpr auto ICON = ":/icons/relative_dy.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Relative By Y Offset", NAME), ICON, actions::tr("Inputs next point using relative Y delta coordinate."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { if (const auto current = w->getActionContext()->getCurrentAction()) { current->tryShowRelativeInput(RS2::REL_POINT_DY); } });
        return d;
    }
}

namespace ActionApplicationRelativeInputLength {
    inline constexpr auto NAME = "RelativeInputLength";
    inline constexpr auto GROUP = LC_GroupNames::RELATIVE_INPUT;
    inline constexpr auto ICON = ":/icons/relative_len.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Relative By Distance", NAME), ICON, actions::tr("Inputs next point using distance and angle from relative zero."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { if (const auto current = w->getActionContext()->getCurrentAction()) { current->tryShowRelativeInput(RS2::REL_POINT_LENGTH); } });
        return d;
    }
}

namespace ActionApplicationRelativeInputX {
    inline constexpr auto NAME = "RelativeInputX";
    inline constexpr auto GROUP = LC_GroupNames::RELATIVE_INPUT;
    inline constexpr auto ICON = ":/icons/relative_x.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Relative With X", NAME), ICON, actions::tr("Constrains next point to a fixed absolute X coordinate."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { if (const auto current = w->getActionContext()->getCurrentAction()) { current->tryShowRelativeInput(RS2::REL_POINT_X); } });
        return d;
    }
}

namespace ActionApplicationRelativeInputY {
    inline constexpr auto NAME = "RelativeInputY";
    inline constexpr auto GROUP = LC_GroupNames::RELATIVE_INPUT;
    inline constexpr auto ICON = ":/icons/relative_y.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Relative With Y", NAME), ICON, actions::tr("Constrains next point to a fixed absolute Y coordinate."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { if (const auto current = w->getActionContext()->getCurrentAction()) { current->tryShowRelativeInput(RS2::REL_POINT_Y); } });
        return d;
    }
}


#endif
