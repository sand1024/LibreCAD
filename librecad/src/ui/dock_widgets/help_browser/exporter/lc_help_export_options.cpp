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
#include "lc_help_export_options.h"

#include <QLocale>
#include <QtGlobal>

#include "lc_help_browser_widget_options.h"

void LC_HelpExportOptions::save() const {
    using namespace CFG_WidgetHelpBrowser;
    o_pdfDestination = static_cast<int>(m_destination);
    o_pdfScope = static_cast<int>(m_scope);
    o_pdfPaperSize = static_cast<int>(m_paperSize);
    o_pdfIsLandscape = m_isLandscape;
    o_pdfFilePath = m_pdfFilePath;
    o_htmlFilePath = m_htmlFilePath;
    o_htmlDirPath = m_htmlDirPath;
    o_pdfBodyFontPt = m_bodyFontPt;
    o_pdfPrimaryFontFamily = m_primaryFontFamily.trimmed();
    o_pdfMonospaceFontFamily = m_monospaceFontFamily.trimmed();
    o_pdfIncludeToc = m_includeToc;
    o_pdfIncludeActionToc = m_includeActionToc;
    o_pdfIncludePlaceholderLegend = m_includePlaceholderLegend;
    o_pdfIncludeInvocation = m_includeInvocation;
    o_pdfShowRelatedActions = m_showRelatedActions;
    o_pdfOneTopicPerPage = m_oneTopicPerPage;
    o_pdfIncludeNavigationLinks = m_includeNavigationLinks;
}

void LC_HelpExportOptions::load() {
    using namespace CFG_WidgetHelpBrowser;

    const int destRaw = o_pdfDestination;
    if (destRaw >= static_cast<int>(LC_HelpExportDestination::PdfFile) && destRaw <= static_cast<int>(
        LC_HelpExportDestination::MultiPageHtmlDir)) {
        m_destination = static_cast<LC_HelpExportDestination>(destRaw);
    }
    else {
        m_destination = LC_HelpExportDestination::PdfFile;
    }

    const int scopeRaw = o_pdfScope;
    if (scopeRaw >= static_cast<int>(LC_HtmlExportScope::CurrentPage) && scopeRaw <= static_cast<int>(LC_HtmlExportScope::WholeManual)) {
        m_scope = static_cast<LC_HtmlExportScope>(scopeRaw);
    }
    else {
        m_scope = LC_HtmlExportScope::WholeManual;
    }

    const int paperRaw = o_pdfPaperSize;
    if (paperRaw == static_cast<int>(LC_HelpPrintPaperSize::A4) || paperRaw == static_cast<int>(LC_HelpPrintPaperSize::Letter)) {
        m_paperSize = static_cast<LC_HelpPrintPaperSize>(paperRaw);
    }
    else {
        const bool isImperial = (QLocale().measurementSystem() == QLocale::ImperialSystem);
        m_paperSize = isImperial ? LC_HelpPrintPaperSize::Letter : LC_HelpPrintPaperSize::A4;
    }

    m_isLandscape = o_pdfIsLandscape;
    const QString savedPath = o_pdfFilePath;
    if (!savedPath.isEmpty()) {
        m_pdfFilePath = savedPath;
    }
    const QString savedHtmlPath = o_htmlFilePath;
    if (!savedHtmlPath.isEmpty()) {
        m_htmlFilePath = savedHtmlPath;
    }
    const QString savedHtmlDir = o_htmlDirPath;
    if (!savedHtmlDir.isEmpty()) {
        m_htmlDirPath = savedHtmlDir;
    }
    m_bodyFontPt = qBound(6, static_cast<int>(o_pdfBodyFontPt), 16);
    m_primaryFontFamily = static_cast<QString>(o_pdfPrimaryFontFamily).trimmed();
    m_monospaceFontFamily = static_cast<QString>(o_pdfMonospaceFontFamily).trimmed();
    m_includeToc = o_pdfIncludeToc;
    m_includeActionToc = o_pdfIncludeActionToc;
    m_includePlaceholderLegend = o_pdfIncludePlaceholderLegend;
    m_includeInvocation = o_pdfIncludeInvocation;
    m_showRelatedActions = o_pdfShowRelatedActions;
    m_oneTopicPerPage = o_pdfOneTopicPerPage;
    m_includeNavigationLinks = o_pdfIncludeNavigationLinks;
}
