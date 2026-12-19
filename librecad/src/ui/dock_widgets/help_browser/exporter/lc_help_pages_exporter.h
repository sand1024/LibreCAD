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

#ifndef LC_HELP_EXPORTER_H
#define LC_HELP_EXPORTER_H

#include <functional>
#include <memory>
#include <QCoreApplication>
#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

#include "lc_help_browser_widget_options.h"
#include "lc_help_html_renderer.h"

class QWidget;
class LC_CategoryPageInterface;
class LC_HelpPagesProvider;
class LC_ProgressDialog;
struct LC_HelpPdfChunk;
struct LC_HelpExportOptions;
struct LC_HelpPdfTocEntry;

class LC_HelpPagesExporter {
    Q_DECLARE_TR_FUNCTIONS(LC_DocsExporter)

public:
    using ProgressCallback = std::function<bool(int current, int total, const QString& label)>;
    using PageLookupFn = std::function<const LC_CategoryPageInterface*(const QString& pageId)>;

    using ChildPagesLookupFn = std::function<QStringList(const QString& parentId)>;
    using NavLinksBuilderFn = std::function<LC_HelpNavLinks(const QString& pageId, const QString& upHref, const QString& upTargetTitle)>;
    using HomeBodyBuilderFn = std::function<QString(const LC_HelpHtmlOptions& htmlOpts, bool includePlaceholderLegend)>;

    struct Context {
        QWidget* m_parentWidget{nullptr};
        QList<const LC_HelpPagesProvider*> m_providers;
        LC_HelpBrowserWidgetOptions m_docsOptions;
        bool m_hasTransientPage{false};
        QString m_activePageId;
        PageLookupFn m_pageById;
        ChildPagesLookupFn m_childPageIds;
        NavLinksBuilderFn m_navLinksBuilder;
        HomeBodyBuilderFn m_homeBodyBuilder;
    };

    explicit LC_HelpPagesExporter(Context context);

    void exportManual();

private:
    const LC_HelpPagesProvider* findTransientProvider() const;
    const LC_CategoryPageInterface* pageById(const QString& pageId) const;
    QStringList childPageIds(const QString& parentId) const;

    const LC_HelpPagesProvider* providerForPdfPage(const QString& pageId) const;
    QStringList sortedPdfRootPageIds() const;
    void collectPdfTreeTocEntries(const QString& pageId, int depth, QList<LC_HelpPdfTocEntry>& outEntries) const;
    bool appendPdfTreeChunks(const QString& pageId, int depth, const QString& parentPageId, const QString& parentTitle,
                             const LC_HelpExportOptions& pdfOptions, const LC_HelpHtmlOptions& htmlOptions, bool& hasEmittedContent,
                             QList<LC_HelpPdfChunk>& outChunks, int totalSteps, const ProgressCallback& progressCallback) const;

    QList<LC_HelpPdfChunk> buildMultiProviderPdfChunks(const LC_HelpExportOptions& pdfOptions, const QString& versionText,
                                                       const QString& dateText, const QHash<QString, int>& anchorPages, bool isMeasurePass,
                                                       int maxImageWidthPx, LC_HelpRenderMode renderMode = LC_HelpRenderMode::Pdf,
                                                       const ProgressCallback& progressCallback = nullptr,
                                                       QList<LC_HelpPdfTocEntry>* outTocEntries = nullptr) const;

    std::unique_ptr<LC_ProgressDialog> createProgressDialog(const QString& dlgName, const QString& initialLabel, int maximum) const;
    static bool updateProgress(LC_ProgressDialog* progress, int value, const QString& label);
    bool writeHtmlFile(const QString& filePath, const QString& content, QStringList& createdFiles) const;
    static void cleanupHtmlExportArtifacts(const QStringList& createdFiles, const QString& createdAssetsDir, const QString& createdOutDir);

    QString buildExportPageFilename(const QString& pageId, const QString& entryPageId, QSet<QString>& usedFilenames) const;
    void collectExportPageIds(const QString& pageId, QStringList& outIds) const;

    QString buildScopedTitle(const LC_HelpExportOptions& options) const;
    QString resolveSingleHtmlTitle(const LC_HelpExportOptions& options) const;

    bool exportSingleHtmlManual(const LC_HelpExportOptions& options, const QString& versionText, const QString& dateText);
    bool exportMultiPageHtmlManual(const LC_HelpExportOptions& options, const QString& versionText, const QString& dateText);

    Context m_context;
};

#endif
