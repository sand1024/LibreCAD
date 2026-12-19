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


#include "lc_structured_doc_registry.h"

#include "lc_action_descriptor_registry_base.h"
#include "lc_action_group_descriptor.h"
#include "lc_help_pages_provider_actions.h"
#include "lc_help_pages_provider_builtin_shortcuts.h"
#include "lc_structured_doc_help_loader.h"

LC_StructuredDocRegistry::LC_StructuredDocRegistry(const LC_ActionDescriptorRegistryBase& actionRegistry,
                                                   const QStringList& resourcePrefixes)
    : m_actionRegistry(actionRegistry)
    , m_resourcePrefixes(resourcePrefixes) {
}

void LC_StructuredDocRegistry::loadContent() {
    registerExternalParentPageIds();

    const LC_StructuredDocHelpLoader loader = m_resourcePrefixes.isEmpty()
        ? LC_StructuredDocHelpLoader()
        : LC_StructuredDocHelpLoader(m_resourcePrefixes);

    /*
     * The manual is content, not code: every group and topic comes from the .md files under the
     * help resource prefixes, and there is no compiled fallback behind them. A page lives or dies
     * with its file, so a topic cannot be left behind in C++ after its page has moved on.
     */
    const LC_StructuredDocLoadResult loaded = loader.loadAll();
    addGroups(loaded.m_groups);
    addDescriptors(loaded.m_descriptors);
}

void LC_StructuredDocRegistry::registerExternalParentPageIds() {
    for (const LC_ActionGroupDescriptor* group : m_actionRegistry.leafGroups()) {
        if (group == nullptr || group->id().isEmpty()) {
            continue;
        }
        addExternalParentPageId(LC_HelpPagesProviderActions::groupPageId(group->id()));
    }

    addExternalParentPageId(LC_HelpPagesProviderBuiltinShortcuts::pageId());
}
