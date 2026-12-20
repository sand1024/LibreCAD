/*******************************************************************************
 *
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
 ******************************************************************************/

#ifndef LC_GROUP_NAMES_H
#define LC_GROUP_NAMES_H

#include <cstring>

namespace LC_GroupNames {
    // Drafting Geometry
    inline constexpr auto LINE              = "line";
    inline constexpr auto POINT             = "point";
    inline constexpr auto SHAPE             = "shape";
    inline constexpr auto CIRCLE            = "circle";
    inline constexpr auto CURVE             = "curve";
    inline constexpr auto SPLINE            = "spline";
    inline constexpr auto ELLIPSE           = "ellipse";
    inline constexpr auto POLYLINE          = "polyline";
    inline constexpr auto TEXT              = "text";
    inline constexpr auto OTHER             = "other";

    // Selection, Transforms & Editing
    inline constexpr auto POINTER           = "pointer";
    inline constexpr auto SELECT            = "select";
    inline constexpr auto MODIFY            = "modify";
    inline constexpr auto ALIGN             = "align";
    inline constexpr auto ORDER             = "order";
    inline constexpr auto EDIT              = "edit";

    // Annotations & Info
    inline constexpr auto DIMENSION         = "dimension";
    inline constexpr auto INFO              = "info";

    // Snapping & Assistant
    inline constexpr auto SNAP              = "snap";
    inline constexpr auto VISUAL_SNAP       = "visual_snap";
    inline constexpr auto SNAP_EXTRAS       = "snap_extras";
    inline constexpr auto RESTRICTION       = "restriction";
    inline constexpr auto RELATIVE_INPUT    = "relative_input";
    inline constexpr auto REL_ZERO          = "relZero";
    inline constexpr auto INFO_CURSOR       = "infoCursor";

    // Document Structure
    inline constexpr auto LAYER             = "layer";
    inline constexpr auto ENTITY_LAYER      = "entity_layer";
    inline constexpr auto BLOCK             = "block";
    inline constexpr auto UCS               = "ucs";
    inline constexpr auto PEN               = "pen";

    // Workspace & Navigation
    inline constexpr auto FILES              = "file";
    inline constexpr auto VIEW              = "view";
    inline constexpr auto PLUGINS           = "plugins";
    inline constexpr auto DRAW              = "draw";
    inline constexpr auto TOOLS             = "tools";
    inline constexpr auto NAMED_VIEWS       = "namedViews";
    inline constexpr auto WORKSPACES        = "workspaces";
    inline constexpr auto CATEGORIES        = "categories";
    inline constexpr auto CREATORS          = "creators";
    inline constexpr auto OPTIONS           = "options";
    inline constexpr auto INTERACTIVE_PICK  = "interactive_pick";
    inline constexpr auto HELP              = "help";

    // Submenus
    inline constexpr auto IMPORT            = "import";
    inline constexpr auto EXPORT            = "export";
    inline constexpr auto VIEWS_RESTORE     = "views_restore";
    inline constexpr auto DOCK_AREAS        = "dock_areas";
    inline constexpr auto TB_AREAS          = "tb_areas";
    inline constexpr auto ONLINE_DOCS       = "online_docs";

    // Widget Toggles & System
    inline constexpr auto DOCK_WIDGETS      = "dock_widgets";
    inline constexpr auto CAD_DOCK_WIDGETS  = "cad_dock_widgets";
    inline constexpr auto TOOL_OPTIONS      = "tool_options";
    inline constexpr auto BUILTIN_SYSTEM    = "builtin_system";

    /*
     * Every constant with its value, so the two forms can be translated without a
     * second list to maintain: a JSON document and the action documentation name the
     * constant (`LC_GroupNames:LINE`), while LC_ActionDescriptor::group() carries the
     * value ("line") that LC_ActionGroupManager binds the family under.
     */
    struct Entry {
        const char *name;
        const char *value;
    };

    inline constexpr Entry ENTRIES[] = {
        {"LINE", LINE},
        {"POINT", POINT},
        {"SHAPE", SHAPE},
        {"CIRCLE", CIRCLE},
        {"CURVE", CURVE},
        {"SPLINE", SPLINE},
        {"ELLIPSE", ELLIPSE},
        {"POLYLINE", POLYLINE},
        {"TEXT", TEXT},
        {"OTHER", OTHER},
        {"SELECT", SELECT},
        {"MODIFY", MODIFY},
        {"ALIGN", ALIGN},
        {"ORDER", ORDER},
        {"EDIT", EDIT},
        {"POINTER", POINTER},
        {"DIMENSION", DIMENSION},
        {"INFO", INFO},
        {"SNAP", SNAP},
        {"VISUAL_SNAP", VISUAL_SNAP},
        {"SNAP_EXTRAS", SNAP_EXTRAS},
        {"RESTRICTION", RESTRICTION},
        {"RELATIVE_INPUT", RELATIVE_INPUT},
        {"REL_ZERO", REL_ZERO},
        {"INFO_CURSOR", INFO_CURSOR},
        {"LAYER", LAYER},
        {"ENTITY_LAYER", ENTITY_LAYER},
        {"BLOCK", BLOCK},
        {"UCS", UCS},
        {"PEN", PEN},
        {"FILES", FILES},
        {"VIEW", VIEW},
        {"PLUGINS", PLUGINS},
        {"DRAW", DRAW},
        {"TOOLS", TOOLS},
        {"NAMED_VIEWS", NAMED_VIEWS},
        {"WORKSPACES", WORKSPACES},
        {"CATEGORIES", CATEGORIES},
        {"CREATORS", CREATORS},
        {"OPTIONS", OPTIONS},
        {"INTERACTIVE_PICK", INTERACTIVE_PICK},
        {"HELP", HELP},
        {"IMPORT", IMPORT},
        {"EXPORT", EXPORT},
        {"VIEWS_RESTORE", VIEWS_RESTORE},
        {"DOCK_AREAS", DOCK_AREAS},
        {"TB_AREAS", TB_AREAS},
        {"ONLINE_DOCS", ONLINE_DOCS},
        {"DOCK_WIDGETS", DOCK_WIDGETS},
        {"CAD_DOCK_WIDGETS", CAD_DOCK_WIDGETS},
        {"TOOL_OPTIONS", TOOL_OPTIONS},
        {"BUILTIN_SYSTEM", BUILTIN_SYSTEM},
    };

    /*
     * Documentation container ids - the intermediate, action-less nodes of the documentation
     * tree. They are NOT group tokens: no descriptor returns one from group(), ENTRIES does not
     * list them, and nothing persists them. They live here so the tree and every later reader
     * (docs dock, PDF, validator) use one set of names instead of literals spread over files.
     */
    namespace Containers {
        inline constexpr auto BUILTIN     = "builtin";
        inline constexpr auto DRAFTING    = "drafting";
        inline constexpr auto EDITING     = "editing";
        inline constexpr auto ANNOTATIONS = "annotations";
        inline constexpr auto PRECISION   = "precision";
        inline constexpr auto DOCUMENT    = "document";
        inline constexpr auto APPLICATION = "application";
        inline constexpr auto INTERFACE   = "interface";
    }

    // Constant name of a value, or nullptr for a group that is not in the table
    // (a plugin group, typically). The pointer is to a static literal, never to
    // `value`, so it stays valid after the caller's string is gone.
    inline const char *nameOf(const char *value) {
        if (value == nullptr) {
            return nullptr;
        }
        for (const Entry &entry : ENTRIES) {
            if (std::strcmp(entry.value, value) == 0) {
                return entry.name;
            }
        }
        return nullptr;
    }

    // Value of a constant name, or nullptr when the name is unknown.
    inline const char *valueOf(const char *name) {
        if (name == nullptr) {
            return nullptr;
        }
        for (const Entry &entry : ENTRIES) {
            if (std::strcmp(entry.name, name) == 0) {
                return entry.value;
            }
        }
        return nullptr;
    }
}

#endif
