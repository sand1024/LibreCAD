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

#ifndef LC_STRUCTURED_DOC_REGISTRY_BASE_H
#define LC_STRUCTURED_DOC_REGISTRY_BASE_H

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <map>
#include <memory>
#include <utility>
#include <vector>

#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

#include "lc_structured_doc_descriptor.h"

/*
 * The structured-doc pages of the help browser, declared as data.
 *
 * This is the content side of LC_HelpPagesProviderStructuredDoc: the groups and the topics,
 * their hierarchy, their weights and their text. The provider turns that data into
 * LC_HelpPage instances and renders it; it no longer owns content of its own.
 *
 * The shape follows LC_ActionDescriptorRegistryBase on purpose - a header-only base with
 * heap-owned nodes, a content file overriding loadContent(), and populate() calling it once -
 * so the project has one registration pattern rather than two. The differences are the ones
 * this data needs:
 *
 *   - duplicates replace in place and are reported (the action registry keeps the first one);
 *   - nodes are stored in declaration order but handed out sorted by sortWeight(), with
 *     declaration order breaking ties;
 *   - a parent reference may name another provider's page, accepted once that page's owner
 *     declares the id through addExternalParentPageId().
 *
 * There is no instance() and no static storage: LC_HelpBrowserWidget owns one registry and
 * declares it before m_providers, so it outlives every provider that reads it.
 *
 * Storage is std::unique_ptr, so a pointer handed to a page, to the formatter or to an exporter
 * stays valid for the lifetime of the registry, whatever is registered later.
 */
class LC_StructuredDocRegistryBase {
public:
    using GroupList = QList<const LC_StructuredDocGroup*>;
    using DescriptorList = QList<const LC_StructuredDocDescriptor*>;

    LC_StructuredDocRegistryBase() = default;
    virtual ~LC_StructuredDocRegistryBase() = default;

    LC_StructuredDocRegistryBase(const LC_StructuredDocRegistryBase&) = delete;
    LC_StructuredDocRegistryBase& operator=(const LC_StructuredDocRegistryBase&) = delete;

    /*
     * Registration. Called from loadContent(), which populate() runs once.
     *
     * A bare parent id ("getting-started") is normalized to the full page id of a guide group
     * ("guide-group:getting-started"); an id that already carries a prefix is taken as written.
     * A repeated id replaces the earlier node in place - the position, and with it the
     * declaration order that breaks weight ties, stays where the first definition put it - and
     * validate() reports it. The action registry does the opposite (first wins, nothing
     * reported); the manual is content, so a later file overriding an earlier one is what a
     * content author expects.
     */
    void addGroup(LC_StructuredDocGroup group);
    void addGroups(const QList<LC_StructuredDocGroup>& groups);
    void addGroups(std::initializer_list<LC_StructuredDocGroup> groups);
    void addDescriptor(LC_StructuredDocDescriptor descriptor);
    void addDescriptors(const QList<LC_StructuredDocDescriptor>& descriptors);
    void addDescriptors(std::initializer_list<LC_StructuredDocDescriptor> descriptors);

    /*
     * The page ids owned by another provider that a page of this registry may name as its
     * parent - "group:snap" for an action group page, the built-in shortcuts page, and so on.
     * Declare them before populate(): validate() compares every parent id it sees against this
     * set, and would otherwise report a valid cross-provider parent as unknown.
     *
     * Declaring is per use, and the declaring file derives the id from the owning provider
     * (LC_HelpPagesProviderActions::groupPageId(), LC_HelpPagesProviderBuiltinShortcuts::pageId())
     * rather than spelling it out, so the format of another provider's page id has one definition.
     */
    void addExternalParentPageId(const QString& pageId);
    QStringList externalParentPageIds() const;

    // Idempotent: a second call does nothing, so a caller that is unsure may call it twice.
    void populate();

    GroupList groups() const;              // sortWeight ascending, ties in declaration order
    DescriptorList descriptors() const;    // same order
    QStringList groupIds() const;
    QStringList descriptorIds() const;

    const LC_StructuredDocGroup* findGroup(const QString& groupId) const;
    const LC_StructuredDocDescriptor* findDescriptor(const QString& docId) const;

    GroupList childGroups(const QString& parentPageId) const;
    DescriptorList childDescriptors(const QString& parentPageId) const;
    GroupList rootGroups() const;                  // parentPageId() empty
    DescriptorList rootDescriptors() const;        // parentPageId() empty

    // Topics under a group page, its subgroups included: the "N topics" count of the home page.
    int countTopicsInGroupTree(const QString& groupPageId) const;

    /*
     * Everything wrong with the stored content: the reports collected while registering, plus
     * one message per fault found in a group, a topic, a section or a block. Messages are
     * developer diagnostics - plain QStringLiteral(), no tr() - meant for the debug log (the
     * factory prints them through LC_ERR), never for the reader of the manual.
     */
    QStringList validate() const;

    // Page ids of this provider. The formatter derives section anchors as
    // "<docId>-sec-<sectionId>", so a topic id is also part of every anchor id it contains.
    static QString groupPageId(const QString& groupId);
    static QString topicPageId(const QString& docId);
    // "getting-started" -> "guide-group:getting-started"; prefixed and empty ids are returned
    // unchanged.
    static QString normalizeParentPageId(const QString& parentPageId);

protected:
    // The content file: register every group, then every topic. Runs once, from populate().
    virtual void loadContent() = 0;

private:
    void buildIndexes() const;
    void checkParentPageId(const QString& ownerKind, const QString& ownerId, const QString& parentPageId,
                           QStringList& errors) const;
    void checkGroupParentChain(const LC_StructuredDocGroup& group, QStringList& errors) const;
    QStringList validateGroup(const LC_StructuredDocGroup& group) const;
    QStringList validateDescriptor(const LC_StructuredDocDescriptor& descriptor) const;
    void validateSections(const QString& ownerKind, const QString& ownerId,
                          const QList<LC_StructuredDocSection>& sections,
                          QStringList& errors) const;
    QStringList validateSection(const QString& ownerKind, const QString& ownerId,
                                const LC_StructuredDocSection& section) const;
    void validatePrimaryKeywords(const QString& ownerKind, const QString& ownerId,
                                 const QStringList& keywords, QStringList& errors) const;
    QStringList validateBlock(const QString& sectionLabel, const LC_StructuredDocBlock& block) const;

    static bool isIdUsable(const QString& id);
    static bool isSectionLevelSupported(int level);

    std::vector<std::unique_ptr<LC_StructuredDocGroup>> m_groupStorage;            // declaration order
    std::map<QString, std::size_t> m_groupIndex;                                   // id -> index
    std::vector<std::unique_ptr<LC_StructuredDocDescriptor>> m_descriptorStorage;  // declaration order
    std::map<QString, std::size_t> m_descriptorIndex;                              // id -> index
    QSet<QString> m_externalParentPageIds;
    QStringList m_reports;   // registration-time findings, kept until the next populate()
    bool m_loaded = false;

    /*
     * Indexes, rebuilt on the next query after a registration. They are caches of the storage
     * above, never a second owner, which is why they can be rebuilt at any time.
     */
    mutable GroupList m_sortedGroups;
    mutable DescriptorList m_sortedDescriptors;
    mutable QHash<QString, GroupList> m_childGroups;
    mutable QHash<QString, DescriptorList> m_childDescriptors;
    mutable bool m_indexesDirty = true;
};

inline QString LC_StructuredDocRegistryBase::groupPageId(const QString& groupId) {
    return QStringLiteral("guide-group:") + groupId;
}

inline QString LC_StructuredDocRegistryBase::topicPageId(const QString& docId) {
    return QStringLiteral("topic:") + docId;
}

inline QString LC_StructuredDocRegistryBase::normalizeParentPageId(const QString& parentPageId) {
    /*
     * The model keeps a parent as a full page id, because a page may sit under another
     * provider's page. Content files are spared the prefix: an id without a ':' is a group id
     * of this registry, and the two kinds never collide - ids are validated to contain neither
     * ':' nor whitespace, so the prefix is always the discriminator.
     */
    if (parentPageId.isEmpty() || parentPageId.contains(QLatin1Char(':'))) {
        return parentPageId;
    }
    return groupPageId(parentPageId);
}

inline void LC_StructuredDocRegistryBase::addGroup(LC_StructuredDocGroup group) {
    group.setParentPageId(normalizeParentPageId(group.parentPageId()));

    const QString id = group.id();
    const auto existing = m_groupIndex.find(id);
    if (existing != m_groupIndex.end()) {
        // Duplicate: the later definition wins, and the report keeps the override visible.
        *m_groupStorage.at(existing->second) = std::move(group);
        m_reports.append(QStringLiteral("group \"%1\": duplicate id, the later definition replaced the earlier one")
                             .arg(id));
        m_indexesDirty = true;
        return;
    }

    m_groupIndex.emplace(id, m_groupStorage.size());
    m_groupStorage.push_back(std::make_unique<LC_StructuredDocGroup>(std::move(group)));
    m_indexesDirty = true;
}

inline void LC_StructuredDocRegistryBase::addGroups(const QList<LC_StructuredDocGroup>& groups) {
    for (const LC_StructuredDocGroup& group : groups) {
        addGroup(group);
    }
}

inline void LC_StructuredDocRegistryBase::addGroups(std::initializer_list<LC_StructuredDocGroup> groups) {
    for (const LC_StructuredDocGroup& group : groups) {
        addGroup(group);
    }
}

inline void LC_StructuredDocRegistryBase::addDescriptor(LC_StructuredDocDescriptor descriptor) {
    descriptor.setParentPageId(normalizeParentPageId(descriptor.parentPageId()));

    const QString id = descriptor.id();
    const auto existing = m_descriptorIndex.find(id);
    if (existing != m_descriptorIndex.end()) {
        *m_descriptorStorage.at(existing->second) = std::move(descriptor);
        m_reports.append(QStringLiteral("topic \"%1\": duplicate id, the later definition replaced the earlier one")
                             .arg(id));
        m_indexesDirty = true;
        return;
    }

    m_descriptorIndex.emplace(id, m_descriptorStorage.size());
    m_descriptorStorage.push_back(std::make_unique<LC_StructuredDocDescriptor>(std::move(descriptor)));
    m_indexesDirty = true;
}

inline void LC_StructuredDocRegistryBase::addDescriptors(const QList<LC_StructuredDocDescriptor>& descriptors) {
    for (const LC_StructuredDocDescriptor& descriptor : descriptors) {
        addDescriptor(descriptor);
    }
}

inline void LC_StructuredDocRegistryBase::addDescriptors(std::initializer_list<LC_StructuredDocDescriptor> descriptors) {
    for (const LC_StructuredDocDescriptor& descriptor : descriptors) {
        addDescriptor(descriptor);
    }
}

inline void LC_StructuredDocRegistryBase::addExternalParentPageId(const QString& pageId) {
    if (pageId.isEmpty()) {
        return;
    }
    m_externalParentPageIds.insert(pageId);
}

inline QStringList LC_StructuredDocRegistryBase::externalParentPageIds() const {
    QStringList ids = m_externalParentPageIds.values();
    ids.sort();
    return ids;
}

inline void LC_StructuredDocRegistryBase::populate() {
    if (m_loaded) {
        return;
    }
    /*
     * Cleared before loadContent(), not after it: the reports are produced by the add*() calls
     * the content file makes, so clearing afterwards would throw away exactly what it found.
     * Anything registered outside loadContent() has its report wiped here - registration
     * belongs to the content file, which is what the class contract says.
     */
    m_reports.clear();
    loadContent();
    m_loaded = true;
    m_indexesDirty = true;
}

/*
 * The ordering contract, computed once per registration batch: ascending sortWeight(), ties in
 * declaration order. std::stable_sort is what makes the second half of that true, so the list of
 * siblings a reader sees is reproducible and the content file's statement order is meaningful.
 * The per-parent lists are filled from the sorted lists, which is why they are sorted too.
 */
inline void LC_StructuredDocRegistryBase::buildIndexes() const {
    if (!m_indexesDirty) {
        return;
    }

    m_sortedGroups.clear();
    m_sortedDescriptors.clear();
    m_childGroups.clear();
    m_childDescriptors.clear();

    m_sortedGroups.reserve(static_cast<int>(m_groupStorage.size()));
    for (const std::unique_ptr<LC_StructuredDocGroup>& group : m_groupStorage) {
        m_sortedGroups.append(group.get());
    }
    m_sortedDescriptors.reserve(static_cast<int>(m_descriptorStorage.size()));
    for (const std::unique_ptr<LC_StructuredDocDescriptor>& descriptor : m_descriptorStorage) {
        m_sortedDescriptors.append(descriptor.get());
    }

    std::stable_sort(m_sortedGroups.begin(), m_sortedGroups.end(),
                     [](const LC_StructuredDocGroup* a, const LC_StructuredDocGroup* b) {
                         return a->sortWeight() < b->sortWeight();
                     });
    std::stable_sort(m_sortedDescriptors.begin(), m_sortedDescriptors.end(),
                     [](const LC_StructuredDocDescriptor* a, const LC_StructuredDocDescriptor* b) {
                         return a->sortWeight() < b->sortWeight();
                     });

    // A root page has an empty parentPageId(), so it lands under the empty key here and nowhere
    // else - the same rule homeSections() uses to pick up the top-level guides.
    for (const LC_StructuredDocGroup* group : m_sortedGroups) {
        m_childGroups[group->parentPageId()].append(group);
    }
    for (const LC_StructuredDocDescriptor* descriptor : m_sortedDescriptors) {
        m_childDescriptors[descriptor->parentPageId()].append(descriptor);
    }

    m_indexesDirty = false;
}

inline LC_StructuredDocRegistryBase::GroupList LC_StructuredDocRegistryBase::groups() const {
    buildIndexes();
    return m_sortedGroups;
}

inline LC_StructuredDocRegistryBase::DescriptorList LC_StructuredDocRegistryBase::descriptors() const {
    buildIndexes();
    return m_sortedDescriptors;
}

inline QStringList LC_StructuredDocRegistryBase::groupIds() const {
    QStringList ids;
    ids.reserve(static_cast<int>(m_groupStorage.size()));
    for (const std::unique_ptr<LC_StructuredDocGroup>& group : m_groupStorage) {
        ids.append(group->id());
    }
    return ids;
}

inline QStringList LC_StructuredDocRegistryBase::descriptorIds() const {
    QStringList ids;
    ids.reserve(static_cast<int>(m_descriptorStorage.size()));
    for (const std::unique_ptr<LC_StructuredDocDescriptor>& descriptor : m_descriptorStorage) {
        ids.append(descriptor->id());
    }
    return ids;
}

inline const LC_StructuredDocGroup* LC_StructuredDocRegistryBase::findGroup(const QString& groupId) const {
    const auto it = m_groupIndex.find(groupId);
    return it == m_groupIndex.end() ? nullptr : m_groupStorage.at(it->second).get();
}

inline const LC_StructuredDocDescriptor* LC_StructuredDocRegistryBase::findDescriptor(const QString& docId) const {
    const auto it = m_descriptorIndex.find(docId);
    return it == m_descriptorIndex.end() ? nullptr : m_descriptorStorage.at(it->second).get();
}

inline LC_StructuredDocRegistryBase::GroupList LC_StructuredDocRegistryBase::childGroups(
    const QString& parentPageId) const {
    buildIndexes();
    return m_childGroups.value(parentPageId);
}

inline LC_StructuredDocRegistryBase::DescriptorList LC_StructuredDocRegistryBase::childDescriptors(
    const QString& parentPageId) const {
    buildIndexes();
    return m_childDescriptors.value(parentPageId);
}

inline LC_StructuredDocRegistryBase::GroupList LC_StructuredDocRegistryBase::rootGroups() const {
    return childGroups(QString());
}

inline LC_StructuredDocRegistryBase::DescriptorList LC_StructuredDocRegistryBase::rootDescriptors() const {
    return childDescriptors(QString());
}

inline int LC_StructuredDocRegistryBase::countTopicsInGroupTree(const QString& parentPageId) const {
    buildIndexes();

    /*
     * Walked with an explicit stack and a visited set rather than by recursing: a parent chain
     * that loops is reported by validate(), but validate() runs in the debug log while this runs
     * while the home page is built - a cycle must not turn a logged content fault into a crash.
     */
    int count = 0;
    QSet<QString> visited;
    QStringList pending;
    pending.append(parentPageId);
    while (!pending.isEmpty()) {
        const QString currentPageId = pending.takeLast();
        if (visited.contains(currentPageId)) {
            continue;
        }
        visited.insert(currentPageId);

        count += static_cast<int>(m_childDescriptors.value(currentPageId).size());
        for (const LC_StructuredDocGroup* group : m_childGroups.value(currentPageId)) {
            pending.append(groupPageId(group->id()));
        }
    }
    return count;
}

inline QStringList LC_StructuredDocRegistryBase::validate() const {
    QStringList errors = m_reports;

    for (const LC_StructuredDocGroup* group : groups()) {
        if (group == nullptr) {
            continue;
        }
        errors.append(validateGroup(*group));
    }
    for (const LC_StructuredDocDescriptor* descriptor : descriptors()) {
        if (descriptor == nullptr) {
            continue;
        }
        errors.append(validateDescriptor(*descriptor));
    }

    /*
     * A declared external id that no page uses is not reported: the declaring file derives the
     * ids from the providers that own them, so a declaration cannot go stale the way a spelled
     * out id would - it either matches the live page id or the page itself no longer exists.
     */
    return errors;
}

inline QStringList LC_StructuredDocRegistryBase::validateGroup(const LC_StructuredDocGroup& group) const {
    QStringList errors;
    if (group.id().isEmpty()) {
        errors.append(QStringLiteral("group with an empty id (title \"%1\")").arg(group.title()));
        return errors;
    }
    if (!isIdUsable(group.id())) {
        errors.append(QStringLiteral("group \"%1\": an id must not contain ':' or whitespace").arg(group.id()));
    }
    if (group.title().isEmpty()) {
        errors.append(QStringLiteral("group \"%1\": empty title").arg(group.id()));
    }
    if (!group.iconPath().isEmpty() && !group.iconPath().startsWith(QStringLiteral(":/"))) {
        errors.append(QStringLiteral("group \"%1\": icon \"%2\" is not a resource path (\":/...\")")
                          .arg(group.id(), group.iconPath()));
    }

    checkParentPageId(QStringLiteral("group"), group.id(), group.parentPageId(), errors);
    checkGroupParentChain(group, errors);
    validateSections(QStringLiteral("group"), group.id(), group.sections(), errors);
    validatePrimaryKeywords(QStringLiteral("group"), group.id(), group.primaryKeywords(), errors);
    return errors;
}

inline void LC_StructuredDocRegistryBase::checkParentPageId(const QString& ownerKind, const QString& ownerId,
                                                            const QString& parentPageId, QStringList& errors) const {
    if (parentPageId.isEmpty()) {
        // A root page: the home sections list it, so no parent has to.
        return;
    }

    if (parentPageId.startsWith(QStringLiteral("topic:"))) {
        // Topics are leaves - the formatter renders a topic as prose, and the category browser
        // has no way to show a topic's children.
        errors.append(QStringLiteral("%1 \"%2\": parent \"%3\" is a topic page, and topics have no children")
                          .arg(ownerKind, ownerId, parentPageId));
        return;
    }
    if (parentPageId.startsWith(QStringLiteral("guide-group:"))) {
        if (findGroup(parentPageId.mid(QStringLiteral("guide-group:").size())) == nullptr) {
            errors.append(QStringLiteral("%1 \"%2\": parent group \"%3\" is not registered")
                              .arg(ownerKind, ownerId, parentPageId));
        }
        return;
    }
    if (!m_externalParentPageIds.contains(parentPageId)) {
        // Not an error the registry can decide on its own: the page may well exist in another
        // provider, which is exactly what addExternalParentPageId() is for. Reported so a typo
        // in the id surfaces instead of silently detaching the page.
        errors.append(QStringLiteral("%1 \"%2\": parent page \"%3\" is not known to this registry")
                          .arg(ownerKind, ownerId, parentPageId));
    }
}

inline void LC_StructuredDocRegistryBase::checkGroupParentChain(const LC_StructuredDocGroup& group,
                                                                QStringList& errors) const {
    const QString ownPageId = groupPageId(group.id());
    const QString groupPrefix = QStringLiteral("guide-group:");

    /*
     * Walk up through this registry's own groups. The walk stops at a parent that belongs to
     * another provider, because that chain is not ours to inspect; a parent that does not
     * resolve is reported by checkParentPageId(), so it ends the walk quietly here instead of
     * doubling the message.
     */
    QString current = group.parentPageId();
    QSet<QString> visited;
    while (current.startsWith(groupPrefix)) {
        if (current == ownPageId) {
            errors.append(QStringLiteral("group \"%1\": its parent chain leads back to itself").arg(group.id()));
            return;
        }
        if (visited.contains(current)) {
            errors.append(QStringLiteral("group \"%1\": its parent chain loops at \"%2\"").arg(group.id(), current));
            return;
        }
        visited.insert(current);

        const LC_StructuredDocGroup* parent = findGroup(current.mid(groupPrefix.size()));
        if (parent == nullptr) {
            return;
        }
        current = parent->parentPageId();
    }
}


inline QStringList LC_StructuredDocRegistryBase::validateDescriptor(const LC_StructuredDocDescriptor& descriptor) const {
    QStringList errors;
    if (descriptor.id().isEmpty()) {
        errors.append(QStringLiteral("topic with an empty id (title \"%1\")").arg(descriptor.title()));
        return errors;
    }
    if (!isIdUsable(descriptor.id())) {
        errors.append(QStringLiteral("topic \"%1\": an id must not contain ':' or whitespace").arg(descriptor.id()));
    }
    if (descriptor.title().isEmpty()) {
        errors.append(QStringLiteral("topic \"%1\": empty title").arg(descriptor.id()));
    }
    if (!descriptor.iconPath().isEmpty() && !descriptor.iconPath().startsWith(QStringLiteral(":/"))) {
        errors.append(QStringLiteral("topic \"%1\": icon \"%2\" is not a resource path (\":/...\")")
                          .arg(descriptor.id(), descriptor.iconPath()));
    }

    checkParentPageId(QStringLiteral("topic"), descriptor.id(), descriptor.parentPageId(), errors);
    validateSections(QStringLiteral("topic"), descriptor.id(), descriptor.sections(), errors);
    validatePrimaryKeywords(QStringLiteral("topic"), descriptor.id(), descriptor.primaryKeywords(), errors);
    return errors;
}

inline void LC_StructuredDocRegistryBase::validateSections(const QString& ownerKind, const QString& ownerId,
                                                           const QList<LC_StructuredDocSection>& sections,
                                                           QStringList& errors) const {
    QSet<QString> sectionIds;
    for (const LC_StructuredDocSection& section : sections) {
        if (!section.id().isEmpty()) {
            if (sectionIds.contains(section.id())) {
                errors.append(QStringLiteral("%1 \"%2\": duplicate section id \"%3\"")
                                  .arg(ownerKind, ownerId, section.id()));
            }
            sectionIds.insert(section.id());
        }
        errors.append(validateSection(ownerKind, ownerId, section));
    }
}

inline QStringList LC_StructuredDocRegistryBase::validateSection(const QString& ownerKind, const QString& ownerId,
                                                                 const LC_StructuredDocSection& section) const {
    QStringList errors;
    const QString label = QStringLiteral("%1 \"%2\" section \"%3\"").arg(ownerKind, ownerId, section.id());

    if (!section.id().isEmpty() && !isIdUsable(section.id())) {
        errors.append(label + QStringLiteral(": an id must not contain ':' or whitespace"));
    }
    if (section.title().isEmpty()) {
        errors.append(label + QStringLiteral(": empty title"));
    }
    if (!isSectionLevelSupported(section.level())) {
        errors.append(QStringLiteral("%1: level %2 is not supported (2 or 3)").arg(label).arg(section.level()));
    }
    for (const LC_StructuredDocBlock& block : section.blocks()) {
        errors.append(validateBlock(label, block));
    }
    return errors;
}

inline void LC_StructuredDocRegistryBase::validatePrimaryKeywords(const QString& ownerKind, const QString& ownerId,
                                                                  const QStringList& keywords,
                                                                  QStringList& errors) const {
    QStringList seenKeywords;
    for (const QString& keyword : keywords) {
        if (seenKeywords.contains(keyword)) {
            errors.append(QStringLiteral("%1 \"%2\": keyword \"%3\" is listed twice")
                              .arg(ownerKind, ownerId, keyword));
        }
        else {
            seenKeywords.append(keyword);
        }
    }
}


inline QStringList LC_StructuredDocRegistryBase::validateBlock(const QString& sectionLabel,
                                                               const LC_StructuredDocBlock& block) const {
    QStringList errors;
    switch (block.kind()) {
        case LC_StructuredDocBlock::Kind::Table: {
            const int columnCount = static_cast<int>(block.tableColumns().size());
            if (columnCount == 0) {
                errors.append(sectionLabel + QStringLiteral(": table without a header row"));
            }
            const QList<QList<LC_CompoundString>>& rows = block.tableRows();
            for (int row = 0; row < static_cast<int>(rows.size()); ++row) {
                const int cells = static_cast<int>(rows.at(row).size());
                if (cells != columnCount) {
                    // A short row leaves cells empty and a long one is clipped by the renderer;
                    // both are content faults, and the header row is the only definition of the
                    // shape, so the row is what gets reported.
                    errors.append(QStringLiteral("%1: table row %2 has %3 cells, the header declares %4")
                                      .arg(sectionLabel)
                                      .arg(row + 1)
                                      .arg(cells)
                                      .arg(columnCount));
                }
            }
            const int iconCount = static_cast<int>(block.tableRowIcons().size());
            if (iconCount != 0 && iconCount != static_cast<int>(rows.size())) {
                // Icons are addressed by row index. A short list would silently drop the icons of
                // the last rows, so the list is either absent or exactly as long as the table.
                errors.append(QStringLiteral("%1: table has %2 row icons for %3 rows")
                                  .arg(sectionLabel)
                                  .arg(iconCount)
                                  .arg(rows.size()));
            }
            for (const QString& iconPath : block.tableRowIcons()) {
                if (!iconPath.isEmpty() && !iconPath.startsWith(QStringLiteral(":/"))) {
                    errors.append(QStringLiteral("%1: row icon %2 is not a resource path (:/...)")
                                      .arg(sectionLabel, iconPath));
                }
            }
            break;
        }
        case LC_StructuredDocBlock::Kind::Figure:
            if (block.imagePath().isEmpty()) {
                errors.append(sectionLabel + QStringLiteral(": figure without an image"));
            }
            break;
        case LC_StructuredDocBlock::Kind::MediaText:
            if (block.paragraphs().isEmpty() && block.imagePath().isEmpty()) {
                errors.append(sectionLabel + QStringLiteral(": media block without text or image"));
            }
            break;
        case LC_StructuredDocBlock::Kind::CodeBlock:
            if (block.codeLines().isEmpty()) {
                errors.append(sectionLabel + QStringLiteral(": code block without lines"));
            }
            break;
        case LC_StructuredDocBlock::Kind::Notice:
            if (block.noticeText().isEmpty()) {
                errors.append(sectionLabel + QStringLiteral(": notice without text"));
            }
            break;
        case LC_StructuredDocBlock::Kind::IconLinks: {
            const QList<LC_StructuredDocBlock::IconLinkItem>& links = block.iconLinks();
            if (links.isEmpty()) {
                errors.append(sectionLabel + QStringLiteral(": icon links block without entries"));
            }
            for (const LC_StructuredDocBlock::IconLinkItem& link : links) {
                if (link.m_href.isEmpty() || link.m_title.isEmpty()) {
                    errors.append(sectionLabel + QStringLiteral(": icon link \"%1\" needs both an href and a title")
                                      .arg(link.m_title));
                }
            }
            break;
        }
        default:
            /*
             * Paragraphs, bullets, steps and key/value lists have no required field: the
             * formatter renders each entry as written, and an empty list simply draws nothing.
             */
            break;
    }
    return errors;
}

inline bool LC_StructuredDocRegistryBase::isIdUsable(const QString& id) {
    if (id.contains(QLatin1Char(':'))) {
        return false;
    }
    for (const QChar character : id) {
        if (character.isSpace()) {
            return false;
        }
    }
    return true;
}

inline bool LC_StructuredDocRegistryBase::isSectionLevelSupported(int level) {
    return level == 2 || level == 3;
}

#endif
