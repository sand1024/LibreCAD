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

#include "lc_help_browser_widget_options.h"

#include "lc_setting.h"

void LC_HelpBrowserWidgetOptions::save() const {
    using namespace CFG_WidgetHelpBrowser;
    o_initialStatusCollapseMode = static_cast<int>(m_initialStatusCollapseMode);
    o_showRunToolLink = m_showRunToolLink;
    o_includeToc = m_includeToc;
    o_showRelatedActions = m_showRelatedActions;
    o_includeInvocation = m_includeInvocation;
    o_compactWidthThreshold = m_compactWidthThreshold;
    o_bodyFontPt = m_bodyFontPt;
    o_primaryFontFamily = m_primaryFontFamily.trimmed();
    o_monospaceFontFamily = m_monospaceFontFamily.trimmed();
    o_searchFullContent = m_searchFullContent;
}

void LC_HelpBrowserWidgetOptions::load() {
    using namespace CFG_WidgetHelpBrowser;
    const int collapseModeRaw = o_initialStatusCollapseMode;
    if (collapseModeRaw >= static_cast<int>(LC_DocsStatusCollapseMode::AllCollapsed)
        && collapseModeRaw <= static_cast<int>(LC_DocsStatusCollapseMode::AllExpanded)) {
        m_initialStatusCollapseMode = static_cast<LC_DocsStatusCollapseMode>(collapseModeRaw);
        }
    else {
        m_initialStatusCollapseMode = LC_DocsStatusCollapseMode::FirstExpanded;
    }

    m_showRunToolLink = o_showRunToolLink;
    m_includeToc = o_includeToc;
    m_showRelatedActions = o_showRelatedActions;
    m_includeInvocation = o_includeInvocation;
    m_compactWidthThreshold = qBound(240, static_cast<int>(o_compactWidthThreshold), 1000);
    m_bodyFontPt = qBound(7, static_cast<int>(o_bodyFontPt), 20);
    m_primaryFontFamily = static_cast<QString>(o_primaryFontFamily).trimmed();
    m_monospaceFontFamily = static_cast<QString>(o_monospaceFontFamily).trimmed();
    m_searchFullContent = o_searchFullContent;
}
