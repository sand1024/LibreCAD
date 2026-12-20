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

#include "lc_printable_html.h"

#include <QAbstractTextDocumentLayout>
#include <QColor>
#include <QFont>
#include <QIcon>
#include <QImage>
#include <QPageLayout>
#include <QPainter>
#include <QPen>
#include <QPrinter>
#include <QSize>
#include <QSvgRenderer>

#include "rs_debug.h"

namespace {
    /*
     * Upper bound for a rasterised SVG: large enough for any manual figure at print
     * resolution, small enough that a viewBox declared in user units cannot allocate
     * a huge bitmap.
     */
    constexpr int MAX_RASTER_PIXEL_SIZE = 1024;
}

LC_PrintableIconDocument::LC_PrintableIconDocument(QObject* parent)
    : QTextDocument(parent) {
}

void LC_PrintableIconDocument::setIconPixelSize(int size) {
    if (size <= 0 || size == m_iconPixelSize) {
        return;
    }
    m_iconPixelSize = size;
    m_iconCache.clear();
}

int LC_PrintableIconDocument::iconPixelSize() const {
    return m_iconPixelSize;
}

void LC_PrintableIconDocument::setPreloadedResources(const QMap<QUrl, QPixmap>& resources) {
    m_preloadedResources = resources;
}

void LC_PrintableIconDocument::clearIconCache() {
    m_iconCache.clear();
}

QVariant LC_PrintableIconDocument::loadResource(int type, const QUrl& name) {
    if (type != QTextDocument::ImageResource) {
        return QTextDocument::loadResource(type, name);
    }

    const auto preloadedIt = m_preloadedResources.constFind(name);
    if (preloadedIt != m_preloadedResources.constEnd()) {
        return preloadedIt.value();
    }

    QString path = name.toString();
    if (path.startsWith(QStringLiteral("qrc:/"))) {
        path = QStringLiteral(":/") + path.mid(5);
    }

    if (path.startsWith(QStringLiteral(":/"))) {
        if (path.endsWith(QStringLiteral(".lci"), Qt::CaseInsensitive)) {
            /*
             * .lci is LibreCAD's own icon container: only QIcon knows how to read it,
             * and it has to be downscaled to the icon size the page was laid out for.
             */
            const auto cachedIt = m_iconCache.constFind(path);
            if (cachedIt != m_iconCache.constEnd()) {
                return cachedIt.value();
            }

            const QIcon icon(path);
            if (!icon.isNull()) {
                const QPixmap pixmap = icon.pixmap(m_iconPixelSize, m_iconPixelSize);
                m_iconCache.insert(path, pixmap);
                return pixmap;
            }
        }
        else {
            const QVariant raster = loadRasterResource(path);
            if (raster.isValid()) {
                return raster;
            }
        }
    }

    return QTextDocument::loadResource(type, name);
}

QVariant LC_PrintableIconDocument::loadRasterResource(const QString& path) {
    const auto cachedIt = m_iconCache.constFind(path);
    if (cachedIt != m_iconCache.constEnd()) {
        return cachedIt.value();
    }

    QPixmap pixmap(path);
    if (pixmap.isNull() && path.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive)) {
        /*
         * The SVG plugin may be absent, so an .svg file is rendered through
         * QSvgRenderer instead of QPixmap, at the natural size declared by the file
         * itself. Only an absurd size is capped (a rasterised document is not a
         * vector device), and a degenerate size (0 x 0 in the SVG) falls back to the
         * icon box so the document never divides by a zero width.
         */
        QSvgRenderer renderer(path);
        if (renderer.isValid()) {
            QSize size = renderer.defaultSize();
            if (size.width() <= 0 || size.height() <= 0) {
                size = QSize(m_iconPixelSize, m_iconPixelSize);
            }
            else if (size.width() > MAX_RASTER_PIXEL_SIZE || size.height() > MAX_RASTER_PIXEL_SIZE) {
                size.scale(QSize(MAX_RASTER_PIXEL_SIZE, MAX_RASTER_PIXEL_SIZE), Qt::KeepAspectRatio);
            }

            QImage image(size, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            renderer.render(&painter);
            painter.end();
            pixmap = QPixmap::fromImage(image);
        }
    }

    if (pixmap.isNull()) {
        return QVariant();
    }

    m_iconCache.insert(path, pixmap);
    return pixmap;
}

void LC_PrintableHtmlRenderer::configurePrinter(QPrinter& printer,
                                                const LC_PrintablePageOptions& options,
                                                bool toPdf,
                                                const QString& pdfFilePath) {
    printer.setResolution(options.m_resolutionDpi);
    printer.setPageSize(QPageSize(options.m_paperSize));
    printer.setPageOrientation(options.m_isLandscape
                                   ? QPageLayout::Orientation::Landscape
                                   : QPageLayout::Orientation::Portrait);
    printer.setPageMargins(options.m_marginsMm, QPageLayout::Millimeter);

    if (toPdf) {
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(pdfFilePath);
    }
}

QRectF LC_PrintableHtmlRenderer::paintRectPixels(const QPrinter& printer, const LC_PrintablePageOptions& options) {
    return printer.pageLayout().paintRectPixels(options.m_resolutionDpi);
}

qreal LC_PrintableHtmlRenderer::calculateMaxContentHeight(const QRectF& pageRect, const LC_PrintablePageOptions& options) {
    return pageRect.height() - options.m_headerHeight - options.m_footerHeight;
}

void LC_PrintableHtmlRenderer::drawPageChrome(QPainter& painter,
                                              const QRectF& pageRect,
                                              int pageIndex,
                                              int totalPages,
                                              const LC_PrintablePageOptions& options,
                                              const QPixmap& logoPixmap) {
    const qreal contentWidth = pageRect.width();

    painter.save();

    if (!logoPixmap.isNull()) {
        painter.drawPixmap(QRectF(0.0, 0.0, 22.0, 22.0),
                           logoPixmap.scaled(44, 44, Qt::KeepAspectRatio, Qt::SmoothTransformation),
                           QRectF(0.0, 0.0, 44.0, 44.0));
    }

    QFont titleFont = painter.font();
    titleFont.setPointSize(11);
    titleFont.setBold(true);

    QFont subFont = painter.font();
    subFont.setPointSize(8);
    subFont.setBold(false);

    const qreal titleLeft = !logoPixmap.isNull() ? 28.0 : 0.0;
    const qreal titleWidth = qMax(0.0, contentWidth - 180.0 - titleLeft - 2.0);

    painter.setFont(titleFont);
    painter.setPen(QColor(QStringLiteral("#111827")));
    if (!options.m_subtitle.isEmpty()) {
        painter.drawText(QRectF(titleLeft, 0.0, titleWidth, 16.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         options.m_title);

        painter.setFont(subFont);
        painter.setPen(QColor(QStringLiteral("#4b5563")));
        painter.drawText(QRectF(titleLeft, 16.0, titleWidth, 14.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         options.m_subtitle);
    }
    else {
        painter.drawText(QRectF(titleLeft, 0.0, titleWidth, 30.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         options.m_title);
    }

    painter.setFont(subFont);
    painter.setPen(QColor(QStringLiteral("#4b5563")));
    if (!options.m_dateText.isEmpty()) {
        painter.drawText(QRectF(contentWidth - 180.0, 0.0, 180.0, 16.0),
                         Qt::AlignRight | Qt::AlignVCenter,
                         options.m_dateText);
    }
    if (!options.m_versionText.isEmpty()) {
        painter.drawText(QRectF(contentWidth - 180.0, 16.0, 180.0, 14.0),
                         Qt::AlignRight | Qt::AlignVCenter,
                         options.m_versionText);
    }

    painter.setPen(QPen(QColor(QStringLiteral("#9ca3af")), 0.75));
    painter.drawLine(QPointF(0.0, 36.0), QPointF(contentWidth, 36.0));

    const qreal footerY = pageRect.height() - options.m_footerHeight + 4.0;
    painter.drawLine(QPointF(0.0, footerY), QPointF(contentWidth, footerY));

    painter.setFont(subFont);
    painter.setPen(QColor(QStringLiteral("#6b7280")));
    if (!options.m_footerLeftText.isEmpty()) {
        painter.drawText(QRectF(0.0, footerY + 3.0, contentWidth / 2.0, 14.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         options.m_footerLeftText);
    }

    const QString pageStr = tr("Page %1 of %2").arg(pageIndex + 1).arg(totalPages);
    painter.drawText(QRectF(contentWidth / 2.0, footerY + 3.0, contentWidth / 2.0, 14.0),
                     Qt::AlignRight | Qt::AlignVCenter,
                     pageStr);

    painter.restore();
}

bool LC_PrintableHtmlRenderer::renderPrepackedPages(
    QPainter& painter,
    QPrinter& printer,
    const QList<QString>& pageHtmls,
    const QMap<QUrl, QPixmap>& resources,
    const LC_PrintablePageOptions& options,
    const std::function<bool(int currentPage, int totalPages)>& progressCallback) {
    const int totalPages = static_cast<int>(pageHtmls.size());
    if (totalPages == 0) {
        return true;
    }

    const QRectF pageRect = paintRectPixels(printer, options);
    const qreal contentWidth = pageRect.width();
    const qreal maxContentHeight = calculateMaxContentHeight(pageRect, options);
    const QPixmap logoPix = !options.m_logoResourcePath.isEmpty()
                                ? QPixmap(options.m_logoResourcePath)
                                : QPixmap();

    LC_PrintableIconDocument pageDoc;
    if (pageDoc.documentLayout() != nullptr) {
        pageDoc.documentLayout()->setPaintDevice(&printer);
    }
    pageDoc.setPreloadedResources(resources);

    for (int currentPage = 0; currentPage < totalPages; ++currentPage) {
        if (progressCallback != nullptr) {
            if (!progressCallback(currentPage, totalPages)) {
                return false;
            }
        }

        if (currentPage > 0) {
            printer.newPage();
        }

        drawPageChrome(painter, pageRect, currentPage, totalPages, options, logoPix);

        pageDoc.setHtml(pageHtmls.at(currentPage));
        pageDoc.setPageSize(QSizeF(contentWidth, maxContentHeight));

        painter.save();
        painter.setClipRect(QRectF(0.0, options.m_headerHeight, contentWidth, maxContentHeight));
        painter.translate(0.0, options.m_headerHeight);
        pageDoc.drawContents(&painter, QRectF(0.0, 0.0, contentWidth, maxContentHeight));
        painter.restore();
    }

    return true;
}

bool LC_PrintableHtmlRenderer::renderContinuousDocument(
    QPainter& painter,
    QPrinter& printer,
    QTextDocument& document,
    const LC_PrintablePageOptions& options,
    const std::function<bool(int currentPage, int totalPages)>& progressCallback) {
    const QRectF pageRect = paintRectPixels(printer, options);
    const qreal contentWidth = pageRect.width();
    const qreal maxContentHeight = calculateMaxContentHeight(pageRect, options);
    const QPixmap logoPix = !options.m_logoResourcePath.isEmpty()
                                ? QPixmap(options.m_logoResourcePath)
                                : QPixmap();

    document.setPageSize(QSizeF(contentWidth, maxContentHeight));
    const int totalPages = qMax(1, document.pageCount());

    for (int currentPage = 0; currentPage < totalPages; ++currentPage) {
        if (progressCallback != nullptr) {
            if (!progressCallback(currentPage, totalPages)) {
                return false;
            }
        }

        if (currentPage > 0) {
            printer.newPage();
        }

        drawPageChrome(painter, pageRect, currentPage, totalPages, options, logoPix);

        const qreal pageTopY = static_cast<qreal>(currentPage) * maxContentHeight;

        painter.save();
        painter.setClipRect(QRectF(0.0, options.m_headerHeight, contentWidth, maxContentHeight));
        painter.translate(0.0, options.m_headerHeight - pageTopY);
        document.drawContents(&painter, QRectF(0.0, pageTopY, contentWidth, maxContentHeight));
        painter.restore();
    }

    return true;
}
