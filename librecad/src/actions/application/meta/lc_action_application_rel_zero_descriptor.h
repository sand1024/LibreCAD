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

#ifndef LC_ACTION_APPLICATION_REL_ZERO_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_REL_ZERO_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QAction>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationLockRelativeZero {
    inline constexpr auto NAME = "LockRelativeZero";
    inline constexpr auto GROUP = LC_GroupNames::REL_ZERO;
    inline constexpr auto ICON = ":/icons/lock_rel_zero.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Lock relative zero position", NAME), ICON, actions::tr("Prevents relative zero origin from automatically updating on clicks."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // the lock flips a mode of the running tool; it never becomes that tool, so the
        // options bar and the status bar keep showing the tool that is running
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            action->setProperty("_SetAsCurrentActionInView", false);
        });
        return d;
    }
}


#endif
