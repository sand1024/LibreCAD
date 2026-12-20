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

#include "lc_cheatsheet_options.h"

#include <QLocale>
#include <QtGlobal>

void LC_CheatsheetOptions::save() const {
    using namespace CFG_CheatsheetExport;
    o_destination = static_cast<int>(destination);
    o_paperSize = static_cast<int>(paperSize);
    o_isLandscape = isLandscape;
    o_includeDescriptions = includeDescriptions;
    o_groupByCategory = groupByCategory;
    o_includeToc = m_includeToc;
    o_bodyFontPt = qBound(6, m_bodyFontPt, 16);
    o_primaryFontFamily = m_primaryFontFamily.trimmed();
    o_monospaceFontFamily = m_monospaceFontFamily.trimmed();

    if (type == CheatsheetType::Keymap) {
        o_keymapOnlyAssigned = onlyAssignedShortcuts;
        o_keymapPdfFilePath = pdfFilePath;
        o_keymapHtmlFilePath = m_htmlFilePath;
        o_keymapHtmlDirPath = m_htmlDirPath;
    }
    else {
        o_commandsIncludeKeywords = includeKeywords;
        o_commandsPdfFilePath = pdfFilePath;
        o_commandsHtmlFilePath = m_htmlFilePath;
        o_commandsHtmlDirPath = m_htmlDirPath;
    }
}

void LC_CheatsheetOptions::load() {
    using namespace CFG_CheatsheetExport;

    const int destRaw = o_destination;
    if (destRaw >= static_cast<int>(CheatsheetDestination::PdfFile)
        && destRaw <= static_cast<int>(CheatsheetDestination::MultiPageHtmlDir)) {
        destination = static_cast<CheatsheetDestination>(destRaw);
    }
    else {
        destination = CheatsheetDestination::PdfFile;
    }

    const int paperRaw = o_paperSize;
    if (paperRaw == static_cast<int>(CheatsheetPaperSize::A4)
        || paperRaw == static_cast<int>(CheatsheetPaperSize::Letter)) {
        paperSize = static_cast<CheatsheetPaperSize>(paperRaw);
    }
    else {
        const bool isImperial = (QLocale().measurementSystem() == QLocale::ImperialSystem);
        paperSize = isImperial ? CheatsheetPaperSize::Letter : CheatsheetPaperSize::A4;
    }

    isLandscape = o_isLandscape;
    includeDescriptions = o_includeDescriptions;
    groupByCategory = o_groupByCategory;
    m_includeToc = o_includeToc;
    m_bodyFontPt = qBound(6, static_cast<int>(o_bodyFontPt), 16);
    m_primaryFontFamily = static_cast<QString>(o_primaryFontFamily).trimmed();
    m_monospaceFontFamily = static_cast<QString>(o_monospaceFontFamily).trimmed();

    if (type == CheatsheetType::Keymap) {
        onlyAssignedShortcuts = o_keymapOnlyAssigned;
        pdfFilePath = o_keymapPdfFilePath;
        m_htmlFilePath = o_keymapHtmlFilePath;
        m_htmlDirPath = o_keymapHtmlDirPath;
    }
    else {
        includeKeywords = o_commandsIncludeKeywords;
        pdfFilePath = o_commandsPdfFilePath;
        m_htmlFilePath = o_commandsHtmlFilePath;
        m_htmlDirPath = o_commandsHtmlDirPath;
    }
}
