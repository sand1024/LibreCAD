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

#ifndef LC_PRINTABLE_HTML_H
#define LC_PRINTABLE_HTML_H

#include <QCoreApplication>
#include <QHash>
#include <QList>
#include <QMap>
#include <QMarginsF>
#include <QPageSize>
#include <QPixmap>
#include <QRectF>
#include <QString>
#include <QTextDocument>
#include <QUrl>
#include <functional>

class QPainter;
class QPrinter;

class LC_PrintableIconDocument : public QTextDocument {
    Q_OBJECT
public:
    explicit LC_PrintableIconDocument(QObject* parent = nullptr);

    void setIconPixelSize(int size);
    int iconPixelSize() const;

    void setPreloadedResources(const QMap<QUrl, QPixmap>& resources);
    void clearIconCache();

protected:
    QVariant loadResource(int type, const QUrl& name) override;

private:
    /*
     * Loads a raster or SVG file from the Qt resource system at its natural size
     * (SVG scaled into the icon pixel size box). Returns an invalid QVariant when
     * the file cannot be read, so loadResource() falls back to the default
     * QTextDocument lookup instead of swallowing the miss.
     */
    QVariant loadRasterResource(const QString& path);

    int m_iconPixelSize{48};
    QMap<QUrl, QPixmap> m_preloadedResources;
    QHash<QString, QPixmap> m_iconCache;
};

struct LC_PrintablePageOptions {
    QPageSize::PageSizeId m_paperSize{QPageSize::A4};
    bool m_isLandscape{false};
    QMarginsF m_marginsMm{10.0, 10.0, 10.0, 10.0};
    int m_resolutionDpi{96};

    qreal m_headerHeight{44.0};
    qreal m_footerHeight{26.0};
    QString m_logoResourcePath{QStringLiteral(":/images/librecad.png")};
    QString m_title;
    QString m_subtitle;
    QString m_dateText;
    QString m_versionText;
    QString m_footerLeftText;
};

class LC_PrintableHtmlRenderer {
    Q_DECLARE_TR_FUNCTIONS(LC_PrintableHtmlRenderer)
public:
    static void configurePrinter(QPrinter& printer,
                                 const LC_PrintablePageOptions& options,
                                 bool toPdf,
                                 const QString& pdfFilePath);

    static QRectF paintRectPixels(const QPrinter& printer, const LC_PrintablePageOptions& options);
    static qreal calculateMaxContentHeight(const QRectF& pageRect, const LC_PrintablePageOptions& options);

    static void drawPageChrome(QPainter& painter,
                               const QRectF& pageRect,
                               int pageIndex,
                               int totalPages,
                               const LC_PrintablePageOptions& options,
                               const QPixmap& logoPixmap);

    static bool renderPrepackedPages(QPainter& painter,
                                      QPrinter& printer,
                                      const QList<QString>& pageHtmls,
                                      const QMap<QUrl, QPixmap>& resources,
                                      const LC_PrintablePageOptions& options,
                                      const std::function<bool(int currentPage, int totalPages)>& progressCallback = nullptr);

    static bool renderContinuousDocument(QPainter& painter,
                                         QPrinter& printer,
                                         QTextDocument& document,
                                         const LC_PrintablePageOptions& options,
                                         const std::function<bool(int currentPage, int totalPages)>& progressCallback = nullptr);
};

#endif
