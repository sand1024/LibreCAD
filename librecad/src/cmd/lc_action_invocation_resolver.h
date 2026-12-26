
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

#ifndef LC_ACTION_INVOCATION_RESOLVER_H
#define LC_ACTION_INVOCATION_RESOLVER_H

#include <QString>

#include "lc_action_invocation_descriptor.h"

class LC_ActionDescriptor;
class LC_ActionDescriptorRegistryBase;
class LC_ActionGroupManager;
class LC_CommandManager;
class QAction;

/*
 * Turns an action type, a descriptor or a QAction into an LC_ActionInvocationDescriptor.
 *
 * Every collaborator is injected through the constructor, so the resolver makes no static or
 * singleton calls and sees the live state of each manager at the moment resolve() runs:
 *  - LC_ActionGroupManager supplies the QAction and therefore the shortcut,
 *  - LC_CommandManager supplies the command, keycode and aliases actually registered for the
 *    action after the active command scheme was applied,
 *  - the descriptor registry supplies the documentation id and title.
 *
 * The three inputs are the three things a caller can hold: a type when it iterates the
 * registry, a descriptor when it renders documentation, and a QAction when it reacts to a
 * tool button that was already created.
 */
class LC_ActionInvocationResolver {
public:
    LC_ActionInvocationResolver(LC_ActionGroupManager *actionGroupManager,
                                const LC_CommandManager *commandManager,
                                const LC_ActionDescriptorRegistryBase *registry);

    LC_ActionInvocationDescriptor resolve(RS2::ActionType actionType) const;
    LC_ActionInvocationDescriptor resolve(const LC_ActionDescriptor &descriptor) const;
    // Convenience overload for callers that only hold the QAction they got from a tool button.
    LC_ActionInvocationDescriptor resolve(const QAction *action) const;

private:
    void fillDescriptorText(LC_ActionInvocationDescriptor &result, RS2::ActionType actionType) const;
    void fillShortcut(LC_ActionInvocationDescriptor &result, const QAction *action) const;
    void fillTriggers(LC_ActionInvocationDescriptor &result, RS2::ActionType actionType) const;

    LC_ActionGroupManager *m_actionGroupManager = nullptr;
    const LC_CommandManager *m_commandManager = nullptr;
    const LC_ActionDescriptorRegistryBase *m_registry = nullptr;
};

#endif
