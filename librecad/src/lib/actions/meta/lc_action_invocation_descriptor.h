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

#ifndef LC_ACTIONINVOCATION_DESCRIPTOR_H
#define LC_ACTIONINVOCATION_DESCRIPTOR_H

#include <QString>
#include <QStringList>

#include "rs.h"

/*
 * How an action is invoked: the shortcut, the typed command and its aliases, and the
 * descriptor that documents the action - all in one value, so a reader never has to ask
 * three unrelated managers in a particular order.
 *
 * A pure value object: it performs no lookup and holds no pointer, which is what lets a
 * dock widget, the PDF writer, the F1 help and the cheatsheet models share one answer
 * instead of re-deriving it. Everything that *does* look things up lives in
 * LC_ActionInvocationResolver (cmd/); keeping the two apart is what makes the rules
 * testable and the result copyable.
 *
 * The flags below describe what is *available*, not what the user configured: an action
 * with no command slot at all is different from one whose command was suppressed.
 */
struct LC_ActionInvocationDescriptor {
    RS2::ActionType actionType = RS2::ActionNone;
    QString actionId;                 // descriptor id; empty when no descriptor serves the type
    QString title;                    // descriptor ui().displayName, for headers

    bool hasQAction = false;          // a QAction exists, so menu/shortcut/tooltip data is available
    QString shortcutText;             // localized, e.g. "Ctrl+L"; empty when none
    bool shortcutIsReadOnly = false;

    QString command;                  // primary command name, e.g. "line"
    QString keycode;                  // typed keycode/alias, e.g. "li"
    QStringList commandAliases;       // all accepted triggers, shortest first

    bool supportsCommand = true; 

    bool hasCommand() const { return !command.isEmpty(); }
    bool hasKeycode() const { return !keycode.isEmpty(); }
    bool hasShortcut() const { return !shortcutText.isEmpty(); }
    bool isResolved() const { return !actionId.isEmpty(); }
};

#endif
