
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

#ifndef LC_CHEATSHEET_OPTIONS_H
#define LC_CHEATSHEET_OPTIONS_H

#include <QString>
#include "lc_print_export_helper.h"
#include "lc_setting.h"

enum class CheatsheetType {
    Keymap,
    CommandAliases
};

using CheatsheetDestination = LC_ExportDestination;

enum class CheatsheetPaperSize {
    A4,
    Letter
};

namespace CFG_CheatsheetExport {
    inline const LC_SettingsGroupBase Group("Export.Cheatsheet");

    inline const LC_Setting<int> o_destination(&Group, "Destination", 0);
    inline const LC_Setting<int> o_paperSize(&Group, "PaperSize", -1);
    inline const LC_Setting<bool> o_isLandscape(&Group, "IsLandscape", false);
    inline const LC_Setting<bool> o_includeDescriptions(&Group, "IncludeDescriptions", true);
    inline const LC_Setting<bool> o_groupByCategory(&Group, "GroupByCategory", true);
    inline const LC_Setting<bool> o_includeToc(&Group, "IncludeToc", true);
    inline const LC_Setting<int> o_bodyFontPt(&Group, "BodyFontPt", 8);
    inline const LC_Setting<QString> o_primaryFontFamily(&Group, "PrimaryFontFamily", QString());
    inline const LC_Setting<QString> o_monospaceFontFamily(&Group, "MonospaceFontFamily", QString());

    inline const LC_Setting<bool> o_keymapOnlyAssigned(&Group, "KeymapOnlyAssigned", true);
    inline const LC_Setting<QString> o_keymapPdfFilePath(&Group, "KeymapPdfFilePath", QString());
    inline const LC_Setting<QString> o_keymapHtmlFilePath(&Group, "KeymapHtmlFilePath", QString());
    inline const LC_Setting<QString> o_keymapHtmlDirPath(&Group, "KeymapHtmlDirPath", QString());

    inline const LC_Setting<bool> o_commandsIncludeKeywords(&Group, "CommandsIncludeKeywords", true);
    inline const LC_Setting<QString> o_commandsPdfFilePath(&Group, "CommandsPdfFilePath", QString());
    inline const LC_Setting<QString> o_commandsHtmlFilePath(&Group, "CommandsHtmlFilePath", QString());
    inline const LC_Setting<QString> o_commandsHtmlDirPath(&Group, "CommandsHtmlDirPath", QString());
}

struct LC_CheatsheetOptions {
    CheatsheetType type{CheatsheetType::Keymap};
    CheatsheetDestination destination{CheatsheetDestination::PdfFile};
    CheatsheetPaperSize paperSize{CheatsheetPaperSize::A4};
    QString pdfFilePath;
    QString m_htmlFilePath;
    QString m_htmlDirPath;
    QString schemeName;
    bool onlyAssignedShortcuts{true};
    bool includeKeywords{true};
    bool includeDescriptions{true};
    bool isLandscape{false};
    bool isModelFiltered{false};
    bool onlyFilteredItems{true};
    bool groupByCategory{true};
    bool sortByName{true};
    bool m_includeToc{true};
    int m_bodyFontPt{8};
    QString m_primaryFontFamily;
    QString m_monospaceFontFamily;
    QString commandsLanguageName;

    void save() const;
    void load();
};

#endif
