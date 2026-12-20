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

#ifndef LC_ACTION_APPLICATION_ROW_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_ROW_DESCRIPTOR_H

#include "lc_action_descriptor.h"

/*
 * Descriptor for an application (main-window) action whose whole definition fits in one
 * row of a family table: the row supplies group, id, label, icon and description. The
 * family attaches the setup hook to the returned descriptor; a row that invokes a window
 * slot sets its handler beside it.
 *
 * The class adds nothing to LC_ApplicationActionDescriptor: it exists so that a table of
 * rows does not have to declare one subclass per entry, which is what the actions with a
 * page of their own still do. Both constructors are defined here, so the class needs no
 * translation unit of its own: a row is data, and data belongs in the header that holds the
 * table.
 *
 * The window rows that start a tool are not here: they are generated from the
 * APPLICATION_ROWS table of tools/generate_action_descriptors.py, each as a namespace that
 * builds an LC_ToolActionDescriptor of its own.
 */
class LC_ActionApplicationRowDescriptor final : public LC_ApplicationActionDescriptor {
public:
    LC_ActionApplicationRowDescriptor(const QString& group, const QString& id, const QString& displayName,
                                     const QString& icon, const QString& description,
                                     const LC_ActionCapabilities capabilities = LC_ActionCapabilities())
        : LC_ApplicationActionDescriptor(group, id, capabilities) {
        ui(displayName, icon, description);
    }
};

#endif
