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

#include "lc_action_descriptor_registry.h"

#define DEBUG_DUMP_REGISTRY

#ifdef DEBUG_DUMP_REGISTRY
#include "lc_debug_action_descriptor_registry_dumper.h"
#include "rs_debug.h"
#endif


 void LC_ActionDescriptorRegistryBase::populate() {
    if (m_loaded) {
        return;
    }
    loadContent();

#ifdef DEBUG_DUMP_REGISTRY
    LC_DebugActionDescriptorRegistryDumper dumper;
    QString error;
    if (!dumper.saveToFile(dumper.toMarkdown(*this), LC_DebugActionDescriptorRegistryDumper::defaultFilePath(), &error)) {
        LC_ERR << QString("action registry dump: %1").arg(qPrintable(error));
    }
#endif
    m_loaded = true;
}

 void LC_ActionDescriptorRegistryBase::add(LC_ActionDescriptor *descriptor) {
    if (descriptor == nullptr) {
        return;
    }
    // Read the key before handing ownership over: the value stored in the map is
    // what keeps the descriptor alive from now on.
    const QString id = descriptor->id();
    m_descriptors.insert_or_assign(id, std::unique_ptr<LC_ActionDescriptor>(descriptor));
}

 void LC_ActionDescriptorRegistryBase::add(std::initializer_list<LC_ActionDescriptor *> list) {
    for (LC_ActionDescriptor *descriptor : list) {
        add(descriptor);
    }
}

 LC_ActionDescriptor *LC_ActionDescriptorRegistryBase::find(const QString &key) {
    const auto it = m_descriptors.find(key);
    return it == m_descriptors.end() ? nullptr : it->second.get();
}

 const LC_ActionDescriptor *LC_ActionDescriptorRegistryBase::find(const QString &key) const {
    const auto it = m_descriptors.find(key);
    return it == m_descriptors.end() ? nullptr : it->second.get();
}

 bool LC_ActionDescriptorRegistryBase::contains(const QString &key) const {
    return m_descriptors.find(key) != m_descriptors.end();
}

 QStringList LC_ActionDescriptorRegistryBase::keys() const {
    QStringList result;
    for (const auto &entry : m_descriptors) {
        result.append(entry.first);
    }
    return result;
}

 RS_ActionInterface *LC_ActionDescriptorRegistryBase::createActionInstance(const QString &key,
                                                                           LC_ActionContext *ctx,
                                                                           void *data) const {
    const LC_ActionDescriptor *descriptor = find(key);
    if (descriptor != nullptr && descriptor->isToolDescriptor()) {
        const LC_ToolActionDescriptor* td = dynamic_cast<const LC_ToolActionDescriptor*>(descriptor);
        return td->createActionInstance(ctx, data);
    }
    return nullptr;
}

void LC_ActionDescriptorRegistryBase::forEachToolDescriptor(std::function<void(LC_ToolActionDescriptor&)> fun) {
     for (const auto& [key, descriptor] : m_descriptors) {
         if (descriptor) {
             if (descriptor->isToolDescriptor()) {
                 fun(dynamic_cast<LC_ToolActionDescriptor&>(*descriptor.get()));
             }
         }
     }
 }

void LC_ActionDescriptorRegistryBase::forEachApplicationActionDescriptor(std::function<void(LC_ApplicationActionDescriptor&)> fun) {
     for (const auto& [key, descriptor] : m_descriptors) {
         if (descriptor) {
             if (!descriptor->isToolDescriptor()) {
                 fun(dynamic_cast<LC_ApplicationActionDescriptor&>(*descriptor.get()));
             }
         }
     }
 }

void LC_ActionDescriptorRegistryBase::forEachDescriptor(std::function<void(LC_ActionDescriptor&)> fun) {
     for (const auto& [key, descriptor] : m_descriptors) {
         if (descriptor) {
             fun(*descriptor.get());
         }
     }
 }

RS_ActionInterface *LC_ActionDescriptorRegistryBase::createActionInstance(const RS2::ActionType actionType,
                                                                          LC_ActionContext *ctx,
                                                                          void *data) const {
    const LC_ActionDescriptor *descriptor = findByType(actionType);
    if (descriptor != nullptr) {
        const LC_ToolActionDescriptor* td = dynamic_cast<const LC_ToolActionDescriptor*>(descriptor);
        return td->createActionInstance(ctx, data);
    }
    return nullptr;
}

 const LC_ToolActionDescriptor *LC_ActionDescriptorRegistryBase::findByType(
    const RS2::ActionType actionType) const {
    // "No type" is not a lookup key: the 64 main-window descriptors register
    // RS2::ActionNone because they document a window slot rather than build an action, and
    // answering such a query with an arbitrary one of them would be worse than a miss.
    if (actionType == RS2::ActionNone) {
        return nullptr;
    }
    // Linear on purpose: the set holds one entry per documented action and the lookup
    // runs once per action the user starts, not per drawn entity.
    for (const auto &entry : m_descriptors) {
        if (entry.second->isToolDescriptor()) {
            const LC_ToolActionDescriptor* td = dynamic_cast<const LC_ToolActionDescriptor*>(entry.second.get());
            if (td->actionType() == actionType) {
                return td;
            }
        }
    }
    return nullptr;
}
//     const QString &key) const {
//     QList<const LC_ActionDescriptor *> result;
//     const LC_ActionDescriptor *descriptor = find(key);
//     if (descriptor == nullptr) {
//         return result;
//     }
//     for (const QString &id : descriptor->relatedActions()) {
//         const LC_ActionDescriptor *related = find(id);
//         if (related != nullptr && related != descriptor) {
//             result.append(related);
//         }
//     }
//     return result;
// }

 QStringList LC_ActionDescriptorRegistryBase::keysInGroup(const QString &group) const {
    QStringList result;
    // std::map keeps the entries in id order, so the answer is stable across runs.
    for (const auto &entry : m_descriptors) {
        if (entry.second->getGroup() == group) {
            result.append(entry.first);
        }
    }
    return result;
}

 QStringList LC_ActionDescriptorRegistryBase::validate(const QString &key) const {
    QStringList errors;
    const LC_ActionDescriptor *descriptor = find(key);
    if (descriptor == nullptr) {
        errors.append(QStringLiteral("%1: no descriptor with that id").arg(key));
        return errors;
    }
    errors.append(descriptor->validate());
    const QStringList &related = descriptor->relatedActions();
    for (int i = 0; i < static_cast<int>(related.size()); ++i) {
        const QString &id = related.at(i);
        // Empty, repeated and self-referencing entries are reported by the
        // descriptor itself; re-checking them here would double every message.
        if (id.isEmpty() || id == descriptor->id() || related.indexOf(id) != i) {
            continue;
        }
        const LC_ActionDescriptor *neighbour = find(id);
        if (neighbour == nullptr) {
            errors.append(QStringLiteral("related_actions[%1]: \"%2\" is not a registered descriptor")
                              .arg(i)
                              .arg(id));
        } else if (!neighbour->relatedActions().contains(descriptor->id())) {
            /*
             * The document lists are symmetric by construction (the ranking scores a
             * pair the same in both directions), so a one-way entry means one of the
             * two documents was edited by hand. Section 5.11: fix the document, not
             * this check.
             */
            errors.append(QStringLiteral("related_actions[%1]: \"%2\" does not name \"%3\" back")
                              .arg(i)
                              .arg(id)
                              .arg(descriptor->id()));
        }
    }
    return errors;
}

 void LC_ActionDescriptorRegistryBase::addGroup(LC_ActionGroupDescriptor *group) {
    if (group == nullptr) {
        return;
    }
    /*
     * The tree is declared once, with unique ids. A repeated id keeps the node that was
     * added first: silently replacing the earlier one is how a typo in the content file
     * would become invisible, so the duplicate is reported by validateGroups() instead.
     */
    const std::size_t index = m_groups.size();
    const QString id = group->id();
    const QString token = group->token();
    m_groups.emplace_back(group);
    m_groupIndex.emplace(id, index);
    // Only a node with a token maps to descriptors, so only it earns an index entry.
    if (!token.isEmpty()) {
        m_groupTokenIndex.emplace(token, index);
    }
}

 void LC_ActionDescriptorRegistryBase::addGroups(std::initializer_list<LC_ActionGroupDescriptor *> groups) {
    for (LC_ActionGroupDescriptor *group : groups) {
        addGroup(group);
    }
}

 const LC_ActionGroupDescriptor *LC_ActionDescriptorRegistryBase::findGroup(const QString &id) const {
    const auto it = m_groupIndex.find(id);
    return it == m_groupIndex.end() ? nullptr : m_groups.at(it->second).get();
}

 const LC_ActionGroupDescriptor *LC_ActionDescriptorRegistryBase::findGroupByToken(const QString &token) const {
    if (token.isEmpty()) {
        return nullptr;
    }
    const auto it = m_groupTokenIndex.find(token);
    return it == m_groupTokenIndex.end() ? nullptr : m_groups.at(it->second).get();
}

 QStringList LC_ActionDescriptorRegistryBase::groupIds() const {
    QStringList result;
    for (std::size_t i = 0; i < m_groups.size(); ++i) {
        const LC_ActionGroupDescriptor *group = m_groups.at(i).get();
        // A duplicated id resolves to the node that claimed it first, so the later ones are
        // left out here rather than listed twice.
        const auto it = m_groupIndex.find(group->id());
        if (it != m_groupIndex.end() && it->second == i) {
            result.append(group->id());
        }
    }
    return result;
}

 QList<const LC_ActionGroupDescriptor *> LC_ActionDescriptorRegistryBase::groupDescriptors() const {
    QList<const LC_ActionGroupDescriptor *> result;
    result.reserve(static_cast<int>(m_groups.size()));
    for (std::size_t i = 0; i < m_groups.size(); ++i) {
        const LC_ActionGroupDescriptor *group = m_groups.at(i).get();
        // The same rule groupIds() follows: a duplicated id resolves to the node that claimed
        // it first. Returning both would create two runtime groups under one name, which the
        // manager would then key by the same string.
        const auto it = m_groupIndex.find(group->id());
        if (it != m_groupIndex.end() && it->second == i) {
            result.append(group);
        }
    }
    return result;
}

 QList<const LC_ActionGroupDescriptor *> LC_ActionDescriptorRegistryBase::leafGroups() const {
    QList<const LC_ActionGroupDescriptor *> result;
    result.reserve(static_cast<int>(m_groups.size()));
    for (std::size_t i = 0; i < m_groups.size(); ++i) {
        const LC_ActionGroupDescriptor *group = m_groups.at(i).get();
        // The rule groupDescriptors() follows, minus the containers: a duplicated id resolves to
        // the node that claimed it first, so the later ones are dropped rather than becoming a
        // second runtime group under the same name.
        const auto it = m_groupIndex.find(group->id());
        if (it == m_groupIndex.end() || it->second != i) {
            continue;
        }
        if (!group->isContainer()) {
            result.append(group);
        }
    }
    return result;
}

/*
 * Sibling order is declaration order. The content file declares a container's children
 * together, in the order the documentation lists them, and one pass creates the runtime groups
 * in that same order - so filtering m_groups gives the reader the order the file states,
 * rather than an order spelled out a second time in a sort key.
 */
 QList<const LC_ActionGroupDescriptor *> LC_ActionDescriptorRegistryBase::rootGroups() const {
    QList<const LC_ActionGroupDescriptor *> result;
    for (const auto &group : m_groups) {
        if (group->parentId().isEmpty()) {
            result.append(group.get());
        }
    }
    return result;
}

 QList<const LC_ActionGroupDescriptor *> LC_ActionDescriptorRegistryBase::childGroups(
    const QString &parentId) const {
    QList<const LC_ActionGroupDescriptor *> result;
    if (parentId.isEmpty()) {
        // The roots are roots, not the children of one.
        return result;
    }
    for (const auto &group : m_groups) {
        if (group->parentId() == parentId) {
            result.append(group.get());
        }
    }
    return result;
}

 QStringList LC_ActionDescriptorRegistryBase::groupPath(const QString &id) const {
    QStringList path;
    const LC_ActionGroupDescriptor *group = findGroup(id);
    while (group != nullptr) {
        path.prepend(group->id());
        // A reading aid must not crash or loop on a broken tree: a missing parent stops the
        // walk, and so does a parent that already appears in the path (a cycle).
        if (group->parentId().isEmpty() || path.contains(group->parentId())) {
            break;
        }
        group = findGroup(group->parentId());
    }
    return path;
}

 int LC_ActionDescriptorRegistryBase::groupDepth(const QString &id) const {
    const QStringList path = groupPath(id);
    return path.isEmpty() ? -1 : static_cast<int>(path.size()) - 1;
}

 QStringList LC_ActionDescriptorRegistryBase::actionsOfGroup(const QString &id) const {
    const LC_ActionGroupDescriptor *group = findGroup(id);
    if (group == nullptr || group->isContainer()) {
        // A container owns no actions: it only groups nodes that do.
        return {};
    }
    return keysInGroup(group->token());
}

 QStringList LC_ActionDescriptorRegistryBase::actionsOfGroupTree(const QString &id) const {
    return actionsOfGroupTree(id, 0);
}

 QStringList LC_ActionDescriptorRegistryBase::actionsOfGroupTree(const QString &id, const int depth) const {
    QStringList result = actionsOfGroup(id);
    // validateGroups() reports a cycle; the bound keeps a broken tree from turning a reading
    // aid into a stack overflow before anyone gets to read that report.
    if (depth >= static_cast<int>(m_groups.size())) {
        return result;
    }
    for (const LC_ActionGroupDescriptor *child : childGroups(id)) {
        result.append(actionsOfGroupTree(child->id(), depth + 1));
    }
    return result;
}

 bool LC_ActionDescriptorRegistryBase::isGroupEmpty(const QString &id) const {
    return actionsOfGroupTree(id).isEmpty();
}

 void LC_ActionDescriptorRegistryBase::checkGroupParent(const LC_ActionGroupDescriptor *group,
                                                              QStringList &errors) const {
    const QString &id = group->id();
    const QString &parentId = group->parentId();
    if (findGroup(parentId) == nullptr) {
        errors.append(QStringLiteral("%1: parentId \"%2\" is not a declared group").arg(id, parentId));
        return;
    }
    // Walk up from the parent: meeting this node again, or meeting any node twice, means
    // the parentId chain is a cycle. groupPath() stops on the same condition, so the two
    // agree about what a broken tree is.
    std::map<QString, bool> visited;
    const LC_ActionGroupDescriptor *walk = findGroup(parentId);
    while (walk != nullptr) {
        if (walk->id() == id || !visited.emplace(walk->id(), true).second) {
            errors.append(QStringLiteral("%1: parentId chain forms a cycle").arg(id));
            return;
        }
        walk = walk->parentId().isEmpty() ? nullptr : findGroup(walk->parentId());
    }
}

 QStringList LC_ActionDescriptorRegistryBase::validateGroups() const {
    QStringList errors;
    std::map<QString, int> idCounts;
    std::map<QString, QString> tokenOwners;  // token -> id of the first node that claimed it
    for (const auto &group : m_groups) {
        const QString &id = group->id();
        for (const QString &issue : group->validate()) {
            errors.append(id + QStringLiteral(": ") + issue);
        }
        if (++idCounts[id] > 1) {
            errors.append(QStringLiteral("%1: id is declared more than once").arg(id));
        }
        if (!group->parentId().isEmpty()) {
            checkGroupParent(group.get(), errors);
        }
        /*
         * A container carrying a token is not a fault this method can report: isContainer()
         * *is* the emptiness of token(), so the two cannot hold at once - the content file's
         * container() asserts the same thing from the other side. What can happen is two nodes
         * claiming one token, which is checked below.
         */
        if (group->isContainer()) {
            continue;
        }
        const auto inserted = tokenOwners.emplace(group->token(), id);
        if (!inserted.second) {
            errors.append(QStringLiteral("%1: token \"%2\" is already claimed by \"%3\"")
                              .arg(id, group->token(), inserted.first->second));
        }
    }
    return errors;
}
