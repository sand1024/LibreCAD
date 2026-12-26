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

#ifndef LC_STRUCTURED_DOC_GROUP_IDS_H
#define LC_STRUCTURED_DOC_GROUP_IDS_H

/*
 * The group ids of the structured manual, in one place.
 *
 * They exist for the same reason LC_GroupNames does: a topic names its parent group and the
 * group names its own id, and the two must agree. A literal in each file would compile either
 * way and would only be noticed as a detached page at run time - the parent would simply not
 * resolve, and validate() would report it in the debug log rather than at the point of the typo.
 *
 * The values are also the group page ids once LC_StructuredDocRegistryBase::groupPageId() adds
 * the "guide-group:" prefix, so they must stay free of ':' and whitespace.
 */
namespace LC_StructuredDocGroupIds {
    /*
     * The books, in shelf order: the home page lists them as cards.
     *
     * A book is a guide group like any other; what makes it a book is only that it is a root
     * whose children are chapters, and that nothing links to it from a topic.
     */
    inline constexpr auto GETTING_STARTED = "getting-started";
    inline constexpr auto COMMAND_LINE_MODE = "command-line-mode";
    inline constexpr auto TOOLS = "tools";
    inline constexpr auto TOOLS_REFERENCE = "tools-reference";
    inline constexpr auto UI_AND_SETTINGS = "ui-and-settings";

    // Chapters. They are guide groups too, and only the book level is special by convention.
    inline constexpr auto DRAWING_FILES = "drawing-files";
    inline constexpr auto DRAWING_DOCUMENTS = "drawing-documents";
    inline constexpr auto SPECIFYING_POINT = "specifying-point";
    inline constexpr auto SNAPPING = "snapping";
}

#endif
