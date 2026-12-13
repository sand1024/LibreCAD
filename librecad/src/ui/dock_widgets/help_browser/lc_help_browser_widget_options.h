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

#ifndef LC_DOCS_OPTIONS_H
#define LC_DOCS_OPTIONS_H
#include "lc_setting.h"

enum class LC_DocsStatusCollapseMode {
    AllCollapsed,
    FirstExpanded,
    AllExpanded
};

namespace CFG_WidgetHelpBrowser {
    inline const LC_SettingsGroupBase Group("Widget.HelpBrowser");

    inline const LC_Setting<int> o_initialStatusCollapseMode(&Group, "InitialStatusCollapseMode", 1);
    inline const LC_Setting<bool> o_showRunToolLink(&Group, "ShowRunToolLink", true);
    inline const LC_Setting<bool> o_includeToc(&Group, "IncludeToc", true);
    inline const LC_Setting<bool> o_showRelatedActions(&Group, "ShowRelatedActions", true);
    inline const LC_Setting<bool> o_includeInvocation(&Group, "IncludeInvocation", true);
    inline const LC_Setting<bool> o_autoShowHelpForActiveTool(&Group, "AutoShowHelpForActiveTool", false);
    inline const LC_Setting<int> o_compactWidthThreshold(&Group, "CompactWidthThreshold", 480);
    inline const LC_Setting<int> o_bodyFontPt(&Group, "BodyFontPt", 10);
    inline const LC_Setting<QString> o_primaryFontFamily(&Group, "PrimaryFontFamily", QString());
    inline const LC_Setting<QString> o_monospaceFontFamily(&Group, "MonospaceFontFamily", QString());
    inline const LC_Setting<bool> o_searchFullContent(&Group, "SearchFullContent", false);

    inline const LC_Setting<int> o_pdfDestination(&Group, "PdfDestination", 0);
    inline const LC_Setting<int> o_pdfScope(&Group, "PdfScope", 2);
    inline const LC_Setting<int> o_pdfPaperSize(&Group, "PdfPaperSize", -1);
    inline const LC_Setting<bool> o_pdfIsLandscape(&Group, "PdfIsLandscape", false);
    inline const LC_Setting<QString> o_pdfFilePath(&Group, "PdfFilePath", QString());
    inline const LC_Setting<int> o_pdfBodyFontPt(&Group, "PdfBodyFontPt", 8);
    inline const LC_Setting<QString> o_pdfPrimaryFontFamily(&Group, "PdfPrimaryFontFamily", QString());
    inline const LC_Setting<QString> o_pdfMonospaceFontFamily(&Group, "PdfMonospaceFontFamily", QString());
    inline const LC_Setting<bool> o_pdfIncludeToc(&Group, "PdfIncludeToc", true);
    inline const LC_Setting<bool> o_pdfIncludeActionToc(&Group, "PdfIncludeActionToc", true);
    inline const LC_Setting<bool> o_pdfIncludePlaceholderLegend(&Group, "PdfIncludePlaceholderLegend", true);
    inline const LC_Setting<bool> o_pdfIncludeInvocation(&Group, "PdfIncludeInvocation", true);
    inline const LC_Setting<bool> o_pdfShowRelatedActions(&Group, "PdfShowRelatedActions", true);
    inline const LC_Setting<bool> o_pdfOneTopicPerPage(&Group, "PdfOneTopicPerPage", false);
    inline const LC_Setting<bool> o_pdfIncludeNavigationLinks(&Group, "PdfIncludeNavigationLinks", true);
    inline const LC_Setting<QString> o_htmlFilePath(&Group, "HtmlFilePath", QString());
    inline const LC_Setting<QString> o_htmlDirPath(&Group, "HtmlDirPath", QString());



}

struct LC_HelpBrowserWidgetOptions {
    static constexpr bool SHOW_EMPTY_GROUPS = false;

    LC_DocsStatusCollapseMode m_initialStatusCollapseMode{LC_DocsStatusCollapseMode::FirstExpanded};
    bool m_showRunToolLink{true};
    bool m_includeToc{true};
    bool m_showRelatedActions{true};
    bool m_includeInvocation{true};
    int m_compactWidthThreshold{480};
    int m_bodyFontPt{10};
    QString m_primaryFontFamily;
    QString m_monospaceFontFamily;
    bool m_searchFullContent{false};

    void save() const;
    void load();
};

#endif
