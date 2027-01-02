/*******************************************************************************
 *
 This file is part of the LibreCAD project, a 2D CAD program

 Copyright (C) 2024 LibreCAD.org
 Copyright (C) 2024 sand1024

 This program is free software; you can redistribute it and/or
 modify it under the terms of the GNU General Public License
 as published by the Free Software Foundation; either version 2
 of the License, or (at your option) any later version.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this program; if not, write to the Free Software
 Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 ******************************************************************************/

#include "lc_action_factory_base.h"

#include <QActionGroup>

#include "lc_action.h"
#include "lc_action_group.h"
#include "lc_action_group_descriptor.h"
#include "lc_action_group_manager.h"
#include "lc_action_descriptor_registry_base.h"
#include "qc_applicationwindow.h"
#include "qg_actionhandler.h"

LC_ActionFactoryBase::LC_ActionFactoryBase(QC_ApplicationWindow* parent, QG_ActionHandler* actionHandler, LC_ActionDescriptorRegistryBase* registry)
    : QObject(parent), LC_AppWindowAware(parent), m_actionHandler(actionHandler), m_actionDescriptorRegistry{registry} {
}

void LC_ActionFactoryBase::registerToolActionDescriptors(LC_ActionGroupManager* agm, QMap<QString, QAction*>& actionsMap) {
    m_actionDescriptorRegistry->forEachToolDescriptor([agm, &actionsMap, this](LC_ToolActionDescriptor& desc) {
         QString groupName = desc.getGroup();
         auto parentGroup = agm->getGroupByName(groupName);
         QAction* action = justCreateAction(actionsMap, desc.id(), desc.getDisplayName(), desc.getIcon(), parentGroup, desc.getDescription());
         QG_ActionHandler* capturedHandler = m_actionHandler;
         auto actionType = desc.actionType();
         connect(action, &QAction::triggered, capturedHandler, [ capturedHandler, actionType](bool) {
               capturedHandler->setCurrentAction(actionType);
           });
         LC_ActionGroupManager::associateQActionWithActionType(action, actionType);

         updateActionByCapabilities(action, desc);
         applyActionSetup(desc, action, actionsMap);
    });
}

void LC_ActionFactoryBase::registerApplicationActionDescriptors(LC_ActionGroupManager* agm, QMap<QString, QAction*>& actionsMap) {
    m_actionDescriptorRegistry->forEachApplicationActionDescriptor([agm, &actionsMap, this](LC_ApplicationActionDescriptor& desc) {
        const QString groupName = desc.getGroup();
        auto parentGroup = agm->getGroupByName(groupName);
        QAction* action = justCreateAction(actionsMap, desc.id(), desc.getDisplayName(), desc.getIcon(), parentGroup, desc.getDescription());
        updateActionByCapabilities(action, desc);

        // the capability picks the signal: an entry that keeps a state listens to toggled,
        // every other entry to triggered
        const bool toggled = desc.capabilities().testFlag(ActionToggled);

        if (const auto& handler = desc.applicationHandler(); handler != nullptr) {
            if (m_appWin == nullptr) {
                return;
            }
            // the connection ends with the window, which is what the handler needs to reach
            const auto invoke = [handler, w = m_appWin](bool checked) {
                handler(w, checked);
            };
            if (toggled) {
                connect(action, &QAction::toggled, m_appWin, invoke);
            }
            else {
                connect(action, &QAction::triggered, m_appWin, invoke);
            }
        }
        else if (const auto& handler = desc.standaloneHandler(); handler != nullptr) {
            // no window is involved, so the action itself is the context object
            const auto invoke = [handler](bool checked) {
                handler(checked);
            };
            if (toggled) {
                connect(action, &QAction::toggled, invoke);
            }
            else {
                connect(action, &QAction::triggered, invoke);
            }
        }

        // capabilities and handler are in place; whatever the entry still needs - a state
        // it mirrors, a sibling it drives, a property - is the descriptor's setup hook
        applyActionSetup(desc, action, actionsMap);
    });
}

void LC_ActionFactoryBase::applyActionSetup(const LC_ActionDescriptor& desc, QAction* action,
                                        const QMap<QString, QAction*>& actions) const {
    const auto& setup = desc.actionSetup();
    if (setup) {
        setup(m_appWin, action, actions);
    }
}

void LC_ActionFactoryBase::updateActionByCapabilities(QAction* action, LC_ActionDescriptor& desc) {
    auto actionCapabilities = desc.capabilities();
    action->setCheckable(actionCapabilities.testFlag(ActionCheckable));

    if (actionCapabilities.testFlag(ActionShortcutNonEditable)) {
        action->setProperty(LC_ShortcutInfo::PROPERTY_ACTION_SHORTCUT_CONFIGURABLE, false);
    }
    if (actionCapabilities.testFlag(ActionProhibitedInMainMenu)) {
        LC_ActionKeys::setProhibitedForMainMenu(action);
    }
    if (actionCapabilities.testFlag(ActionProhibitedInContextMenu)) {
        LC_ActionKeys::setProhibitedForContextMenu(action);
    }

    if (actionCapabilities.testFlag(ActionProhibitedInToolbar)) {
        LC_ActionKeys::setProhibitedForToolbar(action);
    }

    if (actionCapabilities.testFlag(ActionExcludedFromRecentMenu)) {
        action->setProperty(LC_ActionNames::PropertyExcludeFromRecent, true);
    }

    // Print-preview availability is opt-in: every descriptor-backed action that does not
    // request it stays enabled for normal work and is disabled while a print preview is open.
    if (!actionCapabilities.testFlag(ActionAvailableInPrintPreview) && m_appWin != nullptr) {
        m_appWin->m_actionsToDisableInPrintPreviewList.append(action);
    }
}

QAction* LC_ActionFactoryBase::justCreateAction(QMap<QString, QAction*>& actionsMap, const QString name, const QString& text,
                                                const QString iconName, QActionGroup* parent,
                                                const QString& description) const {
    auto* action = new LC_Action(text, parent);
    if (iconName != nullptr) {
        action->setIcon(QIcon(iconName));
    }
    if (!description.isEmpty()) {
        action->setDescription(description);
    }
    action->setObjectName(name);
    action->setIconVisibleInMenu(true);
    action->setActionGroup(parent);
    actionsMap.insert(name, action);
    return action;
}

void LC_ActionFactoryBase::addActionsToMainWindow(const QMap<QString, QAction*>& map) const {
    // add actions to the main window to ensure that shortcuts for them will be invoked - even if the action is not visible.
    // without this, pressing shortcut for the action that is not visible does not activate the action
    for (const auto& a : map) {
        // filter actions that could be created for system built-
        auto property = a->property(LC_ActionKeys::PROP_DATA_ONLY_ACTION);
        if (property.isValid()) {
           bool dataOnly = property.toBool();
           if (dataOnly) {
               continue;
           }
        }
        m_appWin->addAction(a);
    }
}

void LC_ActionFactoryBase::createActionGroups(const QList<const LC_ActionGroupDescriptor*>& actionGroups,
                                              LC_ActionGroupManager* actionGroupManager) const {
    for (const LC_ActionGroupDescriptor* groupInfo : actionGroups) {
        // The list handed in is leafGroups(): it holds only nodes that carry a token, so every
        // entry here becomes exactly one runtime group. A null entry would be a caller bug and
        // is skipped instead of being dereferenced.
        if (groupInfo == nullptr) {
            continue;
        }
        /*
         * The id is the LC_GroupNames value, which is what the manager keys its groups by, and
         * the menu token arrives resolved: the descriptor stores "Menu:" + the capitalised id
         * when the content file leaves it empty, so nothing is derived here.
         */
        const auto group = new LC_ActionGroup(actionGroupManager, groupInfo->id(), groupInfo->title(),
                                              groupInfo->description(), groupInfo->icon(),
                                              groupInfo->menuToken());
        group->setActionMappingsMayBeConfigured(groupInfo->isShortcutConfigurable());
        group->setToolbarMenuConfigurable(groupInfo->isToolbarMenuConfigurable());
        actionGroupManager->addActionGroup(groupInfo->id(), group, groupInfo->isToolGroup());
    }
}

void LC_ActionFactoryBase::fillActionContainer(LC_ActionGroupManager* agm, const bool useTheme){
    m_usingTheme = useTheme;
    QMap<QString, QAction*>& actionMap = agm->getActionsMap();
    registerToolActionDescriptors(agm, actionMap);
    registerApplicationActionDescriptors(agm, actionMap);
}
