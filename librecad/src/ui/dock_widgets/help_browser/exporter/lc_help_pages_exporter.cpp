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

#include "lc_help_pages_exporter.h"

#include <algorithm>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QMessageBox>
#include "lc_category_browser_widget.h"
#include "lc_dlg_help_export_options.h"
#include "lc_help_pdf_generator.h"
#include "lc_help_pages_provider.h"
#include "lc_help_browser_widget_options.h"
#include "lc_print_export_helper.h"
#include "lc_progress_dialog.h"
#include "lc_wait_cursor_guard.h"
#include "main.h"

LC_HelpPagesExporter::LC_HelpPagesExporter(Context context)
    : m_context(std::move(context)) {}

void LC_HelpPagesExporter::exportManual() {
    LC_HelpExportOptions pdfOptions;
    pdfOptions.m_title = tr("LibreCAD Reference Manual");
    pdfOptions.m_includeInvocation = m_context.m_docsOptions.m_includeInvocation;
    pdfOptions.m_paperSize = (QLocale().measurementSystem() == QLocale::ImperialSystem)
                                 ? LC_HelpPrintPaperSize::Letter
                                 : LC_HelpPrintPaperSize::A4;

    const LC_HelpPagesProvider* transientProvider = findTransientProvider();
    if (transientProvider != nullptr) {
        pdfOptions.m_targetPageId = QStringLiteral("transient");
        pdfOptions.m_currentPageLabel = transientProvider->transientPdfPageLabel();
    }
    else if (!m_context.m_activePageId.isEmpty() && m_context.m_activePageId != QStringLiteral("home")) {
        if (const LC_CategoryPageInterface* activePage = pageById(m_context.m_activePageId); activePage != nullptr) {
            pdfOptions.m_targetPageId = activePage->id();
            pdfOptions.m_currentPageLabel = activePage->displayName();
            const QString parentId = activePage->parentId();
            if (!parentId.isEmpty()) {
                if (const LC_CategoryPageInterface* parentPage = pageById(parentId); parentPage != nullptr) {
                    pdfOptions.m_targetGroupId = parentPage->id();
                    pdfOptions.m_parentGroupLabel = parentPage->displayName();
                }
            }
        }
    }

    LC_DlgHelpExportOptions optionsDialog(m_context.m_parentWidget, pdfOptions);
    if (optionsDialog.exec() != QDialog::Accepted) {
        return;
    }

    LC_HelpExportOptions effectiveOptions = pdfOptions;
    if (effectiveOptions.m_primaryFontFamily.isEmpty()) {
        effectiveOptions.m_primaryFontFamily = m_context.m_docsOptions.m_primaryFontFamily;
    }
    if (effectiveOptions.m_monospaceFontFamily.isEmpty()) {
        effectiveOptions.m_monospaceFontFamily = m_context.m_docsOptions.m_monospaceFontFamily;
    }

    const QString versionText = QStringLiteral("LibreCAD %1").arg(XSTR(LC_VERSION));
    const QString dateText = QLocale().toString(QDate::currentDate(), QLocale::LongFormat);

    if (effectiveOptions.m_destination == LC_HelpExportDestination::SingleHtmlFile) {
        exportSingleHtmlManual(effectiveOptions, versionText, dateText);
        return;
    }
    if (effectiveOptions.m_destination == LC_HelpExportDestination::MultiPageHtmlDir) {
        exportMultiPageHtmlManual(effectiveOptions, versionText, dateText);
        return;
    }

    const QString pureCss = LC_HelpHtmlRenderer::buildPdfCssRules(effectiveOptions.m_bodyFontPt, effectiveOptions.m_primaryFontFamily,
                                                                  effectiveOptions.m_monospaceFontFamily);

    LC_HelpPdfGenerator::generate(m_context.m_parentWidget, effectiveOptions, pureCss, versionText, tr("LibreCAD Reference Manual"),
                                  [this, &effectiveOptions, &versionText, &dateText](
                                  const QHash<QString, int>& anchorPages, bool isMeasurePass, int maxImageWidthPx,
                                  const LC_HelpPdfGenerator::ChunkProgressCallback& progressCallback) {
                                      return buildMultiProviderPdfChunks(effectiveOptions, versionText, dateText, anchorPages,
                                                                         isMeasurePass, maxImageWidthPx, LC_HelpRenderMode::Pdf,
                                                                         progressCallback);
                                  });
}

const LC_HelpPagesProvider* LC_HelpPagesExporter::findTransientProvider() const {
    if (!m_context.m_hasTransientPage) {
        return nullptr;
    }
    for (const LC_HelpPagesProvider* provider : m_context.m_providers) {
        if (provider != nullptr && provider->hasTransientPdfPage()) {
            return provider;
        }
    }
    return nullptr;
}

const LC_CategoryPageInterface* LC_HelpPagesExporter::pageById(const QString& pageId) const {
    if (pageId.isEmpty() || m_context.m_pageById == nullptr) {
        return nullptr;
    }
    return m_context.m_pageById(pageId);
}

QStringList LC_HelpPagesExporter::childPageIds(const QString& parentId) const {
    if (m_context.m_childPageIds == nullptr) {
        return {};
    }
    return m_context.m_childPageIds(parentId);
}

const LC_HelpPagesProvider* LC_HelpPagesExporter::providerForPdfPage(const QString& pageId) const {
    if (pageId.isEmpty()) {
        return nullptr;
    }
    for (const LC_HelpPagesProvider* provider : m_context.m_providers) {
        if (provider != nullptr && provider->ownsPdfPage(pageId)) {
            return provider;
        }
    }
    return nullptr;
}

QStringList LC_HelpPagesExporter::sortedPdfRootPageIds() const {
    QStringList rootIds = childPageIds(QString());
    std::stable_sort(rootIds.begin(), rootIds.end(), [this](const QString& a, const QString& b) {
        const LC_HelpPagesProvider* provA = providerForPdfPage(a);
        const LC_HelpPagesProvider* provB = providerForPdfPage(b);
        const int orderA = (provA != nullptr) ? provA->pdfSortOrder() : 1000;
        const int orderB = (provB != nullptr) ? provB->pdfSortOrder() : 1000;
        return orderA < orderB;
    });
    return rootIds;
}

void LC_HelpPagesExporter::collectPdfTreeTocEntries(const QString& pageId, int depth, QList<LC_HelpPdfTocEntry>& outEntries) const {
    if (pageId.isEmpty()) {
        return;
    }

    const LC_CategoryPageInterface* page = pageById(pageId);
    const LC_HelpPagesProvider* provider = providerForPdfPage(pageId);
    if (page != nullptr && provider != nullptr) {
        outEntries.append({provider->pdfAnchorForPage(pageId), page->displayName(), depth, provider->isPdfGroupPage(pageId)});
    }

    for (const QString& childId : childPageIds(pageId)) {
        collectPdfTreeTocEntries(childId, depth + 1, outEntries);
    }
}

bool LC_HelpPagesExporter::appendPdfTreeChunks(const QString& pageId, int depth, const QString& parentPageId, const QString& parentTitle,
                                               const LC_HelpExportOptions& pdfOptions, const LC_HelpHtmlOptions& htmlOptions,
                                               bool& hasEmittedContent, QList<LC_HelpPdfChunk>& outChunks, int totalSteps,
                                               const ProgressCallback& progressCallback) const {
    if (pageId.isEmpty()) {
        return true;
    }

    const LC_CategoryPageInterface* page = pageById(pageId);
    const LC_HelpPagesProvider* provider = providerForPdfPage(pageId);
    if (page != nullptr && provider != nullptr) {
        provider->appendPdfTreeNodeChunk(pageId, depth, parentPageId, parentTitle, pdfOptions, m_context.m_docsOptions, htmlOptions,
                                         hasEmittedContent, outChunks);
        if (progressCallback != nullptr && !progressCallback(static_cast<int>(outChunks.size()), totalSteps, page->displayName())) {
            return false;
        }
    }

    const QString currentTitle = (page != nullptr) ? page->displayName() : QString();
    for (const QString& childId : childPageIds(pageId)) {
        if (!appendPdfTreeChunks(childId, depth + 1, pageId, currentTitle, pdfOptions, htmlOptions, hasEmittedContent, outChunks,
                                 totalSteps, progressCallback)) {
            return false;
        }
    }
    return true;
}

QList<LC_HelpPdfChunk> LC_HelpPagesExporter::buildMultiProviderPdfChunks(const LC_HelpExportOptions& pdfOptions, const QString& versionText,
                                                                         const QString& dateText, const QHash<QString, int>& anchorPages,
                                                                         bool isMeasurePass, int maxImageWidthPx,
                                                                         LC_HelpRenderMode renderMode,
                                                                         const ProgressCallback& progressCallback,
                                                                         QList<LC_HelpPdfTocEntry>* outTocEntries) const {
    QList<LC_HelpPdfChunk> chunks;
    const LC_HelpPagesProvider* transientProvider = findTransientProvider();

    LC_HelpHtmlOptions pdfHtmlOptions;
    pdfHtmlOptions.m_mode = renderMode;
    pdfHtmlOptions.m_compactLayout = false;
    pdfHtmlOptions.m_bodyFontPt = pdfOptions.m_bodyFontPt;
    pdfHtmlOptions.m_primaryFontFamily = pdfOptions.m_primaryFontFamily;
    pdfHtmlOptions.m_monospaceFontFamily = pdfOptions.m_monospaceFontFamily;
    pdfHtmlOptions.m_maxImageWidthPx = maxImageWidthPx;
    pdfHtmlOptions.m_includePdfNavLinks = (pdfOptions.m_destination != LC_HelpExportDestination::Printer) && pdfOptions.
        m_includeNavigationLinks && (pdfOptions.m_scope != LC_HtmlExportScope::CurrentPage);

    const QString baseTitle = pdfOptions.m_title.isEmpty() ? tr("LibreCAD Reference Manual") : pdfOptions.m_title;

    const QString coverTitle = buildScopedTitle(pdfOptions);
    QString coverMetaCount;
    QList<LC_HelpPdfTocEntry> tocEntries;
    QStringList scopeRootIds;

    if (pdfOptions.m_scope == LC_HtmlExportScope::WholeManual) {
        scopeRootIds = sortedPdfRootPageIds();
        for (const QString& rootId : scopeRootIds) {
            collectPdfTreeTocEntries(rootId, 0, tocEntries);
        }

        int topicCount = 0;
        for (const LC_HelpPdfTocEntry& entry : tocEntries) {
            if (!entry.m_isGroup) {
                ++topicCount;
            }
        }
        coverMetaCount = tr("%1 topics across %2 sections").arg(topicCount).arg(static_cast<int>(scopeRootIds.size()));
    }
    else if (pdfOptions.m_scope == LC_HtmlExportScope::ParentGroup) {
        if (!pdfOptions.m_targetGroupId.isEmpty()) {
            scopeRootIds.append(pdfOptions.m_targetGroupId);
            collectPdfTreeTocEntries(pdfOptions.m_targetGroupId, 0, tocEntries);

            int topicCount = 0;
            for (const LC_HelpPdfTocEntry& entry : tocEntries) {
                if (!entry.m_isGroup) {
                    ++topicCount;
                }
            }
            coverMetaCount = tr("%1 topics").arg(topicCount);
        }
    }
    else if (pdfOptions.m_scope == LC_HtmlExportScope::CurrentPage) {
        if (transientProvider == nullptr && !pdfOptions.m_targetPageId.isEmpty()) {
            const LC_HelpPagesProvider* provider = providerForPdfPage(pdfOptions.m_targetPageId);
            const LC_CategoryPageInterface* page = pageById(pdfOptions.m_targetPageId);
            if (provider != nullptr && page != nullptr) {
                tocEntries.append({
                    provider->pdfAnchorForPage(pdfOptions.m_targetPageId),
                    page->displayName(),
                    0,
                    provider->isPdfGroupPage(pdfOptions.m_targetPageId)
                });
            }
        }
    }

    if (outTocEntries != nullptr) {
        *outTocEntries = tocEntries;
    }

    bool hasEmittedContent = false;
    const bool includeCover = (pdfOptions.m_scope != LC_HtmlExportScope::CurrentPage) || pdfOptions.m_includePlaceholderLegend || pdfOptions
       .m_includeToc;

    if (includeCover) {
        QString coverHtml = LC_HelpHtmlRenderer::renderPdfCoverHtml(coverTitle, {versionText, dateText, coverMetaCount},
                                                                    pdfOptions.m_includePlaceholderLegend);
        if (renderMode == LC_HelpRenderMode::HtmlExport) {
            coverHtml.prepend(LC_HelpHtmlRenderer::renderPageAnchor(QStringLiteral("pdf-cover")));
        }
        chunks.append({tr("Cover"), coverHtml, false});
        hasEmittedContent = true;
    }

    if (renderMode != LC_HelpRenderMode::HtmlExport && pdfOptions.m_includeToc && !tocEntries.isEmpty()) {
        const QString tocHtml = LC_HelpHtmlRenderer::renderPdfMasterToc(tocEntries, anchorPages, isMeasurePass);
        if (!tocHtml.isEmpty()) {
            chunks.append({tr("Table of Contents"), tocHtml, hasEmittedContent});
            hasEmittedContent = true;
        }
    }

    if (pdfOptions.m_scope == LC_HtmlExportScope::CurrentPage) {
        if (transientProvider != nullptr) {
            transientProvider->appendTransientPdfChunk(pdfOptions, m_context.m_docsOptions, pdfHtmlOptions, hasEmittedContent, chunks);
        }
        else if (!pdfOptions.m_targetPageId.isEmpty()) {
            const LC_HelpPagesProvider* provider = providerForPdfPage(pdfOptions.m_targetPageId);
            if (provider != nullptr) {
                provider->appendPdfSinglePageChunk(pdfOptions.m_targetPageId, pdfOptions.m_targetGroupId, pdfOptions.m_parentGroupLabel,
                                                   pdfOptions, m_context.m_docsOptions, pdfHtmlOptions, hasEmittedContent, chunks);
            }
        }
        return chunks;
    }

    const int totalSteps = qMax(1, static_cast<int>(tocEntries.size()));
    for (const QString& rootId : scopeRootIds) {
        if (!appendPdfTreeChunks(rootId, 0, QString(), QString(), pdfOptions, pdfHtmlOptions, hasEmittedContent, chunks, totalSteps,
                                 progressCallback)) {
            return {};
        }
    }

    return chunks;
}

QString LC_HelpPagesExporter::buildExportPageFilename(const QString& pageId, const QString& entryPageId,
                                                      QSet<QString>& usedFilenames) const {
    if (pageId == entryPageId) {
        return QStringLiteral("index.html");
    }
    QString base = pageId;
    base.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]+")), QStringLiteral("-"));
    if (base.isEmpty()) {
        base = QStringLiteral("page");
    }
    QString candidate = base + QStringLiteral(".html");
    int suffix = 2;
    while (usedFilenames.contains(candidate)) {
        candidate = QStringLiteral("%1-%2.html").arg(base).arg(suffix++);
    }
    usedFilenames.insert(candidate);
    return candidate;
}

void LC_HelpPagesExporter::collectExportPageIds(const QString& pageId, QStringList& outIds) const {
    if (pageId.isEmpty()) {
        return;
    }
    outIds.append(pageId);
    for (const QString& childId : childPageIds(pageId)) {
        collectExportPageIds(childId, outIds);
    }
}

std::unique_ptr<LC_ProgressDialog> LC_HelpPagesExporter::createProgressDialog(const QString& dlgName, const QString& initialLabel,
                                                                              int maximum) const {
    auto progress = std::make_unique<LC_ProgressDialog>(m_context.m_parentWidget, dlgName, initialLabel, tr("Cancel"), 0, maximum);
    progress->setWindowTitle(tr("Export Reference Manual"));
    progress->setWindowModality(Qt::WindowModal);
    progress->setMinimumDuration(250);
    progress->setCancelButtonVisible(true);
    progress->setValue(0);
    return progress;
}

bool LC_HelpPagesExporter::updateProgress(LC_ProgressDialog* progress, int value, const QString& label) {
    if (progress == nullptr) {
        return true;
    }
    if (!label.isEmpty()) {
        progress->setLabelText(label);
    }
    progress->setValue(value);
    QApplication::processEvents();
    return !progress->wasCanceled();
}

bool LC_HelpPagesExporter::writeHtmlFile(const QString& filePath, const QString& content, QStringList& createdFiles) const {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(m_context.m_parentWidget, tr("Export Failed"), tr("Could not write HTML file:\n%1").arg(filePath));
        return false;
    }
    const QByteArray bytes = content.toUtf8();
    const qint64 written = file.write(bytes);
    file.close();
    if (written != bytes.size()) {
        QFile::remove(filePath);
        QMessageBox::warning(m_context.m_parentWidget, tr("Export Failed"), tr("Could not write HTML file:\n%1").arg(filePath));
        return false;
    }
    createdFiles.append(filePath);
    return true;
}

void LC_HelpPagesExporter::cleanupHtmlExportArtifacts(const QStringList& createdFiles, const QString& createdAssetsDir,
                                                      const QString& createdOutDir) {
    for (const QString& filePath : createdFiles) {
        if (!filePath.isEmpty() && QFile::exists(filePath)) {
            QFile::remove(filePath);
        }
    }
    if (!createdAssetsDir.isEmpty()) {
        QDir().rmdir(createdAssetsDir);
    }
    if (!createdOutDir.isEmpty()) {
        QDir().rmdir(createdOutDir);
    }
}

bool LC_HelpPagesExporter::exportSingleHtmlManual(const LC_HelpExportOptions& options, const QString& versionText,
                                                  const QString& dateText) {
    if (options.m_htmlFilePath.isEmpty()) {
        return false;
    }

    auto progress = createProgressDialog(QStringLiteral("DocsSingleHtmlExportProgress"), tr("Preparing HTML manual..."), 100);
    QApplication::processEvents();

    QString fullHtml;
    {
        const LC_WaitCursorGuard cursorGuard;

        const auto chunkProgress = [&progress](int current, int total, const QString& label) -> bool {
            const int pct = (current * 70) / qMax(1, total);
            return updateProgress(progress.get(), pct, tr("Building %1 / %2: %3...").arg(current).arg(total).arg(label));
        };

        QList<LC_HelpPdfTocEntry> tocEntries;
        const QList<LC_HelpPdfChunk> chunks = buildMultiProviderPdfChunks(options, versionText, dateText, QHash<QString, int>{}, false, 920,
                                                                          LC_HelpRenderMode::HtmlExport, chunkProgress, &tocEntries);

        if (progress->wasCanceled() || chunks.isEmpty()) {
            return false;
        }

        if (!updateProgress(progress.get(), 75, tr("Resolving links..."))) {
            return false;
        }
        QString combinedBody;
        for (const LC_HelpPdfChunk& chunk : chunks) {
            combinedBody += chunk.m_html;
        }
        const QString unlinkedBody = LC_HelpHtmlRenderer::unlinkMissingAnchorsInSingleHtml(combinedBody);

        if (!updateProgress(progress.get(), 85, tr("Embedding resources..."))) {
            return false;
        }
        QString extraCss;
        const QString inlinedBody = LC_HelpHtmlRenderer::rewriteHtmlResourcesInline(unlinkedBody, extraCss);

        if (!updateProgress(progress.get(), 95, tr("Writing HTML file..."))) {
            return false;
        }

        QString sidebarHtml;
        QString scriptHtml;
        const bool includeSidebar = options.m_includeToc && (options.m_scope != LC_HtmlExportScope::CurrentPage) && !tocEntries.isEmpty();
        if (includeSidebar) {
            QList<LC_HelpSidebarEntry> sidebarEntries;
            sidebarEntries.reserve(tocEntries.size() + 1);
            sidebarEntries.append({QStringLiteral("#pdf-cover"), tr("Cover"), 0, false});
            for (const LC_HelpPdfTocEntry& entry : tocEntries) {
                sidebarEntries.append({
                    QStringLiteral("#") + entry.m_anchor,
                    entry.m_label,
                    entry.m_depth,
                    entry.m_isGroup
                });
            }
            sidebarHtml = LC_HelpHtmlRenderer::renderHtmlSidebarToc(
                tr("Table of Contents"), sidebarEntries, QStringLiteral("#pdf-cover"));
            scriptHtml = LC_HelpHtmlRenderer::renderHtmlSidebarScript(true);
        }

        const QString title = resolveSingleHtmlTitle(options);
        const QString css = LC_HelpHtmlRenderer::buildHtmlExportStylesheet(options.m_bodyFontPt, extraCss, options.m_primaryFontFamily,
                                                                           options.m_monospaceFontFamily);
        fullHtml = LC_HelpHtmlRenderer::wrapBrowserHtmlDocument(title, css, QStringLiteral("action-doc"), inlinedBody, sidebarHtml,
                                                                scriptHtml);
    }

    QStringList createdFiles;
    if (!writeHtmlFile(options.m_htmlFilePath, fullHtml, createdFiles)) {
        return false;
    }

    progress->setValue(100);
    progress.reset();

    const QFileInfo fileInfo(options.m_htmlFilePath);
    const QString absFile = fileInfo.absoluteFilePath();
    LC_PrintExportHelper::showExportCompletionConfirmation(
        m_context.m_parentWidget,
        tr("Reference Manual HTML exported successfully."),
        absFile,
        fileInfo.absolutePath(),
        absFile,
        tr("Open in Browser"));
    return true;
    return true;
}

bool LC_HelpPagesExporter::exportMultiPageHtmlManual(const LC_HelpExportOptions& options, const QString& versionText,
                                                     const QString& dateText) {
    if (options.m_htmlDirPath.isEmpty()) {
        return false;
    }

    const QDir outDir(options.m_htmlDirPath);
    const bool outDirExisted = outDir.exists();
    if (!outDirExisted && !QDir().mkpath(options.m_htmlDirPath)) {
        QMessageBox::warning(m_context.m_parentWidget, tr("Export Failed"),
                             tr("Could not create output folder:\n%1").arg(options.m_htmlDirPath));
        return false;
    }

    const QString createdOutDir = outDirExisted ? QString() : options.m_htmlDirPath;
    const QString assetsDirPath = outDir.filePath(QStringLiteral("assets"));
    const bool assetsDirExisted = QDir(assetsDirPath).exists();
    QStringList createdFiles;
    QHash<QString, QString> resourceToAssetRelPath;

    auto cleanup = [&]() {
        for (const QString& relPath : resourceToAssetRelPath) {
            createdFiles.append(outDir.filePath(relPath));
        }
        const QString createdAssetsDir = assetsDirExisted ? QString() : assetsDirPath;
        cleanupHtmlExportArtifacts(createdFiles, createdAssetsDir, createdOutDir);
    };

    const LC_HelpPagesProvider* transientProvider = findTransientProvider();

    QStringList pageIds;
    QString entryPageId;
    if (options.m_scope == LC_HtmlExportScope::WholeManual) {
        entryPageId = QStringLiteral("home");
        pageIds.append(entryPageId);
        for (const QString& rootId : sortedPdfRootPageIds()) {
            collectExportPageIds(rootId, pageIds);
        }
    }
    else if (options.m_scope == LC_HtmlExportScope::ParentGroup) {
        entryPageId = options.m_targetGroupId;
        collectExportPageIds(options.m_targetGroupId, pageIds);
    }
    else {
        entryPageId = (transientProvider != nullptr) ? QStringLiteral("transient") : options.m_targetPageId;
        if (!entryPageId.isEmpty()) {
            pageIds.append(entryPageId);
        }
    }

    if (pageIds.isEmpty()) {
        cleanup();
        return false;
    }

    QSet<QString> usedFilenames{QStringLiteral("index.html")};
    QHash<QString, QString> pageIdToFilename;
    for (const QString& id : pageIds) {
        pageIdToFilename.insert(id, buildExportPageFilename(id, entryPageId, usedFilenames));
    }

    const bool includeSidebar = options.m_includeToc && (options.m_scope != LC_HtmlExportScope::CurrentPage);
    QList<LC_HelpSidebarEntry> baseSidebarEntries;
    if (includeSidebar) {
        QList<LC_HelpPdfTocEntry> tocEntries;
        if (options.m_scope == LC_HtmlExportScope::WholeManual) {
            for (const QString& rootId : sortedPdfRootPageIds()) {
                collectPdfTreeTocEntries(rootId, 0, tocEntries);
            }
        }
        else if (options.m_scope == LC_HtmlExportScope::ParentGroup) {
            collectPdfTreeTocEntries(options.m_targetGroupId, 0, tocEntries);
        }

        QHash<QString, QString> anchorToFilename;
        for (auto it = pageIdToFilename.cbegin(); it != pageIdToFilename.cend(); ++it) {
            const LC_HelpPagesProvider* prov = providerForPdfPage(it.key());
            if (prov != nullptr) {
                anchorToFilename.insert(prov->pdfAnchorForPage(it.key()), it.value());
            }
        }

        baseSidebarEntries.reserve(tocEntries.size() + 1);
        if (options.m_scope == LC_HtmlExportScope::WholeManual) {
            baseSidebarEntries.append({pageIdToFilename.value(QStringLiteral("home")), tr("Home"), 0, false});
        }
        for (const LC_HelpPdfTocEntry& entry : tocEntries) {
            baseSidebarEntries.append({
                anchorToFilename.value(entry.m_anchor),
                entry.m_label,
                entry.m_depth,
                entry.m_isGroup
            });
        }
    }

    LC_HelpBrowserWidgetOptions exportDocsOptions = m_context.m_docsOptions;
    exportDocsOptions.m_includeInvocation = options.m_includeInvocation;
    exportDocsOptions.m_includeToc = options.m_includeActionToc;
    exportDocsOptions.m_showRelatedActions = options.m_showRelatedActions;
    exportDocsOptions.m_showRunToolLink = false;

    LC_HelpHtmlOptions htmlOpts;
    htmlOpts.m_mode = LC_HelpRenderMode::HtmlExport;
    htmlOpts.m_compactLayout = false;
    htmlOpts.m_bodyFontPt = options.m_bodyFontPt;
    htmlOpts.m_primaryFontFamily = options.m_primaryFontFamily;
    htmlOpts.m_monospaceFontFamily = options.m_monospaceFontFamily;
    htmlOpts.m_includePdfNavLinks = options.m_includeNavigationLinks;
    htmlOpts.m_multiPageHtml = true;
    htmlOpts.m_maxImageWidthPx = 920;

    const QString css = LC_HelpHtmlRenderer::buildHtmlExportStylesheet(options.m_bodyFontPt, QString(), options.m_primaryFontFamily,
                                                                       options.m_monospaceFontFamily);

    const int totalSteps = qMax(1, static_cast<int>(pageIds.size()));
    auto progress = createProgressDialog(QStringLiteral("DocsHtmlExportProgress"), tr("Exporting HTML manual..."), totalSteps);
    QApplication::processEvents();

    bool completed = false;
    {
        const LC_WaitCursorGuard cursorGuard;
        const QString scriptHtml = (includeSidebar && !baseSidebarEntries.isEmpty())
                                       ? LC_HelpHtmlRenderer::renderHtmlSidebarScript(false)
                                       : QString();

        auto writeHtmlPage = [&](const QString& fileName, const QString& pageTitle, const QString& rawBody) -> bool {
            const QString linkedBody = LC_HelpHtmlRenderer::rewriteLinksForMultiPageHtml(rawBody, pageIdToFilename, fileName);
            const QString finalBody = LC_HelpHtmlRenderer::rewriteHtmlResourcesToAssetsDir(
                linkedBody, assetsDirPath, QStringLiteral("assets/"), resourceToAssetRelPath);
            const QString sidebarHtml = (includeSidebar && !baseSidebarEntries.isEmpty())
                                            ? LC_HelpHtmlRenderer::renderHtmlSidebarToc(
                                                tr("Table of Contents"), baseSidebarEntries, fileName)
                                            : QString();
            const QString fullHtml = LC_HelpHtmlRenderer::wrapBrowserHtmlDocument(
                pageTitle, css, QStringLiteral("action-doc"), finalBody, sidebarHtml, scriptHtml);

            return writeHtmlFile(outDir.filePath(fileName), fullHtml, createdFiles);
        };

        bool failedOrCanceled = false;
        for (int i = 0; i < static_cast<int>(pageIds.size()); ++i) {
            const QString& id = pageIds.at(i);
            const QString& fileName = pageIdToFilename.value(id);

            if (!updateProgress(progress.get(), i, tr("Exporting %1 / %2...").arg(i + 1).arg(static_cast<int>(pageIds.size())))) {
                failedOrCanceled = true;
                break;
            }

            QString pageTitle;
            QString body;

            if (id == QStringLiteral("home")) {
                pageTitle = options.m_title.isEmpty() ? tr("LibreCAD Reference Manual") : options.m_title;
                if (m_context.m_homeBodyBuilder != nullptr) {
                    body = m_context.m_homeBodyBuilder(htmlOpts, options.m_includePlaceholderLegend);
                }
                body += QStringLiteral("<p class=\"pdf-back-links\">%1 &bull; %2</p>").arg(
                    versionText.toHtmlEscaped(), dateText.toHtmlEscaped());
            }
            else if (id == QStringLiteral("transient") && transientProvider != nullptr) {
                pageTitle = transientProvider->transientPdfPageLabel();
                body = transientProvider->renderTransientHtmlExportPageBody(exportDocsOptions, htmlOpts, LC_HelpNavLinks{});
            }
            else if (const LC_CategoryPageInterface* page = pageById(id); page != nullptr) {
                const LC_HelpPagesProvider* provider = providerForPdfPage(id);
                if (provider != nullptr) {
                    pageTitle = page->displayName();
                    QString parentId = page->parentId();
                    QString parentTitle;
                    if (!parentId.isEmpty() && pageIdToFilename.contains(parentId)) {
                        if (const LC_CategoryPageInterface* parentPage = pageById(parentId); parentPage != nullptr) {
                            parentTitle = parentPage->displayName();
                        }
                    }
                    else if (pageIdToFilename.contains(QStringLiteral("home"))) {
                        parentId = QStringLiteral("home");
                        parentTitle = tr("Home");
                    }
                    else {
                        parentId.clear();
                    }

                    QString upHref;
                    if (!parentId.isEmpty()) {
                        if (parentId == QStringLiteral("home")) {
                            upHref = QStringLiteral("home");
                        }
                        else {
                            upHref = QStringLiteral("page:") + parentId;
                        }
                    }

                    LC_HelpNavLinks navLinks = (m_context.m_navLinksBuilder != nullptr)
                                                   ? m_context.m_navLinksBuilder(id, upHref, parentTitle)
                                                   : LC_HelpNavLinks{};
                    if (id == entryPageId) {
                        navLinks.m_upHref.clear();
                        navLinks.m_upLabel.clear();
                        navLinks.m_upTooltip.clear();
                    }

                    body = provider->renderHtmlExportPageBody(id, parentId, parentTitle, exportDocsOptions, htmlOpts, navLinks);
                }
            }

            if (!body.isEmpty() && !writeHtmlPage(fileName, pageTitle, body)) {
                failedOrCanceled = true;
                break;
            }
        }

        completed = !failedOrCanceled;
    }

    if (!completed) {
        cleanup();
        return false;
    }

    progress->setValue(totalSteps);
    progress.reset();

    const QString absDir = outDir.absolutePath();
    const QString entryFileName = pageIdToFilename.value(entryPageId);
    const QString entryFilePath = !entryFileName.isEmpty() ? outDir.filePath(entryFileName) : QString();
    const QString openFilePath = (!entryFilePath.isEmpty() && QFile::exists(entryFilePath))
                                     ? QFileInfo(entryFilePath).absoluteFilePath()
                                     : QString();

    LC_PrintExportHelper::showExportCompletionConfirmation(
        m_context.m_parentWidget,
        tr("Multi-page HTML manual exported successfully."),
        absDir,
        absDir,
        openFilePath,
        tr("Open in Browser"));
    return true;
}

QString LC_HelpPagesExporter::buildScopedTitle(const LC_HelpExportOptions& options) const {
    const QString baseTitle = options.m_title.isEmpty() ? tr("LibreCAD Reference Manual") : options.m_title;
    const LC_HelpPagesProvider* transientProvider = findTransientProvider();

    if (options.m_scope == LC_HtmlExportScope::ParentGroup) {
        if (!options.m_targetGroupId.isEmpty()) {
            const QString groupTitle = options.m_parentGroupLabel.isEmpty()
                                           ? options.m_targetGroupId
                                           : options.m_parentGroupLabel;
            return QStringLiteral("%1 \u2014 %2").arg(baseTitle, groupTitle);
        }
    }
    else if (options.m_scope == LC_HtmlExportScope::CurrentPage) {
        if (transientProvider != nullptr) {
            const QString pageTitle = transientProvider->transientPdfPageLabel();
            if (!pageTitle.isEmpty()) {
                return QStringLiteral("%1 \u2014 %2").arg(baseTitle, pageTitle);
            }
        }
        else if (!options.m_targetPageId.isEmpty()) {
            const LC_HelpPagesProvider* provider = providerForPdfPage(options.m_targetPageId);
            const LC_CategoryPageInterface* page = pageById(options.m_targetPageId);
            if (provider != nullptr && page != nullptr) {
                return QStringLiteral("%1 \u2014 %2").arg(baseTitle, page->displayName());
            }
        }
    }

    return baseTitle;
}

QString LC_HelpPagesExporter::resolveSingleHtmlTitle(const LC_HelpExportOptions& options) const {
    const QString defaultFile = tr("LibreCAD - Reference Manual.html");
    const QString defaultStem = QFileInfo(defaultFile).completeBaseName();
    const QString fileStem = QFileInfo(options.m_htmlFilePath).completeBaseName();

    const bool isAutoNamed = fileStem.isEmpty()
                             || fileStem.compare(defaultStem, Qt::CaseInsensitive) == 0
                             || fileStem.startsWith(defaultStem + QStringLiteral(" - "), Qt::CaseInsensitive);
    if (!isAutoNamed) {
        return fileStem;
    }

    return buildScopedTitle(options);
}
