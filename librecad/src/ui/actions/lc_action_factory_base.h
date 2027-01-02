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

#ifndef LC_ACTIONFACTORYBASE_H
#define LC_ACTIONFACTORYBASE_H

#include <QObject>

#include "lc_appwindowaware.h"
#include "rs.h"

class LC_ActionDescriptorRegistryBase;
class LC_ActionGroupManager;
class LC_ActionGroupDescriptor;
class QActionGroup;
class QAction;
class QG_ActionHandler;
class LC_ActionDescriptor;

class LC_ActionFactoryBase : public QObject, public LC_AppWindowAware{
    Q_OBJECT
public:
    LC_ActionFactoryBase(QC_ApplicationWindow* parent, QG_ActionHandler* actionHandler, LC_ActionDescriptorRegistryBase* registry);

    LC_ActionDescriptorRegistryBase* getActionDescriptorRegistry() {return m_actionDescriptorRegistry.get();}

    ~LC_ActionFactoryBase() override = default;

protected:
    void fillActionContainer(LC_ActionGroupManager* agm, bool useTheme);
    void registerApplicationActionDescriptors(LC_ActionGroupManager* agm, QMap<QString, QAction*>& map);
    void registerToolActionDescriptors(LC_ActionGroupManager* agm, QMap<QString, QAction*>& map);
    void updateActionByCapabilities(QAction* action, LC_ActionDescriptor& desc);
    /*
     * Runs the descriptor's own setup hook on the QAction that was just created for it:
     * the entry's checked state, a sibling it drives or a property it carries are all
     * described by the descriptor, so nothing here knows a single action by name.
     */
    void applyActionSetup(const LC_ActionDescriptor& desc, QAction* action, const QMap<QString, QAction*>& actions) const;

    /*
     * Creates the empty QAction for one descriptor row: label, icon, description, object
     * name, group membership and the entry in the action map. Wiring, capabilities and
     * state are applied by the caller from the descriptor the row came from.
     */
    QAction* justCreateAction(QMap<QString, QAction*>& actionsMap, QString name, const QString& text, const QString iconName,
                              QActionGroup* parent, const QString& description = QString()) const;
    void addActionsToMainWindow(const QMap<QString, QAction *> &map) const;
    /*
     * The same path driven by the group descriptors of the content file: one LC_ActionGroup
     * per node that carries a token, in the order the list gives it. The caller filters - the
     * registry's leafGroups() is that filter - so a node without a token never reaches this
     * function. The parentId of a node plays no part here either: the manager keys its groups
     * by name and the factory table it replaces is flat, so nesting stays a property of the
     * documentation.
     */
    void createActionGroups(const QList<const LC_ActionGroupDescriptor*>& actionGroups, LC_ActionGroupManager* actionGroupManager) const;

    QG_ActionHandler* m_actionHandler = nullptr;
    bool m_usingTheme = false;

    std::unique_ptr<LC_ActionDescriptorRegistryBase> m_actionDescriptorRegistry;
};

#endif
