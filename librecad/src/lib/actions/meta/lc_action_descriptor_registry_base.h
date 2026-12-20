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

#ifndef LC_ACTIONDESCRIPTOR_REGISTRY_BASE_H
#define LC_ACTIONDESCRIPTOR_REGISTRY_BASE_H

#include <QList>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <initializer_list>
#include <map>
#include <memory>
#include <vector>

#include "lc_action_descriptor.h"
#include "lc_action_group_descriptor.h"


class RS_ActionInterface;
class LC_ActionContext;

/*
 * Generic registry of action descriptors: ownership and lookup of the set, the two
 * traversals of the graph the descriptor fields describe (related_actions and group),
 * and validation. Holds no concrete actions; the concrete subclass supplies them
 * through loadContent(). Keyed by the descriptor's string id() so that plugin actions
 * (without an RS2::ActionType) can be registered alongside core actions.
 *
 * Descriptors are heap-allocated by their build*() functions and owned here as
 * std::unique_ptr: a value map would copy every descriptor through the
 * LC_ActionDescriptor base and slice off the doCreateInstance() override that
 * actually builds the action.
 */
class LC_ActionDescriptorRegistryBase {
public:
    virtual ~LC_ActionDescriptorRegistryBase() = default;

    // Takes ownership of the descriptor and ignores nullptr. A later descriptor
    // with the same id() replaces the earlier one.
    void add(LC_ActionDescriptor *descriptor);
    void add(std::initializer_list<LC_ActionDescriptor *> list);
    LC_ActionDescriptor *find(const QString &key);
    const LC_ActionDescriptor *find(const QString &key) const;
    bool contains(const QString &key) const;
    QStringList keys() const;
    RS_ActionInterface *createActionInstance(const QString &key, LC_ActionContext *ctx, void *data = nullptr) const;

    void forEachToolDescriptor(std::function<void(LC_ToolActionDescriptor&)> descriptor);
    void forEachApplicationActionDescriptor(std::function<void(LC_ApplicationActionDescriptor&)> fun);
    void forEachDescriptor(std::function<void(LC_ActionDescriptor&)> fun);

    /*
     * The same two answers, asked by RS2::ActionType instead of by id: the creation path
     * of LC_ActionsHandlerFactory is driven by the type it has to build, while the set is
     * keyed by id(). findByType() returns nullptr when no descriptor serves the type.
     */
    const LC_ToolActionDescriptor *findByType(RS2::ActionType actionType) const;
    // Creates the action through the descriptor's own instantiate(); nullptr when no
    // descriptor serves the type, and also when the descriptor declines to create the
    // action for this context and payload (a layer toggle without a layer, for instance).
    RS_ActionInterface *createActionInstance(RS2::ActionType actionType, LC_ActionContext *ctx,
                                       void *data = nullptr) const;

    /*
     * The two traversals the descriptor fields exist for: the neighbours a
     * descriptor's `related_actions` names, in the stored order, and the members of
     * one `group`. Both skip what does not resolve - a descriptor set is a reading
     * aid, so a stale id or an unknown group must not fail the caller; validate()
     * reports them instead. Read-only on purpose: a descriptor is owned here, and a
     * caller that wants to change one takes it from the non-const find() first.
     */
    QList<const LC_ActionDescriptor *> relatedOf(const QString &key) const;
    QStringList keysInGroup(const QString &group) const;

    /*
     * The documentation tree of groups: one node per group the reader sees, nested where
     * the documentation nests it. It is a separate structure from the descriptor set and
     * is filled before the actions, because a consumer asks "which actions belong to this
     * node and to everything below it" and needs the tree to be complete first.
     *
     * A node maps to descriptors through its token: the members of a node are the
     * descriptors whose group() equals that token. A node without a token (a container)
     * owns nothing and only groups other nodes. The two questions are independent - View
     * carries six actions *and* owns "Views Restore" - so actionsOfGroup() and
     * childGroups() never imply one another.
     */
    // Takes ownership of the node and ignores nullptr.
    void addGroup(LC_ActionGroupDescriptor *group);
    void addGroups(std::initializer_list<LC_ActionGroupDescriptor *> groups);

    const LC_ActionGroupDescriptor *findGroup(const QString &id) const;
    const LC_ActionGroupDescriptor *findGroupByToken(const QString &token) const;

    QStringList groupIds() const;                                            // declaration order
    QList<const LC_ActionGroupDescriptor *> rootGroups() const;               // declaration order
    QList<const LC_ActionGroupDescriptor *> childGroups(const QString &parentId) const;  // declaration order

    /*
     * Every node in declaration order, containers included - what a caller that creates one
     * runtime group per node needs, rather than the nested view the docs dock asks for. The
     * order is the content file's, because that is what decides the insertion order of the
     * groups in LC_ActionGroupManager, which the menus and the customization tree read back.
     * Nested nodes therefore arrive interleaved with their parents, which is exactly how the
     * parents are matched to their children: by parentId(), not by position.
     */
    QList<const LC_ActionGroupDescriptor *> groupDescriptors() const;

    /*
     * The nodes that carry a token, in declaration order: exactly the ones that become one
     * runtime LC_ActionGroup, so this is the list createActionGroups() takes. It filters on
     * isContainer() rather than on the kind of node, because the two cannot disagree - a node
     * is a container exactly when it has no token, and only a token-bearing node may be the
     * group() of a descriptor.
     */
    QList<const LC_ActionGroupDescriptor *> leafGroups() const;

    QStringList groupPath(const QString &id) const;   // root .. node ids, empty if unknown
    int groupDepth(const QString &id) const;          // roots are 0, -1 if unknown

    QStringList actionsOfGroup(const QString &id) const;      // descriptor ids, id order; {} for containers
    QStringList actionsOfGroupTree(const QString &id) const;   // own actions then descendants, tree order
    bool isGroupEmpty(const QString &id) const;                // actionsOfGroupTree(id).isEmpty()

    /*
     * Everything wrong with the tree: each node's own validate() plus the checks only the
     * whole tree can make - a duplicate id, an unknown parentId, a cycle, and a token
     * claimed by more than one node. A node that carries a token may have children; that
     * is the documented shape of View, File, Tools and Help, not a fault.
     *
     * It does not check ids or tokens against LC_GroupNames: that header is UI-layer and
     * this registry is not. The content file's debug asserts and
     * tools/validate_action_docs.py --groups own that comparison.
     */
    QStringList validateGroups() const;

    // Everything wrong with one descriptor: its own validate() plus the checks only
    // the whole set can make - every related id resolves and names it back.
    QStringList validate(const QString &key) const;

    void populate();

protected:
    virtual void loadContent() = 0;

private:
    QStringList actionsOfGroupTree(const QString &id, int depth) const;
    // Unknown parentId and parentId cycles: one message per node, because the parentId that
    // is wrong belongs to that node.
    void checkGroupParent(const LC_ActionGroupDescriptor *group, QStringList &errors) const;

    std::map<QString, std::unique_ptr<LC_ActionDescriptor>> m_descriptors;
    std::vector<std::unique_ptr<LC_ActionGroupDescriptor>> m_groups;  // keeps declaration order
    std::map<QString, std::size_t> m_groupIndex;                      // id -> index
    std::map<QString, std::size_t> m_groupTokenIndex;                 // token -> index
    bool m_loaded = false;
};



#endif // LC_ACTIONDESCRIPTOR_REGISTRY_BASE_H
