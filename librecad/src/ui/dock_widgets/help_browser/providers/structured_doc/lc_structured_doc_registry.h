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

#ifndef LC_STRUCTURED_DOC_REGISTRY_H
#define LC_STRUCTURED_DOC_REGISTRY_H

#include <QStringList>

#include "lc_structured_doc_registry_base.h"

class LC_ActionDescriptorRegistryBase;
class LC_HelpPagesProviderBuiltinShortcuts;

/*
 * The structured manual of this build: which groups and topics exist, and what they say.
 *
 * It is the content file of LC_StructuredDocRegistryBase, and the only place that knows both the
 * content classes and the page ids of the other documentation providers. Two things happen here
 * and nowhere else:
 *
 *   - the content is registered, group by group and topic by topic, from the .md pages that
 *     LC_StructuredDocHelpLoader reads out of the help resource packs;
 *   - the parent pages owned by other providers are declared, so a topic may hang under an action
 *     group page. The ids are asked of the owning provider rather than spelled out, so a change
 *     of the page-id format cannot leave a stale id behind here.
 *
 * The constructor does not touch the action registry: the registry is populated lazily by its
 * owner, and a call taken before that would iterate an empty group tree. The ids are read in
 * loadContent(), which populate() runs on the first query - by then the factory has populated
 * the action registry, because it does so before it creates the help widget.
 */
class LC_StructuredDocRegistry : public LC_StructuredDocRegistryBase {
public:
    explicit LC_StructuredDocRegistry(const LC_ActionDescriptorRegistryBase& actionRegistry,
                                       const QStringList& resourcePrefixes = {});
    ~LC_StructuredDocRegistry() override = default;

protected:
    void loadContent() override;

private:
    void registerExternalParentPageIds();

    const LC_ActionDescriptorRegistryBase& m_actionRegistry;
    QStringList m_resourcePrefixes;
};

#endif
