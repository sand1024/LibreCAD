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

#ifndef LC_ACTIONGROUPDESCRIPTORS_H
#define LC_ACTIONGROUPDESCRIPTORS_H

#include <QCoreApplication>
#include <QList>

class LC_ActionGroupDescriptor;

/*
 * The tree of action groups, declared as data.
 *
 * It is a single, ordered description of the same fifty-two group tokens the runtime menus use:
 * each node carries its id, its translated text, and the capability flags plus the menu key a
 * runtime LC_ActionGroup needs. Sibling position is the declaration order, and nesting is the
 * parent a container() or attach() call names - the content file's two helpers copy the row and
 * set its parent id - so a row is declared wherever the factory lists it and no variable has to
 * be held for a later nesting call.
 *
 * LC_ActionFactory::initActionGroupManager() still creates the runtime groups from its own
 * ActionGroupInfo table; the descriptor-driven call that replaces it is written out and
 * commented off beside that table, so the switch is one line and one deletion. Until then
 * the same fifty-two rows exist twice, which is why Q_DECLARE_TR_FUNCTIONS below introduces a
 * second translation context (LC_ActionGroupDescriptors) next to the factory's one.
 */
class LC_ActionGroupDescriptors {
    Q_DECLARE_TR_FUNCTIONS(LC_ActionGroupDescriptors)
public:
    /*
     * A fresh list of heap nodes, in declaration order - the order of the factory table, so
     * that a caller creating one runtime group per node keeps the insertion order the menus
     * and the customization tree already depend on. A node nested later in the file is still
     * the child of a node declared earlier; parentId(), not position, carries that relation.
     * The caller - LC_ActionDescriptorRegistry::registerActionGroups() - hands the list to
     * the registry, which takes ownership.
     */
    static QList<LC_ActionGroupDescriptor *> buildAll();
};

#endif
