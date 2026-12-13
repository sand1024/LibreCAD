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

#ifndef LC_HELP_PDF_GENERATOR_H
#define LC_HELP_PDF_GENERATOR_H

#include <QCoreApplication>
#include <QHash>
#include <QList>
#include <QString>
#include <functional>

#include "lc_printable_html.h"
#include "lc_progress_dialog.h"

struct LC_HelpExportOptions;
class QWidget;

struct LC_HelpPdfChunk {
    QString m_label;
    QString m_html;
    bool m_pageBreakBefore{false};

    LC_HelpPdfChunk() = default;
};

class LC_HelpPdfGenerator {
    Q_DECLARE_TR_FUNCTIONS(LC_DocsPdfGenerator)
public:
    using ChunkProgressCallback = std::function<bool(int current, int total, const QString& label)>;
    using ChunkBuilder = std::function<QList<LC_HelpPdfChunk>(const QHash<QString, int>& anchorPages, bool isMeasurePass,
                                                              int maxImageWidthPx, const ChunkProgressCallback& progressCallback)>;
    static bool generate(QWidget* parent, const LC_HelpExportOptions& options, const QString& pureCss, const QString& versionText,
                         const QString& footerLeftText, const ChunkBuilder& chunkBuilder);
protected:
    static bool doGenerate(const LC_HelpExportOptions& options, const QString& pureCss, const ChunkBuilder& chunkBuilder, bool toPdf,
                           LC_PrintablePageOptions pageOptions, QPrinter& printer, LC_ProgressDialog& progress);
    static void preparePageOptions(const LC_HelpExportOptions& options, const QString& versionText, const QString& footerLeftText,
                                   LC_PrintablePageOptions& pageOptions);
};
#endif
