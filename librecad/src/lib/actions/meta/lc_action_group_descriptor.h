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

#ifndef LC_ACTIONGROUP_DESCRIPTOR_H
#define LC_ACTIONGROUP_DESCRIPTOR_H

#include <QFlags>
#include <QList>
#include <QString>
#include <QStringList>

/*
 * The runtime policy of a group node, packed into one flag set the way LC_ActionDescriptor
 * packs LC_ActionCapabilities. A node that carries a token states them at construction; a
 * container states ActionGroupNone, the flag set's named zero, because no runtime group is
 * created for it.
 */
enum LC_ActionGroupCapabilityFlag {
    ActionGroupNone                    = 0,
    ActionGroupToolGroup               = 1,   // a tool group: the entries are tools, not window toggles
    ActionGroupShortcutConfigurable    = 2,   // its shortcuts may be edited in the settings
    ActionGroupToolbarMenuConfigurable = 4,   // it takes part in toolbar/menu customization
};
Q_DECLARE_FLAGS(LC_ActionGroupCapabilities, LC_ActionGroupCapabilityFlag)
Q_DECLARE_OPERATORS_FOR_FLAGS(LC_ActionGroupCapabilities)

/*
 * One node of the group tree. Three independent properties decide its behaviour:
 *
 * - kind: a node is a container when token() is empty - it only groups other nodes and
 *   maps to no runtime group; it is a group when token() equals an LC_GroupNames value,
 *   and then the descriptors whose group() equals that token are its members;
 * - nesting: any node may have children, including a node that already carries a token
 *   (the View group owns actions *and* the "Views Restore" node, the File group owns
 *   Import and Export). So isContainer() says nothing about the number of children.
 * - policy: a node with a token carries what a runtime group needs besides its text -
 *   the LC_ActionGroupCapabilities flag set and the persisted menu token. They describe the
 *   node, never its children, and a container carries ActionGroupNone because nothing creates a
 *   runtime group for it.
 *
 * The kind of a node is the constructor it is built with: six arguments make a group, three
 * make a container, and the two argument counts do not overlap - a group row cannot turn into
 * a container by leaving a field out. isContainer() stays derived from token() all the same,
 * because a stored kind flag could disagree with it.
 *
 * A value type, not a QObject: the registry owns instances through std::unique_ptr and
 * only reads them afterwards. Copying stays enabled - the content file's container() and
 * attach() helpers copy a caller's row into an owned node - and there is no virtual method to
 * slice away. Everything is inline here, which is also why this header is deliberately absent
 * from the build files - the directory holds header-only declarations only.
 *
 * Cross-node faults - a duplicate id, an unknown parentId, a cycle, a token claimed twice -
 * belong to LC_ActionDescriptorRegistryBase::validateGroups(), exactly as
 * LC_ActionDescriptor::validate() keeps to the faults one descriptor can see by itself.
 */
class LC_ActionGroupDescriptor {
public:
    /*
     * A group: a node that carries an LC_GroupNames token and therefore becomes one runtime
     * LC_ActionGroup. The arguments are an ActionGroupInfo row in that row's order - token,
     * title, description, icon, the capabilities flag set, then the menu key - so the two tables
     * can be read side by side. None of them is defaulted: a row that left a field out would
     * inherit a policy instead of stating it, and the argument count is what tells a group row
     * from a container declaration.
     *
     * The three policy booleans of an ActionGroupInfo row are one LC_ActionGroupCapabilities
     * value here, exactly as LC_ActionDescriptor keeps its LC_ActionCapabilities: the flag type
     * is the single record of how the runtime group behaves, and the isXxx() getters below read
     * one flag each.
     *
     * `menuToken` may be empty, meaning "derive it": resolveMenuToken() then stores
     * "Menu:" + the id with its first letter capitalised - the key LC_ActionGroup builds for an
     * empty token. Resolving it here keeps the rule in one place and leaves the runtime
     * constructor nothing to derive.
     */
    LC_ActionGroupDescriptor(const QString &token, const QString &title, const QString &description,
                             const QString &icon, const LC_ActionGroupCapabilities capabilities,
                             const QString &menuToken)
        : m_id(token),
          m_token(token),
          m_title(title),
          m_description(description),
          m_icon(icon),
          m_capabilities(capabilities) {
        resolveMenuToken(menuToken);
    }

    /*
     * A container: a node that only groups other nodes, so it is named by an
     * LC_GroupNames::Containers id instead of a token and carries no icon, no policy and no menu
     * key - nothing creates a runtime group for it. Three arguments against the six above, so
     * no call can mean both kinds.
     */
    LC_ActionGroupDescriptor(const QString &containerId, const QString &title, const QString &description, const QString& icon)
        : m_id(containerId),
          m_title(title),
          m_description(description),
          m_icon(icon){}

    const QString &id() const { return m_id; }
    const QString &title() const { return m_title; }        // already translated by the content file
    const QString &token() const { return m_token; }
    const QString &parentId() const { return m_parentId; }  // empty for a root
    const QString &description() const { return m_description; }
    const QString &icon() const { return m_icon; }          // ":/icons/...", empty where the group has none
    bool isToolGroup() const { return m_capabilities.testFlag(ActionGroupToolGroup); }
    bool isShortcutConfigurable() const { return m_capabilities.testFlag(ActionGroupShortcutConfigurable); }
    bool isToolbarMenuConfigurable() const { return m_capabilities.testFlag(ActionGroupToolbarMenuConfigurable); }
    // The whole policy as one flag set, the same shape a caller reads from LC_ActionDescriptor.
    LC_ActionGroupCapabilities capabilities() const { return m_capabilities; }
    const QString &menuToken() const { return m_menuToken; }  // resolved: never empty for a group

    /*
     * The parent, set by the content file's container() and attach() helpers on the copy they
     * make. A node knows its parent, never its children, and the id written is the id of the node
     * the row is hung under, so the two cannot disagree - the helpers assert that such a node
     * exists, and validateGroups() reports one that does not. Empty means a root; setting it
     * touches neither the node's own token nor its policy.
     */
    void setParentId(const QString &parentId) { m_parentId = parentId; }

    /*
     * Children are added by the content file, not here: container() takes the rows that follow a
     * node and attach() the rows the factory lists elsewhere, and both copy the row, set its
     * parentId and append the copy to the caller's flat list. A node keeps no child list of its
     * own - the declaration order of that list is the tree, which is also the order the runtime
     * groups are created in.
     */

    // A container is a node without a token: it groups other nodes and owns no action.
    bool isContainer() const { return m_token.isEmpty(); }

    // Everything wrong with one node on its own, prefixed with the field name. The
    // messages are shaped like LC_ActionDescriptor::validate() ones, so a caller can
    // print the result of both without reformatting.
    QStringList validate() const {
        QStringList errors;
        if (m_id.isEmpty()) {
            errors.append(QStringLiteral("id: empty"));
        } else if (containsWhitespace(m_id)) {
            errors.append(QStringLiteral("id: \"%1\" contains whitespace").arg(m_id));
        }
        if (m_title.isEmpty()) {
            errors.append(QStringLiteral("title: empty"));
        }
        if (!m_token.isEmpty() && containsWhitespace(m_token)) {
            errors.append(QStringLiteral("token: \"%1\" contains whitespace").arg(m_token));
        }
        // The menu key is persisted in the settings, so its prefix is a format, not a
        // preference: resolveMenuToken() builds it as "Menu:" + the capitalised id, and a
        // hand-written key has to look the same or the two kinds stop being readable alike.
        if (!m_menuToken.isEmpty() && !m_menuToken.startsWith(QStringLiteral("Menu:"))) {
            errors.append(QStringLiteral("menuToken: \"%1\" does not start with \"Menu:\"").arg(m_menuToken));
        }
        return errors;
    }

private:
    /*
     * The persisted menu key: the one a row spells out, or "Menu:" + the id with its first
     * letter capitalised. That derivation is exactly what LC_ActionGroup does when it is
     * handed an empty token, so both tables persist the same key - but it now happens here,
     * once, at construction, instead of in every consumer.
     */
    void resolveMenuToken(const QString &value) {
        if (!value.isEmpty()) {
            m_menuToken = value;
            return;
        }
        QString capitalised = m_id;
        if (!capitalised.isEmpty()) {
            capitalised[0] = capitalised.at(0).toUpper();
        }
        m_menuToken = QStringLiteral("Menu:") + capitalised;
    }

    // A group id and a group token are identifiers, quoted verbatim by the validator and
    // by the docs tooling, so a space inside one of them is always a mistake.
    static bool containsWhitespace(const QString &value) {
        for (const QChar character : value) {
            if (character.isSpace()) {
                return true;
            }
        }
        return false;
    }

    // The order the two constructors fill these in, and therefore their declaration order.
    QString m_id;
    QString m_token;          // empty for a container, equal to m_id for a group
    QString m_title;
    QString m_description;
    QString m_icon;
    QString m_parentId;       // set by setParentId(); empty means a root
    // The runtime policy of a node with a token, packed into one flag set (the LC_ActionDescriptor
    // pattern). The six-argument constructor always sets it, so this initialiser is only what the
    // three-argument one leaves behind: ActionGroupNone, because a container creates no runtime
    // group. Stating the zero keeps "a node with a token states its policy, a container states
    // none" true of the member itself and not just of the flag type.
    LC_ActionGroupCapabilities m_capabilities = ActionGroupNone;
    QString m_menuToken;      // resolved by resolveMenuToken(); never empty for a group
};

#endif // LC_ACTIONGROUP_DESCRIPTOR_H
