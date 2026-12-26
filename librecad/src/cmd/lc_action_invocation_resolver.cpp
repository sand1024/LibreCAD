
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

#include "lc_action_invocation_resolver.h"

#include <QAction>
#include <QKeySequence>
#include <QVariant>

#include "lc_action.h"
#include "lc_action_descriptor.h"
#include "lc_action_descriptor_registry_base.h"
#include "lc_action_group_manager.h"
#include "lc_command_manager.h"

namespace {
    // The property LC_ActionGroupManager::associateQActionWithActionType() writes and
    // getActionByType() reads back; there is no named constant for it, so it is spelled once
    // here rather than in every caller.
    constexpr const char *PROP_ACTION_TYPE = "RS2:actionType";
}

LC_ActionInvocationResolver::LC_ActionInvocationResolver(LC_ActionGroupManager *actionGroupManager,
                                                        const LC_CommandManager *commandManager,
                                                        const LC_ActionDescriptorRegistryBase *registry)
    : m_actionGroupManager(actionGroupManager),
      m_commandManager(commandManager),
      m_registry(registry) {
}

void LC_ActionInvocationResolver::fillDescriptorText(LC_ActionInvocationDescriptor &result,
                                                     const RS2::ActionType actionType) const {
    if (m_registry == nullptr) {
        return;
    }
    // The registry is the documentation source; it may know the action even when the factory
    // has not built a QAction for it (a descriptor without a menu entry).
    const LC_ActionDescriptor *descriptor = m_registry->findByType(actionType);
    if (descriptor == nullptr) {
        return;
    }
    result.actionId = descriptor->id();
    result.title = descriptor->ui().displayName;
}


void LC_ActionInvocationResolver::fillShortcut(LC_ActionInvocationDescriptor &result, const QAction *action) const {
    if (action == nullptr) {
        return;
    }
    result.hasQAction = true;
    /*
     * A non-configurable shortcut carries its own display text, because the key sequence alone
     * would advertise a binding the user cannot rebind; that text is what the menus show and
     * therefore what the documentation has to show too.
     */
    const QVariant customText = action->property(LC_ActionKeys::PROP_CUSTOM_SHORTCUT_TEXT);
    if (customText.isValid() && !customText.toString().isEmpty()) {
        result.shortcutText = customText.toString();
    } else {
        result.shortcutText = action->shortcut().toString(QKeySequence::NativeText);
    }
    result.shortcutIsReadOnly = action->property(LC_ActionKeys::PROP_READ_ONLY_SHORTCUT).toBool();
}

void LC_ActionInvocationResolver::fillTriggers(LC_ActionInvocationDescriptor &result,
                                               const RS2::ActionType actionType) const {
    if (m_commandManager == nullptr) {
        return;
    }
    /*
     * The command manager already holds exactly what the active command scheme registered for
     * the action, with collisions between actions resolved the same way the command line and the
     * customization dialogs resolve them. Reading it here keeps the documentation in sync with
     * the applied aliases instead of recomputing them from the scheme definition.
     */
    result.commandAliases = m_commandManager->getCommandsForAction(actionType);
    result.command = m_commandManager->getCommandForAction(actionType);
    const QString keycode = m_commandManager->getKeycodeForAction(actionType);
    // Falling back to the command is deliberate: an action without a short alias is still typed,
    // just under its full name, and a reader asking "what do I type" should get an answer.
    result.keycode = keycode.isEmpty() ? result.command : keycode;
}

LC_ActionInvocationDescriptor LC_ActionInvocationResolver::resolve(const RS2::ActionType actionType) const {
    LC_ActionInvocationDescriptor result;
    result.actionType = actionType;
    fillDescriptorText(result, actionType);
    fillShortcut(result, m_actionGroupManager == nullptr ? nullptr : m_actionGroupManager->getActionByType(actionType));
    fillTriggers(result, actionType);
    return result;
}

LC_ActionInvocationDescriptor LC_ActionInvocationResolver::resolve(const LC_ActionDescriptor &descriptor) const {
    // A descriptor without a type (an application action) has nothing to resolve by type:
    // `fillTriggers()` would only ask the command manager about ActionNone, which never has
    // an entry. The id is the key the main-window factory registered the QAction under, so
    // that is where the default shortcut and its read-only flag come from.
    LC_ActionInvocationDescriptor result;
    if (descriptor.isToolDescriptor()) {
        RS2::ActionType actionType = (static_cast<const LC_ToolActionDescriptor&>(descriptor)).actionType();
        result = resolve(actionType);
        bool supportsCommandLine = descriptor.capabilities().testFlag(ActionInvocableViaCommandLine);
        result.supportsCommand = supportsCommandLine;
    }
    else {
        result.actionType = RS2::ActionNone;
        fillShortcut(result, m_actionGroupManager == nullptr
                             ? nullptr
                             : m_actionGroupManager->getActionByName(descriptor.id()));
        result.supportsCommand = false;
    }
    // The descriptor handed in is the freshest source of the two text fields, and the only source
    // for a descriptor whose type is ActionNone.
    result.actionId = descriptor.id();
    result.title = descriptor.ui().displayName;
    return result;
}

LC_ActionInvocationDescriptor LC_ActionInvocationResolver::resolve(const QAction *action) const {
    if (action == nullptr) {
        return {};
    }
    LC_ActionInvocationDescriptor result;
    const QVariant typeProperty = action->property(PROP_ACTION_TYPE);
    if (typeProperty.isValid()) {
        result = resolve(typeProperty.value<RS2::ActionType>());
    } else {
        // Without a type there is nothing to look up, but the label is still worth keeping.
        result.title = action->text().remove('&').trimmed();
    }
    // The QAction the caller holds wins over the one looked up by type: it is the one on screen.
    fillShortcut(result, action);
    return result;
}
