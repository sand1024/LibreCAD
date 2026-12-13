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

#ifndef LC_HELP_EXPORT_OPTIONS_H
#define LC_HELP_EXPORT_OPTIONS_H

#include <QString>

enum class LC_HelpExportDestination {
    PdfFile,
    Printer,
    SingleHtmlFile,
    MultiPageHtmlDir
};

enum class LC_HelpPrintPaperSize {
    A4,
    Letter
};

enum class LC_HtmlExportScope {
    CurrentPage,
    ParentGroup,
    WholeManual
};

struct LC_HelpExportOptions {
    LC_HelpExportDestination m_destination{LC_HelpExportDestination::PdfFile};
    LC_HelpPrintPaperSize m_paperSize{LC_HelpPrintPaperSize::A4};
    LC_HtmlExportScope m_scope{LC_HtmlExportScope::WholeManual};
    bool m_isLandscape{false};
    QString m_htmlFilePath;
    QString m_htmlDirPath;
    QString m_pdfFilePath;
    QString m_title;
    QString m_targetPageId;
    QString m_targetGroupId;
    QString m_currentPageLabel;
    QString m_parentGroupLabel;
    int m_bodyFontPt{8};
    QString m_primaryFontFamily;
    QString m_monospaceFontFamily;
    bool m_includeToc{true};
    bool m_includePlaceholderLegend{true};
    bool m_includeInvocation{true};
    bool m_oneTopicPerPage{false};
    bool m_includeNavigationLinks{true};
    bool m_includeActionToc{true};
    bool m_showRelatedActions{true};
    void save() const;
    void load();
};

#endif
