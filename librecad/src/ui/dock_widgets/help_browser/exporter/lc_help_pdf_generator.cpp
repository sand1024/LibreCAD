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

#include "lc_help_pdf_generator.h"

#include <QAbstractTextDocumentLayout>
#include <QDate>
#include <QFile>
#include <QLocale>
#include <QtMath>
#include <QPainter>
#include <QPrintDialog>
#include <QPrinter>

#include <QTextCharFormat>
#include <QTextFragment>
#include <QTextCursor>
#include <QTextDocument>

#include "lc_help_export_options.h"
#include "lc_help_html_renderer.h"
#include "lc_print_export_helper.h"
#include "lc_printable_html.h"
#include "lc_wait_cursor_guard.h"
#include "lc_progress_dialog.h"

namespace {
    QHash<QString, int> collectAnchorPages(QTextDocument& document, qreal maxContentHeight) {
        QHash<QString, int> anchorPages;
        const QAbstractTextDocumentLayout* layout = document.documentLayout();
        if (layout == nullptr || maxContentHeight <= 0.0) {
            return anchorPages;
        }

        for (QTextBlock block = document.begin(); block.isValid(); block = block.next()) {
            const QRectF rect = layout->blockBoundingRect(block);
            const int pageNumber = qMax(1, static_cast<int>(rect.top() / maxContentHeight) + 1);

            for (QTextBlock::iterator it = block.begin(); !it.atEnd(); ++it) {
                const QTextFragment fragment = it.fragment();
                if (!fragment.isValid()) {
                    continue;
                }
                const QStringList anchors = fragment.charFormat().anchorNames();
                for (const QString& anchor : anchors) {
                    if (!anchor.isEmpty() && !anchorPages.contains(anchor)) {
                        anchorPages.insert(anchor, pageNumber);
                    }
                }
            }
        }

        return anchorPages;
    }

    void configureIconDocument(LC_PrintableIconDocument& document, QPrinter& printer, const QString& pureCss, int bodyFontPt,
                               const QString& primaryFontFamily, qreal contentWidth, qreal maxContentHeight) {
        document.setIconPixelSize(LC_HelpHtmlRenderer::titleIconSizePx(bodyFontPt));
        if (document.documentLayout() != nullptr) {
            document.documentLayout()->setPaintDevice(&printer);
        }
        QFont baseFont = document.defaultFont();
        if (!primaryFontFamily.trimmed().isEmpty()) {
            baseFont.setFamily(primaryFontFamily.trimmed());
        }
        baseFont.setPointSize(qMax(6, bodyFontPt));
        document.setDefaultFont(baseFont);
        document.setDefaultStyleSheet(pureCss);
        document.setHtml(QStringLiteral(
            "<!DOCTYPE html><html><head><meta charset=\"utf-8\"></head>" "<body class=\"action-doc\"></body></html>"));
        document.setPageSize(QSizeF(contentWidth, maxContentHeight));
    }

    bool insertChunksIntoDocument(QTextDocument& document, const QList<LC_HelpPdfChunk>& chunks, LC_ProgressDialog& progress,
                                  int progressStart, int progressSpan, bool isMeasurePass, bool showPageNumber) {
        QTextCursor insertCursor(&document);
        const int totalChunks = static_cast<int>(chunks.size());

        for (int i = 0; i < totalChunks; ++i) {
            const LC_HelpPdfChunk& chunk = chunks.at(i);

            insertCursor.movePosition(QTextCursor::End);
            const QTextBlock curBlock = insertCursor.block();
            const bool isEmptyBlock = curBlock.isValid() && curBlock.text().isEmpty() && curBlock.begin().atEnd();
            if (!isEmptyBlock) {
                insertCursor.insertBlock(QTextBlockFormat());
            }

            const int insertBlockPos = insertCursor.block().position();
            insertCursor.insertHtml(chunk.m_html);

            if (chunk.m_pageBreakBefore) {
                QTextBlock insertedBlock = document.findBlock(insertBlockPos);
                if (insertedBlock.isValid() && insertedBlock.blockFormat().pageBreakPolicy() != QTextFormat::PageBreak_AlwaysBefore) {
                    QTextCursor breakCursor(insertedBlock);
                    QTextBlockFormat fmt = insertedBlock.blockFormat();
                    fmt.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
                    breakCursor.setBlockFormat(fmt);
                }
            }

            const int pct = progressStart + ((i + 1) * progressSpan) / qMax(1, totalChunks);
            if (showPageNumber) {
                const int currentPages = qMax(1, document.pageCount());
                const QString label = isMeasurePass
                                          ? LC_HelpPdfGenerator::tr("Measuring %1 / %2: %3 (page %4)...").arg(i + 1).arg(totalChunks).
                                          arg(chunk.m_label).arg(currentPages)
                                          : LC_HelpPdfGenerator::tr("Preparing %1 / %2: %3 (page %4)...").arg(i + 1).arg(totalChunks).arg(
                                              chunk.m_label).arg(currentPages);
                progress.setLabelText(label);
            }
            else {
                progress.setLabelText(LC_HelpPdfGenerator::tr("Building %1 / %2: %3...").arg(i + 1).arg(totalChunks).arg(chunk.m_label));
            }
            progress.setValue(pct);
            QApplication::processEvents();
            if (progress.wasCanceled()) {
                return false;
            }
        }

        return true;
    }
}

void LC_HelpPdfGenerator::preparePageOptions(const LC_HelpExportOptions& options, const QString& versionText, const QString& footerLeftText,
                                             LC_PrintablePageOptions& pageOptions) {
    pageOptions.m_paperSize = (options.m_paperSize == LC_HelpPrintPaperSize::Letter) ? QPageSize::Letter : QPageSize::A4;
    pageOptions.m_isLandscape = options.m_isLandscape;
    pageOptions.m_marginsMm = QMarginsF(10.0, 10.0, 10.0, 10.0);
    pageOptions.m_resolutionDpi = 96;
    pageOptions.m_headerHeight = 44.0;
    pageOptions.m_footerHeight = 26.0;
    pageOptions.m_logoResourcePath = QStringLiteral(":/images/librecad.png");
    pageOptions.m_title = options.m_title.isEmpty() ? tr("LibreCAD Reference Manual") : options.m_title;
    pageOptions.m_subtitle = QString();
    pageOptions.m_dateText = QLocale().toString(QDate::currentDate(), QLocale::LongFormat);
    pageOptions.m_versionText = versionText;
    pageOptions.m_footerLeftText = footerLeftText.isEmpty() ? pageOptions.m_title : footerLeftText;
}

bool LC_HelpPdfGenerator::doGenerate(const LC_HelpExportOptions& options, const QString& pureCss,
                                     const LC_HelpPdfGenerator::ChunkBuilder& chunkBuilder, const bool toPdf,
                                     LC_PrintablePageOptions pageOptions, QPrinter& printer, LC_ProgressDialog& progress) {
    const LC_WaitCursorGuard cursorGuard;
    bool completed = false;

    auto makeChunkProgress = [&progress](int startPct, int spanPct, const QString& prefix) -> ChunkProgressCallback {
        return [&progress, startPct, spanPct, prefix](int current, int total, const QString& label) -> bool {
            const int pct = startPct + ((current * spanPct) / qMax(1, total));
            progress.setLabelText(QStringLiteral("%1 %2").arg(prefix, label));
            progress.setValue(pct);
            QApplication::processEvents();
            return !progress.wasCanceled();
        };
    };

    const QRectF pageRect = LC_PrintableHtmlRenderer::paintRectPixels(printer, pageOptions);
    const qreal contentWidth = pageRect.width();
    const qreal maxContentHeight = LC_PrintableHtmlRenderer::calculateMaxContentHeight(pageRect, pageOptions);
    const int maxImageWidthPx = qMax(120, qFloor(contentWidth));

    do {
        QHash<QString, int> anchorPages;
        if (options.m_includeToc) {
            const QList<LC_HelpPdfChunk> measureChunks = chunkBuilder(anchorPages, true, maxImageWidthPx,
                                                                      makeChunkProgress(0, 10, tr("Collecting sections:")));
            if (progress.wasCanceled() || measureChunks.isEmpty()) {
                break;
            }

            LC_PrintableIconDocument measureDoc;
            configureIconDocument(measureDoc, printer, pureCss, options.m_bodyFontPt, options.m_primaryFontFamily, contentWidth,
                                  maxContentHeight);
            if (!insertChunksIntoDocument(measureDoc, measureChunks, progress, 10, 30, true, true)) {
                break;
            }
            anchorPages = collectAnchorPages(measureDoc, maxContentHeight);
        }

        const int finalCollectStart = options.m_includeToc ? 40 : 0;
        const int finalCollectSpan = options.m_includeToc ? 10 : 15;
        const QList<LC_HelpPdfChunk> finalChunks = chunkBuilder(anchorPages, false, maxImageWidthPx,
                                                                makeChunkProgress(finalCollectStart, finalCollectSpan,
                                                                                  tr("Building content:")));
        if (progress.wasCanceled() || finalChunks.isEmpty()) {
            break;
        }

        LC_PrintableIconDocument document;
        configureIconDocument(document, printer, pureCss, options.m_bodyFontPt, options.m_primaryFontFamily, contentWidth,
                              maxContentHeight);
        const int buildStart = finalCollectStart + finalCollectSpan;
        const int buildSpan = options.m_includeToc ? 25 : 45;
        if (!insertChunksIntoDocument(document, finalChunks, progress, buildStart, buildSpan, false, !options.m_includeToc)) {
            break;
        }

        const int renderStart = buildStart + buildSpan;
        const int renderSpan = 100 - renderStart;

        QPainter painter(&printer);
        if (!painter.isActive()) {
            break;
        }
        painter.setRenderHint(QPainter::Antialiasing);

        auto progressCallback = [&progress, renderStart, renderSpan](
            int currentPage, int totalPages) -> bool {
            const int pct = renderStart + (totalPages > 0
                                               ? ((currentPage + 1) * renderSpan) / totalPages
                                               : renderSpan);
            progress.setLabelText(
                tr("Rendering page %1 of %2...").arg(currentPage + 1).arg(
                    totalPages));
            progress.setValue(pct);
            QApplication::processEvents();
            return !progress.wasCanceled();
        };

        completed = LC_PrintableHtmlRenderer::renderContinuousDocument(painter, printer, document, pageOptions,
                                                                       progressCallback);

        if (!completed && !toPdf) {
            printer.abort();
        }
        if (painter.isActive()) {
            painter.end();
        }
    }
    while (false);
    return completed;
}

bool LC_HelpPdfGenerator::generate(QWidget* parent, const LC_HelpExportOptions& options, const QString& pureCss, const QString& versionText,
                                   const QString& footerLeftText, const ChunkBuilder& chunkBuilder) {
    if (chunkBuilder == nullptr) {
        return false;
    }

    const bool toPdf = (options.m_destination == LC_HelpExportDestination::PdfFile);
    if (toPdf && options.m_pdfFilePath.isEmpty()) {
        return false;
    }

    LC_PrintablePageOptions pageOptions;
    preparePageOptions(options, versionText, footerLeftText, pageOptions);

    QPrinter printer(QPrinter::ScreenResolution);
    LC_PrintableHtmlRenderer::configurePrinter(printer, pageOptions, toPdf, options.m_pdfFilePath);

    if (!toPdf) {
        QPrintDialog printDialog(&printer, parent);
        printDialog.setWindowTitle(tr("Print Reference Manual"));
        if (printDialog.exec() != QDialog::Accepted) {
            return false;
        }
    }

    // LC_ProgressDialog progress(parent, QStringLiteral("DocsExportProgress"), tr("Preparing reference manual..."), tr("Cancel"), 0, 100);
    // progress.setWindowTitle(tr("Export Reference Manual"));
    // progress.setWindowModality(Qt::WindowModal);
    // progress.setMinimumDuration(250);
    // progress.setValue(0);
    // QApplication::processEvents();

    bool completed = false;
    {
        QPrinter printer(QPrinter::ScreenResolution);
        LC_PrintableHtmlRenderer::configurePrinter(printer, pageOptions, toPdf, options.m_pdfFilePath);

        if (!toPdf) {
            QPrintDialog printDialog(&printer, parent);
            printDialog.setWindowTitle(tr("Print Reference Manual"));
            if (printDialog.exec() != QDialog::Accepted) {
                return false;
            }
        }

        LC_ProgressDialog progress(parent, QStringLiteral("DocsExportProgress"), tr("Preparing reference manual..."), tr("Cancel"), 0, 100);
        progress.setWindowTitle(tr("Export Reference Manual"));
        progress.setWindowModality(Qt::WindowModal);
        progress.setMinimumDuration(250);
        progress.setCancelButtonVisible(true);
        progress.setValue(0);
        QApplication::processEvents();

        completed = doGenerate(options, pureCss, chunkBuilder, toPdf, pageOptions, printer, progress);

        if (completed) {
            progress.setValue(100);
        }
    }

    if (!completed) {
        if (toPdf) {
            QFile::remove(options.m_pdfFilePath);
        }
        return false;
    }

    LC_PrintExportHelper::showCompletionConfirmation(parent, toPdf, options.m_pdfFilePath,
                                                     tr("Reference Manual PDF generated successfully."),
                                                     tr("Reference Manual was sent to the printer successfully."));

    return true;
}
