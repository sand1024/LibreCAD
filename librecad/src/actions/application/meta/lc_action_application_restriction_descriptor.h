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

#ifndef LC_ACTION_APPLICATION_RESTRICTION_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_RESTRICTION_DESCRIPTOR_H

#include <qcoreapplication.h>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationRestrictHorizontal {
    inline constexpr auto NAME = "RestrictHorizontal";
    inline constexpr auto GROUP = LC_GroupNames::RESTRICTION;
    inline constexpr auto ICON = ":/icons/restr_hor.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Restrict Horizontal", NAME), ICON, actions::tr("Constrains cursor movement strictly to horizontal axis."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationRestrictNothing {
    inline constexpr auto NAME = "RestrictNothing";
    inline constexpr auto GROUP = LC_GroupNames::RESTRICTION;
    inline constexpr auto ICON = ":/icons/restrict_nothing.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Restrict Nothing", NAME), ICON, actions::tr("Disables directional cursor movement constraints."));
        d->capabilities(ActionCheckable | ActionShortcutNonEditable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationRestrictOrthogonal {
    inline constexpr auto NAME = "RestrictOrthogonal";
    inline constexpr auto GROUP = LC_GroupNames::RESTRICTION;
    inline constexpr auto ICON = ":/icons/restr_ortho.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Restrict Orthogonal", NAME), ICON, actions::tr("Constrains cursor movement to 90-degree orthogonal axes."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationRestrictVertical {
    inline constexpr auto NAME = "RestrictVertical";
    inline constexpr auto GROUP = LC_GroupNames::RESTRICTION;
    inline constexpr auto ICON = ":/icons/restr_ver.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Restrict Vertical", NAME), ICON, actions::tr("Constrains cursor movement strictly to vertical axis."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}


#endif
