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

#include "lc_help_html_renderer.h"

#include <algorithm>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QPixmap>
#include <QRegularExpression>
#include <QSvgRenderer>
#include <QBuffer>
#include <QDir>
#include <QIcon>
#include "rs_debug.h"

namespace {

    QString replaceImgSrcAttr(QString attrs, const QString& newSrc) {
        static const QRegularExpression reSrc(QStringLiteral("(\\bsrc\\s*=\\s*\")([^\"]*)(\")"), QRegularExpression::CaseInsensitiveOption);
        attrs.replace(reSrc, QStringLiteral("\\1") + newSrc + QStringLiteral("\\3"));
        return QStringLiteral("<img") + attrs + QStringLiteral(">");
    }

    QString renderMasterTocHeaderHtml(const QString& title) {
        return QStringLiteral(
            "<div class=\"pdf-anchor-block pdf-page-break\"><a name=\"pdf-toc\">&nbsp;</a></div>"
            "<table class=\"pdf-chapter-header\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">"
            "<tr><td class=\"pdf-chapter-cell\" align=\"left\" valign=\"middle\">"
            "<div class=\"chapter-title\">%1</div>"
            "</td></tr></table>").arg(title.toHtmlEscaped());
    }

    QString formatMasterTocEntryLabel(const LC_HelpPdfTocEntry& entry) {
        return entry.m_isGroup ? QStringLiteral("<strong>%1</strong>").arg(entry.m_label.toHtmlEscaped()) : entry.m_label.toHtmlEscaped();
    }

    QString normalizeResourcePath(const QString& src) {
        if (src.startsWith(QStringLiteral("qrc:/"))) {
            return QStringLiteral(":/") + src.mid(5);
        }
        return src;
    }



    QString extractHtmlAttr(const QString& attrs, const QString& attrName) {
        const QRegularExpression re(
            QStringLiteral("(?:^|\\s)%1\\s*=\\s*\"([^\"]*)\"").arg(QRegularExpression::escape(attrName)),
            QRegularExpression::CaseInsensitiveOption);
        const QRegularExpressionMatch m = re.match(attrs);
        return m.hasMatch() ? m.captured(1) : QString();
    }

    QString unescapeHtmlSimple(QString value) {
        value.replace(QStringLiteral("&amp;"), QStringLiteral("&"));
        value.replace(QStringLiteral("&quot;"), QStringLiteral("\""));
        value.replace(QStringLiteral("&lt;"), QStringLiteral("<"));
        value.replace(QStringLiteral("&gt;"), QStringLiteral(">"));
        return value;
    }

    QString uniqueAssetFilename(const QString& resourcePath, const QString& ext, const QSet<QString>& usedNames) {
        const QFileInfo fi(resourcePath);
        QString base = fi.completeBaseName();
        base.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]+")), QStringLiteral("_"));
        if (base.isEmpty()) {
            base = QStringLiteral("asset");
        }
        QString candidate = QStringLiteral("%1.%2").arg(base, ext);
        int suffix = 2;
        while (usedNames.contains(candidate)) {
            candidate = QStringLiteral("%1_%2.%3").arg(base).arg(suffix++).arg(ext);
        }
        return candidate;
    }

    QSet<QString> collectHtmlAnchors(const QString& html) {
        QSet<QString> anchors;
        static const QRegularExpression reName(
            QStringLiteral("<a\\b[^>]*\\bname\\s*=\\s*\"([^\"]*)\""), QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatchIterator it = reName.globalMatch(html);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            const QString name = unescapeHtmlSimple(m.captured(1));
            if (!name.isEmpty()) {
                anchors.insert(name);
            }
        }
        return anchors;
    }

    QString renderSidebarSubtree(const QList<LC_HelpSidebarEntry>& entries,
                                 int startIndex,
                                 int endIndex,
                                 const QString& activeHref,
                                 bool& outContainsActive) {
        QString html;
        int i = startIndex;
        while (i < endIndex) {
            const LC_HelpSidebarEntry& entry = entries.at(i);
            int childEnd = i + 1;
            while (childEnd < endIndex && entries.at(childEnd).m_depth > entry.m_depth) {
                ++childEnd;
            }

            const bool hasChildren = (childEnd > i + 1);
            const bool isSelfActive = !activeHref.isEmpty() && (entry.m_href == activeHref);
            const QString activeClass = isSelfActive ? QStringLiteral(" class=\"active\"") : QString();
            const QString labelHtml = entry.m_isGroup
                                          ? QStringLiteral("<strong>%1</strong>").arg(entry.m_label.toHtmlEscaped())
                                          : entry.m_label.toHtmlEscaped();
            const QString linkHtml = entry.m_href.isEmpty()
                                         ? QStringLiteral("<span>%1</span>").arg(labelHtml)
                                         : QStringLiteral("<a href=\"%1\"%2>%3</a>").arg(
                                             entry.m_href.toHtmlEscaped(), activeClass, labelHtml);

            if (hasChildren) {
                bool childrenContainActive = false;
                const QString childrenHtml = renderSidebarSubtree(entries, i + 1, childEnd, activeHref, childrenContainActive);
                const bool branchContainsActive = isSelfActive || childrenContainActive;
                if (branchContainsActive) {
                    outContainsActive = true;
                }
                const QString openAttr = branchContainsActive ? QStringLiteral(" open") : QString();
                html += QStringLiteral(
                    "<li class=\"toc-node-group\"><details class=\"toc-group\"%1><summary>%2</summary>"
                    "<ul class=\"toc-tree\">%3</ul></details></li>")
                    .arg(openAttr, linkHtml, childrenHtml);
            }
            else {
                if (isSelfActive) {
                    outContainsActive = true;
                }
                html += QStringLiteral("<li class=\"toc-node-leaf\">%1</li>").arg(linkHtml);
            }

            i = childEnd;
        }
        return html;
    }


    bool pixmapToPngBytes(const QPixmap& pixmap, QByteArray& outBytes, QString& outMimeType, QString& outExtension) {
        if (pixmap.isNull()) {
            return false;
        }
        QByteArray pngBytes;
        QBuffer buf(&pngBytes);
        buf.open(QIODevice::WriteOnly);
        if (!pixmap.save(&buf, "PNG")) {
            return false;
        }
        outBytes = pngBytes;
        outMimeType = QStringLiteral("image/png");
        outExtension = QStringLiteral("png");
        return true;
    }

    bool loadExportResourceBytes(const QString& resourcePath, QByteArray& outBytes, QString& outMimeType, QString& outExtension) {
        QFile file(resourcePath);
        if (file.open(QIODevice::ReadOnly)) {
            const QByteArray raw = file.readAll();
            file.close();

            const QString lower = resourcePath.toLower();
            if (lower.endsWith(QStringLiteral(".lci")) || lower.endsWith(QStringLiteral(".svg"))) {
                const QString text = QString::fromUtf8(raw);
                if (text.contains(QStringLiteral("<svg"), Qt::CaseInsensitive)) {
                    outBytes = raw;
                    outMimeType = QStringLiteral("image/svg+xml");
                    outExtension = QStringLiteral("svg");
                    return true;
                }
            }
            if (lower.endsWith(QStringLiteral(".png"))) {
                outBytes = raw;
                outMimeType = QStringLiteral("image/png");
                outExtension = QStringLiteral("png");
                return true;
            }
            if (lower.endsWith(QStringLiteral(".jpg")) || lower.endsWith(QStringLiteral(".jpeg"))) {
                outBytes = raw;
                outMimeType = QStringLiteral("image/jpeg");
                outExtension = QStringLiteral("jpg");
                return true;
            }
            if (lower.endsWith(QStringLiteral(".gif"))) {
                outBytes = raw;
                outMimeType = QStringLiteral("image/gif");
                outExtension = QStringLiteral("gif");
                return true;
            }
            if (lower.endsWith(QStringLiteral(".webp"))) {
                outBytes = raw;
                outMimeType = QStringLiteral("image/webp");
                outExtension = QStringLiteral("webp");
                return true;
            }
        }

        const QIcon icon(resourcePath);
        if (!icon.isNull()) {
            return pixmapToPngBytes(icon.pixmap(96, 96), outBytes, outMimeType, outExtension);
        }
        return false;
    }

    QString assetHintFromSource(const QString& rawSrc) {
        const QUrl url(rawSrc);
        if (!url.scheme().isEmpty() && !rawSrc.startsWith(QStringLiteral("qrc:/"))) {
            const QString combined = url.host() + url.path();
            if (!combined.isEmpty()) {
                return combined;
            }
        }
        return rawSrc;
    }

    bool resolveResourceBytes(const QString& rawSrc,
                              const QMap<QUrl, QPixmap>& preloadedResources,
                              QString& outCacheKey,
                              QByteArray& outBytes,
                              QString& outMimeType,
                              QString& outExtension) {
        if (!preloadedResources.isEmpty()) {
            const auto preIt = preloadedResources.constFind(QUrl(rawSrc));
            if (preIt != preloadedResources.constEnd()) {
                if (pixmapToPngBytes(preIt.value(), outBytes, outMimeType, outExtension)) {
                    outCacheKey = rawSrc;
                    return true;
                }
            }
        }

        const QString resourcePath = normalizeResourcePath(rawSrc);
        if (!resourcePath.startsWith(QStringLiteral(":/"))) {
            return false;
        }
        if (!loadExportResourceBytes(resourcePath, outBytes, outMimeType, outExtension)) {
            return false;
        }
        outCacheKey = resourcePath;
        return true;
    }
}

QString LC_HelpHtmlRenderer::renderPageAnchor(const QString& anchorId) {
    if (anchorId.isEmpty()) {
        return QString();
    }
    return QStringLiteral("<a name=\"%1\"></a>").arg(anchorId.toHtmlEscaped());
}

QString LC_HelpHtmlRenderer::renderPdfAnchorBlock(const QString& anchorId, bool breakBefore) {
    const QString anchorClass = breakBefore ? QStringLiteral("pdf-anchor-block pdf-page-break") : QStringLiteral("pdf-anchor-block");
    return QStringLiteral("<div class=\"%1\"><a name=\"%2\">&nbsp;</a></div>").arg(anchorClass, anchorId.toHtmlEscaped());
}

QString LC_HelpHtmlRenderer::renderFooterNav(const QString& pdfBackLinksHtml, const LC_HelpHtmlOptions& htmlOptions,
                                             const LC_HelpNavLinks& navLinks) {
    QString html;
    if (!pdfBackLinksHtml.isEmpty()) {
        html += pdfBackLinksHtml;
    }
    if ((htmlOptions.m_mode == LC_HelpRenderMode::InApp) || (htmlOptions.usesHierarchicalLinks() && htmlOptions.m_includePdfNavLinks)) {
        html += renderBottomNav(navLinks);
    }
    return html;
}

QString LC_HelpHtmlRenderer::renderPdfTreeBackLinks(const LC_HelpHtmlOptions& htmlOptions, bool includeToc, const QString& parentPageId,
                                                    const QString& parentTitle, QString& outUpHref) {
    const QString parentAnchor = pageAnchorId(parentPageId);
    outUpHref = parentAnchor.isEmpty() ? QString() : (QStringLiteral("#") + parentAnchor);
    return renderPdfBackLinksHtml(htmlOptions.m_includePdfNavLinks, includeToc, parentAnchor, parentTitle);
}

QString LC_HelpHtmlRenderer::buildCssFontFamilyList(const QString& customFamily, const QString& defaultStack) {
    const QString trimmed = customFamily.trimmed();
    if (trimmed.isEmpty()) {
        return defaultStack;
    }
    QString escaped = trimmed;
    escaped.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    escaped.replace(QLatin1Char('"'), QStringLiteral("\\\""));
    return QStringLiteral("\"%1\", %2").arg(escaped, defaultStack);
}

QString LC_HelpHtmlRenderer::rewriteHtmlResourcesInline(const QString& html,
                                                          QString& outExtraCss,
                                                          const QMap<QUrl, QPixmap>& preloadedResources) {
    outExtraCss.clear();
    static const QRegularExpression reImg(QStringLiteral("<img\\b([^>]*)>"), QRegularExpression::CaseInsensitiveOption);

    struct CachedResource {
        QString m_className;
        QString m_dataUri;
    };

    QHash<QString, CachedResource> cache;
    int nextClassIndex = 0;

    QString result;
    result.reserve(html.size());
    qsizetype lastPos = 0;

    QRegularExpressionMatchIterator it = reImg.globalMatch(html);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        result.append(html.mid(lastPos, m.capturedStart() - lastPos));
        lastPos = m.capturedEnd();

        const QString attrs = m.captured(1);
        const QString rawSrc = unescapeHtmlSimple(extractHtmlAttr(attrs, QStringLiteral("src")));
        const QString normalizedSrc = normalizeResourcePath(rawSrc);
        const QString lookupKey = (!preloadedResources.isEmpty() && preloadedResources.contains(QUrl(rawSrc)))
                                      ? rawSrc
                                      : normalizedSrc;

        CachedResource entry;
        const auto found = cache.constFind(lookupKey);
        if (found != cache.constEnd()) {
            entry = found.value();
        }
        else {
            QString resolvedKey;
            QByteArray bytes;
            QString mimeType;
            QString ext;
            if (!resolveResourceBytes(rawSrc, preloadedResources, resolvedKey, bytes, mimeType, ext)) {
                result.append(m.captured(0));
                continue;
            }
            entry.m_className = QStringLiteral("doc-res-%1").arg(nextClassIndex++);
            entry.m_dataUri = QStringLiteral("data:%1;base64,%2").arg(mimeType, QString::fromLatin1(bytes.toBase64()));
            cache.insert(resolvedKey, entry);
            outExtraCss += QStringLiteral(".%1 { background-image: url(\"%2\"); }").arg(entry.m_className, entry.m_dataUri);
        }

        const QString widthStr = extractHtmlAttr(attrs, QStringLiteral("width"));
        const QString heightStr = extractHtmlAttr(attrs, QStringLiteral("height"));
        bool wOk = false;
        bool hOk = false;
        const int wPx = widthStr.toInt(&wOk);
        const int hPx = heightStr.toInt(&hOk);

        if (wOk && hOk && wPx > 0 && hPx > 0) {
            const QString altText = unescapeHtmlSimple(extractHtmlAttr(attrs, QStringLiteral("alt")));
            const QString titleText = unescapeHtmlSimple(extractHtmlAttr(attrs, QStringLiteral("title")));
            QString span = QStringLiteral("<span class=\"doc-ico %1\" style=\"width: %2px; height: %3px;\" role=\"img\"")
                               .arg(entry.m_className)
                               .arg(wPx)
                               .arg(hPx);
            if (!altText.isEmpty()) {
                span += QStringLiteral(" aria-label=\"%1\"").arg(altText.toHtmlEscaped());
            }
            if (!titleText.isEmpty()) {
                span += QStringLiteral(" title=\"%1\"").arg(titleText.toHtmlEscaped());
            }
            span += QStringLiteral("></span>");
            result.append(span);
        }
        else {
            result.append(replaceImgSrcAttr(attrs, entry.m_dataUri));
        }
    }

    result.append(html.mid(lastPos));
    return result;
}

QString LC_HelpHtmlRenderer::rewriteHtmlResourcesToAssetsDir(const QString& html,
                                                                 const QString& assetsDirPath,
                                                                 const QString& assetsRelPrefix,
                                                                 QHash<QString, QString>& resourceToAssetRelPath,
                                                                 const QMap<QUrl, QPixmap>& preloadedResources) {
    QDir().mkpath(assetsDirPath);

    QSet<QString> usedFilenames;
    for (const QString& relPath : resourceToAssetRelPath) {
        usedFilenames.insert(QFileInfo(relPath).fileName());
    }

    static const QRegularExpression reImg(QStringLiteral("<img\\b([^>]*)>"), QRegularExpression::CaseInsensitiveOption);

    QString result;
    result.reserve(html.size());
    qsizetype lastPos = 0;

    QRegularExpressionMatchIterator it = reImg.globalMatch(html);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        result.append(html.mid(lastPos, m.capturedStart() - lastPos));
        lastPos = m.capturedEnd();

        const QString attrs = m.captured(1);
        const QString rawSrc = unescapeHtmlSimple(extractHtmlAttr(attrs, QStringLiteral("src")));
        const QString normalizedSrc = normalizeResourcePath(rawSrc);
        const QString lookupKey = (!preloadedResources.isEmpty() && preloadedResources.contains(QUrl(rawSrc)))
                                      ? rawSrc
                                      : normalizedSrc;

        QString relPath = resourceToAssetRelPath.value(lookupKey);
        if (relPath.isEmpty()) {
            QString resolvedKey;
            QByteArray bytes;
            QString mimeType;
            QString ext;
            if (!resolveResourceBytes(rawSrc, preloadedResources, resolvedKey, bytes, mimeType, ext)) {
                result.append(m.captured(0));
                continue;
            }
            const QString fileName = uniqueAssetFilename(assetHintFromSource(resolvedKey), ext, usedFilenames);
            usedFilenames.insert(fileName);

            QFile outFile(QDir(assetsDirPath).filePath(fileName));
            if (!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                result.append(m.captured(0));
                continue;
            }
            outFile.write(bytes);
            outFile.close();

            relPath = assetsRelPrefix + fileName;
            resourceToAssetRelPath.insert(resolvedKey, relPath);
        }

        result.append(replaceImgSrcAttr(attrs, relPath.toHtmlEscaped()));
    }

    result.append(html.mid(lastPos));
    return result;
}



QString LC_HelpHtmlRenderer::unlinkMissingAnchorsInSingleHtml(const QString& html) {
    const QSet<QString> definedAnchors = collectHtmlAnchors(html);

    static const QRegularExpression reLink(
        QStringLiteral("<a\\b([^>]*)>(.*?)</a>"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);

    QString result;
    result.reserve(html.size());
    qsizetype lastPos = 0;

    QRegularExpressionMatchIterator it = reLink.globalMatch(html);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        result.append(html.mid(lastPos, m.capturedStart() - lastPos));
        lastPos = m.capturedEnd();

        const QString attrs = m.captured(1);
        const QString innerHtml = m.captured(2);
        const QString href = unescapeHtmlSimple(extractHtmlAttr(attrs, QStringLiteral("href")));

        if (href.startsWith(QLatin1Char('#'))) {
            const QString targetAnchor = href.mid(1);
            if (!definedAnchors.contains(targetAnchor)) {
                result.append(innerHtml);
                continue;
            }
        }
        result.append(m.captured(0));
    }

    result.append(html.mid(lastPos));
    return result;
}

QString LC_HelpHtmlRenderer::rewriteLinksForMultiPageHtml(const QString& html, const QHash<QString, QString>& pageIdToFilename,
                                                          const QString& currentFilename) {
    const QSet<QString> localAnchors = collectHtmlAnchors(html);

    static const QRegularExpression reLink(
        QStringLiteral("<a\\b([^>]*)>(.*?)</a>"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression reHref(QStringLiteral("(\\bhref\\s*=\\s*\")([^\"]*)(\")"), QRegularExpression::CaseInsensitiveOption);

    QString result;
    result.reserve(html.size());
    qsizetype lastPos = 0;

    QRegularExpressionMatchIterator it = reLink.globalMatch(html);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        result.append(html.mid(lastPos, m.capturedStart() - lastPos));
        lastPos = m.capturedEnd();

        const QString attrs = m.captured(1);
        const QString innerHtml = m.captured(2);
        const QString rawHref = unescapeHtmlSimple(extractHtmlAttr(attrs, QStringLiteral("href")));

        if (rawHref.isEmpty()) {
            result.append(m.captured(0));
            continue;
        }

        if (rawHref.startsWith(QLatin1Char('#'))) {
            const QString anchor = rawHref.mid(1);
            if (!localAnchors.contains(anchor)) {
                result.append(innerHtml);
                continue;
            }
            result.append(m.captured(0));
            continue;
        }

        if (rawHref.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive) || rawHref.
            startsWith(QStringLiteral("https://"), Qt::CaseInsensitive) || rawHref.startsWith(
                QStringLiteral("mailto:"), Qt::CaseInsensitive)) {
            result.append(m.captured(0));
            continue;
        }

        if (rawHref.startsWith(QStringLiteral("toggle://")) || rawHref.startsWith(QStringLiteral("run-action://")) || rawHref.startsWith(
            QStringLiteral("customize://"))) {
            result.append(innerHtml);
            continue;
        }

        QString targetPageId;
        QString targetAnchor;
        auto splitPageAndAnchor = [&targetPageId, &targetAnchor](const QString& prefix, const QString& rest) {
            const qsizetype hashIdx = rest.indexOf(QLatin1Char('#'));
            if (hashIdx >= 0) {
                targetPageId = prefix + rest.left(hashIdx);
                targetAnchor = rest.mid(hashIdx + 1);
            }
            else {
                targetPageId = prefix + rest;
            }
        };

        if (rawHref == QStringLiteral("home") || rawHref == QStringLiteral("home:")) {
            targetPageId = QStringLiteral("home");
        }
        else if (rawHref.startsWith(QStringLiteral("page:"))) {
            splitPageAndAnchor(QString(), rawHref.mid(QStringLiteral("page:").size()));
        }
        else if (rawHref.startsWith(QStringLiteral("group:"))) {
            splitPageAndAnchor(QStringLiteral("group:"), rawHref.mid(QStringLiteral("group:").size()));
        }
        else if (rawHref.startsWith(QStringLiteral("action-help:"))) {
            splitPageAndAnchor(QStringLiteral("action:"), rawHref.mid(QStringLiteral("action-help:").size()));
        }
        else if (rawHref == QStringLiteral("builtin-shortcuts")) {
            targetPageId = QStringLiteral("builtin-shortcuts");
        }
        else {
            result.append(m.captured(0));
            continue;
        }

        const QString destFilename = pageIdToFilename.value(targetPageId);
        if (destFilename.isEmpty()) {
            result.append(innerHtml);
            continue;
        }

        QString rewrittenHref;
        if (!targetAnchor.isEmpty() && destFilename == currentFilename) {
            rewrittenHref = QStringLiteral("#") + targetAnchor;
        }
        else if (!targetAnchor.isEmpty()) {
            rewrittenHref = destFilename + QLatin1Char('#') + targetAnchor;
        }
        else {
            rewrittenHref = destFilename;
        }

        QString updatedAttrs = attrs;
        updatedAttrs.replace(reHref, QStringLiteral("\\1") + rewrittenHref.toHtmlEscaped() + QStringLiteral("\\3"));
        result.append(QStringLiteral("<a") + updatedAttrs + QStringLiteral(">") + innerHtml + QStringLiteral("</a>"));
    }

    result.append(html.mid(lastPos));
    return result;
}

QString LC_HelpHtmlRenderer::pageAnchorId(const QString& pageId) {
    if (pageId.isEmpty()) {
        return QString();
    }
    if (pageId.startsWith(QStringLiteral("action:"))) {
        return pageId.mid(QStringLiteral("action:").size());
    }
    if (pageId.startsWith(QStringLiteral("group:"))) {
        return QStringLiteral("group-") + pageId.mid(QStringLiteral("group:").size());
    }
    return QStringLiteral("page-") + pageId;
}

QString LC_HelpHtmlRenderer::formatRawHref(const QString& rawHref, LC_HelpRenderMode mode) {
    if (rawHref.isEmpty() || mode == LC_HelpRenderMode::InApp) {
        return rawHref;
    }

    auto resolveWithOptionalAnchor = [](const QString& basePageId, const QString& suffixAnchor) -> QString {
        if (!suffixAnchor.isEmpty()) {
            return QStringLiteral("#") + suffixAnchor;
        }
        return QStringLiteral("#") + pageAnchorId(basePageId);
    };

    if (rawHref.startsWith(QStringLiteral("action-help:"))) {
        const QString target = rawHref.mid(QStringLiteral("action-help:").size());
        const qsizetype hashIdx = target.indexOf(QLatin1Char('#'));
        if (hashIdx >= 0) {
            return resolveWithOptionalAnchor(QStringLiteral("action:") + target.left(hashIdx), target.mid(hashIdx + 1));
        }
        return resolveWithOptionalAnchor(QStringLiteral("action:") + target, QString());
    }

    if (rawHref.startsWith(QStringLiteral("group:"))) {
        const QString target = rawHref.mid(QStringLiteral("group:").size());
        const qsizetype hashIdx = target.indexOf(QLatin1Char('#'));
        if (hashIdx >= 0) {
            return resolveWithOptionalAnchor(QStringLiteral("group:") + target.left(hashIdx), target.mid(hashIdx + 1));
        }
        return resolveWithOptionalAnchor(QStringLiteral("group:") + target, QString());
    }

    if (rawHref.startsWith(QStringLiteral("page:"))) {
        const QString target = rawHref.mid(QStringLiteral("page:").size());
        const qsizetype hashIdx = target.indexOf(QLatin1Char('#'));
        if (hashIdx >= 0) {
            return resolveWithOptionalAnchor(target.left(hashIdx), target.mid(hashIdx + 1));
        }
        return resolveWithOptionalAnchor(target, QString());
    }

    return rawHref;
}

QColor LC_HelpHtmlRenderer::blendColors(const QColor& base, const QColor& overlay, qreal overlayWeight) {
    const qreal w = std::clamp(overlayWeight, 0.0, 1.0);
    const qreal inv = 1.0 - w;
    return QColor::fromRgbF(base.redF() * inv + overlay.redF() * w, base.greenF() * inv + overlay.greenF() * w,
                            base.blueF() * inv + overlay.blueF() * w, 1.0);
}

int LC_HelpHtmlRenderer::effectiveBodyFontPt(const LC_HelpHtmlOptions& options) {
    if (options.m_mode == LC_HelpRenderMode::Pdf) {
        return qMax(6, options.m_bodyFontPt);
    }
    const int basePt = qMax(7, options.m_bodyFontPt);
    return options.m_compactLayout ? qMax(7, basePt - 1) : basePt;
}

int LC_HelpHtmlRenderer::titleFontPt(const LC_HelpHtmlOptions& options) {
    const int bodyPt = effectiveBodyFontPt(options);
    return bodyPt + (options.m_compactLayout ? 1 : 2);
}

int LC_HelpHtmlRenderer::inlineIconSizePx(int bodyFontPt) {
    return qMax(12, static_cast<int>(qRound(qMax(6, bodyFontPt) * INLINE_ICON_FONT_MULTIPLIER)));
}

int LC_HelpHtmlRenderer::inlineIconSizePx(const LC_HelpHtmlOptions& options) {
    return inlineIconSizePx(effectiveBodyFontPt(options));
}

int LC_HelpHtmlRenderer::titleIconSizePx(int bodyFontPt) {
    return inlineIconSizePx(bodyFontPt) * TITLE_ICON_MULTIPLIER;
}

int LC_HelpHtmlRenderer::titleIconSizePx(const LC_HelpHtmlOptions& options) {
    return titleIconSizePx(effectiveBodyFontPt(options));
}

int LC_HelpHtmlRenderer::subgroupIconSizePx(const LC_HelpHtmlOptions& options) {
    return qMax(16, static_cast<int>(qRound(inlineIconSizePx(options) * 1.4)));
}

int LC_HelpHtmlRenderer::headerIconSizePx(const LC_HelpHtmlOptions& options) {
    if (options.m_mode == LC_HelpRenderMode::Pdf) {
        return qMax(16, static_cast<int>(qRound(inlineIconSizePx(options) * 1.2)));
    }
    return titleIconSizePx(options);
}

QString LC_HelpHtmlRenderer::buildInAppStylesheet(const QPalette& palette, const LC_HelpHtmlOptions& options) {
    const QColor base = palette.color(QPalette::Base);
    const QColor window = palette.color(QPalette::Window);
    const QColor text = palette.color(QPalette::Text);
    const QColor windowText = palette.color(QPalette::WindowText);
    const QColor link = palette.color(QPalette::Link);
    const QColor highlight = palette.color(QPalette::Highlight);
    const QColor mid = palette.color(QPalette::Mid);
    const QColor disabledText = palette.color(QPalette::Disabled, QPalette::Text);

    const bool isDark = (base.lightness() < 128);
    const QColor headingColor = blendColors(windowText, text, 0.5);
    const QColor sectionTitleColor = blendColors(text, link, 0.45);
    const QColor mutedColor = (disabledText != text) ? disabledText : blendColors(text, base, 0.45);
    const QColor borderColor = blendColors(base, mid.isValid() ? mid : text, 0.45);
    const QColor subtleBorderColor = blendColors(base, borderColor, 0.55);
    const bool hasDistinctWindow = (window != base) && (qAbs(window.lightness() - base.lightness()) >= 6);
    const QColor subtleBg = hasDistinctWindow ? blendColors(base, window, 0.55) : (isDark ? base.lighter(118) : base.darker(104));
    const QColor tableHeaderBg = isDark ? base.lighter(124) : blendColors(base, window, 0.85);
    const QColor tocBg = blendColors(base, subtleBg, 0.75);

    const QColor choiceAccent = blendColors(link, highlight, 0.5);
    const QColor keyBg = blendColors(base, text, isDark ? 0.10 : 0.03);
    const QColor keyFg = text;
    const QColor cmdFg = blendColors(link, text, isDark ? 0.15 : 0.10);
    const QColor uiFg = blendColors(text, mutedColor, 0.30);
    const QColor promptFg = isDark ? blendColors(text, QColor(235, 185, 100), 0.60) : blendColors(text, QColor(110, 71, 16), 0.75);
    const QColor optionFg = blendColors(text, link, 0.60);
    const QColor choiceFg = isDark ? blendColors(text, QColor(115, 205, 140), 0.70) : blendColors(text, QColor(23, 89, 44), 0.80);

    const QColor warningFg = isDark ? blendColors(text, QColor(240, 115, 115), 0.70) : blendColors(text, QColor(180, 35, 35), 0.80);

    const QColor choiceBg = blendColors(base, choiceAccent, isDark ? 0.12 : 0.04);

    const int bodyPt = effectiveBodyFontPt(options);
    const int h1Pt = titleFontPt(options);
    const int h2Pt = bodyPt + (options.m_compactLayout ? 0 : 1);

    const int introPt = qMax(7, bodyPt - 1);
    const int marginV = options.m_compactLayout ? 10 : 14;
    const int marginH = options.m_compactLayout ? 10 : 18;

    const QString primaryCss = buildCssFontFamilyList(options.m_primaryFontFamily, QStringLiteral("sans-serif"));

    const QString monoCss = buildCssFontFamilyList(options.m_monospaceFontFamily,
                                                   QStringLiteral("\"Consolas\", \"DejaVu Sans Mono\", monospace"));

    return QStringLiteral(
            "<style>" "body.action-doc, p, div, td, th, li { font-family: %25; font-size: %1pt; line-height: 1.45; color: %2; }"
            "body.action-doc { background-color: %3; margin: %4px %5px; }"
            "div.doc-title { font-family: %25; font-size: %6pt; font-weight: bold; line-height: 1.2; color: %7; margin-top: 0px; margin-bottom: 0px; }"
            "div.section-title { font-family: %25; font-size: %8pt; font-weight: bold; color: %9; border-bottom: 1px solid %15; padding-bottom: 3px; margin-top: 16px; margin-bottom: 4px; }"
            "p.section-intro { font-size: %11pt; color: %12; font-style: italic; margin: 0 0 8px 0; }"
            "p { margin: 0 0 8px 0; }"
            "a { color: %13; text-decoration: none; }"
            "table.doc-header { width: 100%; border-collapse: collapse; margin-bottom: 10px; }"
            "table.doc-header td { border: none; padding: 0px; }"
            "table.doc-header td.doc-header-bottom { border-bottom: 1px solid %15; padding-bottom: 6px; }"
            "table.doc-header td.doc-header-title { padding-right: 12px; }"
            "table.doc-header td.doc-header-title-with-icon { padding-top: 4px; }"
            "table.doc-header td.doc-header-meta { text-align: right; white-space: nowrap; }"
            "table.doc-header td.doc-header-backlink { padding-top: 4px; padding-right: 12px; }"
            "table.doc-header td.doc-header-action { text-align: right; white-space: nowrap; padding-top: 4px; }"
            ".doc-backlink, .doc-backlink a, .doc-action-link, .doc-action-link a { font-size: %11pt; margin-top: 0px; margin-bottom: 0px; }"
            ".doc-action-link { font-weight: bold; }"
            ".doc-action-disabled { color: %12; font-weight: normal; }"
            ".doc-action-id, .doc-action-id code { font-size: %11pt; color: %12; margin-top: 0px; margin-bottom: 0px; }"
            ".doc-summary { font-size: %1pt; color: %2; margin-bottom: 10px; }"
            "table.doc-invocation { width: 100%; border-collapse: collapse; background-color: %14; margin-bottom: 12px; }"
            "table.doc-invocation th, table.doc-invocation td { text-align: left; vertical-align: top; padding: 6px 8px; background-color: %14; border: none; }"
            "table.doc-invocation th { font-weight: bold; color: %12; }"
            "table.doc-invocation tr.kv-row-first th, table.doc-invocation tr.kv-row-first td { border-top: 1px solid %15; }"
            "table.doc-invocation tr.kv-row-sep th, table.doc-invocation tr.kv-row-sep td { border-bottom: 1px solid %15; }"
            "table.doc-invocation-stacked { width: 100%; border-collapse: collapse; background-color: %14; margin-bottom: 12px; }"
            "table.doc-invocation-stacked td { padding: 6px 8px; background-color: %14; border: none; }"
            "table.doc-invocation-stacked tr.kv-row-first td { border-top: 1px solid %15; }"
            "table.doc-invocation-stacked tr.kv-row-sep td { border-bottom: 1px solid %15; }"
            "td.kv-trailing { text-align: right; font-size: %11pt; white-space: nowrap; }"
            "table.icon-list-table { width: 100%; border-collapse: collapse; margin-top: 4px; margin-bottom: 10px; }"
            "table.icon-list-table td { border: none; padding-top: 3px; padding-bottom: 3px; }"
            "table.doc-bottom-nav { width: 100%; border-collapse: collapse; margin-top: 18px; }"
            "table.doc-bottom-nav td { border: none; border-top: 1px solid %15; padding-top: 8px; padding-bottom: 4px; font-size: %11pt; }"
            "table.doc-bottom-nav a { font-size: %11pt; }"
            ".doc-nav-disabled { font-size: %11pt; color: %12; }"
            "table.doc-toc { width: 100%; border-collapse: collapse; background-color: %16; border: 1px solid %10; margin-bottom: 14px; }"
            "table.doc-toc td { padding: 8px 12px; border: none; background-color: %16; }"
            ".toc-title { font-size: %1pt; font-weight: bold; color: %9; margin: 0 0 4px 0; }"
            "ul.toc-list { margin: 0; padding-left: 18px; }"
            "ul.toc-list li { margin: 2px 0; }" "div.about-list { margin: 4px 0 10px 0; }" "div.about-item { margin-bottom: 5px; }"
            "ol.howto-list, ul.tips-list, ul.related-list, ul.stacked-list { margin: 4px 0 10px 0; padding-left: 20px; }"
            "ol.howto-list li, ul.tips-list li, ul.related-list li, ul.stacked-list li { margin-bottom: 5px; }"
            "ul.statuses-list { margin: 4px 0 12px 0; padding-left: 20px; }"
            "li.status-item { margin-bottom: 12px; }"
            ".status-controls { font-size: %11pt; margin: 0 0 6px 0; }"
            ".status-toggle { font-family: %26; font-size: %1pt; font-weight: bold; }"
            ".status-name { font-weight: bold; font-size: %1pt; color: %7; }"
            ".status-description { margin: 2px 0 6px 0; color: %2; }"
            "table.data-table { width: 100%; border-collapse: collapse; margin-top: 4px; margin-bottom: 12px; }"
            "table.status-detail-table { margin-top: 4px; margin-bottom: 4px; }"
            "table.data-table th, table.data-table td { text-align: left; vertical-align: top; border: 1px solid %10; padding: 5px 7px; }"
            "table.data-table thead th { background-color: %17; color: %2; font-weight: bold; }"
            "table.status-detail-table tbody th { background-color: %14; color: %2; font-weight: bold; }"
            ".col-compact { white-space: nowrap; }"
            "ul.cell-list { margin: 0; padding-left: 16px; }"
            "ul.cell-list li { margin-bottom: 3px; }"
            "div.stacked-block { margin: 2px 0 6px 0; }"
            "div.stacked-meta { font-size: %11pt; color: %12; margin: 1px 0 3px 0; }"
            ".option-choices { margin-top: 4px; color: %12; }"
            ".doc-notice { background-color: %14; border: 1px solid %10; padding: 8px 10px; font-style: italic; color: %12; margin-bottom: 12px; }"
            "div.subsection-title { font-family: %25; font-size: %1pt; font-weight: bold; color: %9; margin-top: 14px; margin-bottom: 4px; }"
            "code, kbd, pre { font-family: %26; }"
            "table.doc-code { width: 100%; border-collapse: collapse; margin-top: 6px; margin-bottom: 10px; }"
            "td.doc-code-cell { background-color: %14; border: 1px solid %10; padding-top: 6px; padding-bottom: 6px; padding-left: 8px; padding-right: 8px; }"
            "pre.doc-code-pre { font-family: %26; font-size: %1pt; color: %2; margin-top: 0px; margin-bottom: 0px; }"
            "table.doc-notice-box { width: 100%; border-collapse: collapse; margin-top: 6px; margin-bottom: 10px; }"
            "td.doc-notice-cell { background-color: %14; border: 1px solid %10; padding-top: 6px; padding-bottom: 6px; padding-left: 10px; padding-right: 10px; }"
            "td.notice-note { border-left: 3px solid %13; }"
            "td.notice-tip { border-left: 3px solid %23; }"
            "td.notice-important { border-left: 3px solid %21; }" "td.notice-warning { border-left: 3px solid %24; }"
            ".notice-label { font-weight: bold; }"
            "div.doc-figure { margin-top: 8px; margin-bottom: 10px; }"
            "div.doc-figure-image { line-height: 1.0; margin-top: 0px; margin-bottom: 4px; }"
            "div.doc-figure-caption { font-size: %11pt; color: %12; font-style: italic; margin-top: 2px; margin-bottom: 8px; }"
            "table.doc-media { width: 100%; border-collapse: collapse; margin-top: 6px; margin-bottom: 10px; }"
            "table.doc-media td { border: none; padding-top: 0px; padding-bottom: 0px; }"
            "div.doc-media { margin-top: 6px; margin-bottom: 10px; }"
            "div.doc-media-image { margin-top: 0px; margin-bottom: 6px; }"
            "div.doc-media-text { margin-top: 0px; margin-bottom: 0px; }"
            ".ph-none { font-style: italic; color: %12; }"
            ".ph-key { font-family: %26; font-size: %1pt; font-weight: bold; font-style: normal; color: %18; }"
            ".ph-command { font-family: %26; font-size: %1pt; font-style: bold; color: %19; }"
            ".ph-action { font-weight: bold; color: %2; }"
            ".ph-ui { font-style: italic; font-weight: normal;}"
            "a[href] .ph-ui { color: %13; }"
            ".ph-prompt { font-style: italic; color: %21; }"
            ".ph-option { font-weight: bold; color: %22; }"
            ".ph-choice { font-family: %26; font-size: %1pt; font-style: italic; font-weight: bold; color: %23; }" "</style>")
    .arg(bodyPt)
    .arg(text.name())
    .arg(base.name())
    .arg(marginV)
    .arg(marginH)
    .arg(h1Pt)
    .arg(headingColor.name())
    .arg(h2Pt)
    .arg(sectionTitleColor.name())
    .arg(borderColor.name())
    .arg(introPt)
    .arg(mutedColor.name())
    .arg(link.name())
    .arg(subtleBg.name())
    .arg(subtleBorderColor.name())
    .arg(tocBg.name())
    .arg(tableHeaderBg.name())
    .arg(keyFg.name())
    .arg(cmdFg.name())
    .arg(uiFg.name())
    .arg(promptFg.name())
    .arg(optionFg.name())
    .arg(choiceFg.name())
    .arg(warningFg.name())
    .arg(primaryCss)
    .arg(monoCss);
}

QString LC_HelpHtmlRenderer::buildPdfCssRules(int bodyFontPt, const QString& primaryFontFamily, const QString& monospaceFontFamily) {
    const int basePt = qMax(6, bodyFontPt);
    const int subPt = qMax(6, basePt - 1);
    const int h2Pt = basePt + 1;
    const int h1Pt = basePt + 3;
    const int subgroupPt = basePt + 5;
    const int chapterPt = basePt + 8;
    const int coverPt = basePt + 12;

    const QString primaryCss = buildCssFontFamilyList(primaryFontFamily, QStringLiteral("\"Segoe UI\", \"Noto Sans\", Arial, sans-serif"));
    const QString monoCss = buildCssFontFamilyList(monospaceFontFamily, QStringLiteral("\"Consolas\", \"DejaVu Sans Mono\", monospace"));

    return QStringLiteral(
            "body.action-doc, p, div, td, th, li { font-family: %8; font-size: %1pt; line-height: 1.4; color: #1f2328; }"
            "body.action-doc { background-color: #ffffff; margin: 6px 4px; }"
            "div.doc-title { font-size: %3pt; font-weight: bold; color: #111827; margin-top: 0px; margin-bottom: 0px; }"
            "div.chapter-title { font-size: %4pt; font-weight: bold; color: #1d3557; margin: 0px; }"
            "div.subgroup-title { font-size: %7pt; font-weight: bold; color: #1d3557; margin: 0px; }"
            "div.section-title { font-size: %5pt; font-weight: bold; color: #334e68; margin-top: 12px; margin-bottom: 4px; page-break-after: avoid; }"
            "table.pdf-chapter-header { width: 100%; border-collapse: collapse; background-color: #f7f9fc; margin: 8px 0 6px 0; page-break-inside: avoid; page-break-after: avoid; }"
            "td.pdf-chapter-cell { border: none; border-bottom: 1px solid #c8d3e0; padding: 6px 8px; background-color: #f7f9fc; }"
            "table.pdf-subgroup-header { width: 100%; border-collapse: collapse; margin: 10px 0 6px 0; page-break-inside: avoid; page-break-after: avoid; }"
            "td.pdf-subgroup-cell { border: none; border-bottom: 1px solid #e2e7ed; padding: 3px 0 4px 0; }"
            "p.section-intro { font-size: %2pt; color: #57606a; font-style: italic; margin: 0 0 6px 0; page-break-after: avoid; }"
            "p { margin: 0 0 6px 0; }"
            "a { color: #0969da; text-decoration: none; }"
            ".pdf-page-break { page-break-before: always; }"
            ".pdf-anchor-block { margin: 0; padding: 0; font-size: 1pt; line-height: 1pt; page-break-after: avoid; }"
            ".pdf-back-links { font-size: %2pt; color: #57606a; margin-top: 8px; margin-bottom: 12px; }"
            ".pdf-cover-title { font-size: %6pt; font-weight: bold; color: #1d3557; margin: 24px 0 6px 0; }"
            ".pdf-cover-meta { font-size: %1pt; color: #57606a; margin: 0 0 18px 0; }"
            "div.section-title a { color: #334e68; }"
            "table.doc-header { width: 100%; border-collapse: collapse; margin-top: 6px; margin-bottom: 8px; page-break-inside: avoid; }"
            "table.doc-header td { border: none; padding: 0px; }"
            "table.doc-header td.doc-header-bottom { border-bottom: 1px solid #e6eaef; padding-bottom: 4px; }"
            "table.doc-header td.doc-header-title { padding-right: 10px; }"
            "table.doc-header td.doc-header-title-with-icon { padding-top: 3px; }"
            "table.doc-header td.doc-header-meta { text-align: right; white-space: nowrap; }"
            "table.doc-header td.doc-header-backlink { padding-top: 3px; padding-right: 10px; }"
            "table.doc-header td.doc-header-action { text-align: right; white-space: nowrap; padding-top: 3px; }"
            ".doc-backlink, .doc-backlink a, .doc-action-link, .doc-action-link a { font-size: %2pt; margin-top: 0px; margin-bottom: 0px; }"
            ".doc-action-link { font-weight: bold; }"
            ".doc-action-id, .doc-action-id code { font-size: %2pt; color: #57606a; margin-top: 0px; margin-bottom: 0px; }"
            ".doc-summary { font-size: %1pt; color: #24292f; margin-bottom: 8px; }"
            "table.doc-invocation { width: 100%; border-collapse: collapse; background-color: #fafbfc; margin-bottom: 10px; page-break-inside: avoid; }"
            "table.doc-invocation th, table.doc-invocation td { text-align: left; vertical-align: top; padding: 5px 7px; background-color: #fafbfc; border: none; }"
            "table.doc-invocation th { font-weight: bold; color: #57606a; }"
            "table.doc-invocation tr.kv-row-first th, table.doc-invocation tr.kv-row-first td { border-top: 1px solid #e6eaef; }"
            "table.doc-invocation tr.kv-row-sep th, table.doc-invocation tr.kv-row-sep td { border-bottom: 1px solid #e6eaef; }"
            "table.icon-list-table { width: 100%; border-collapse: collapse; margin-top: 4px; margin-bottom: 8px; }"
            "table.icon-list-table td { border: none; padding-top: 2px; padding-bottom: 2px; }"
            "table.doc-toc { width: 100%; border-collapse: collapse; background-color: #fafbfd; border: 1px solid #e6eaef; margin-bottom: 12px; page-break-inside: avoid; }"
            "table.doc-toc td { padding: 6px 10px; border: none; background-color: #fafbfd; }"
            ".toc-title { font-size: %1pt; font-weight: bold; color: #1d3557; margin: 0 0 4px 0; }"
            "ul.toc-list { margin: 0; padding-left: 18px; }"
            "ul.toc-list li { margin: 2px 0; }"
            "table.toc-table { width: 100%; border-collapse: collapse; margin-top: 4px; margin-bottom: 12px; }"
            "table.toc-table th, table.toc-table td { border: none; padding: 3px 6px; text-align: left; vertical-align: top; }"
            "table.toc-table thead th { font-weight: bold; color: #475569; padding-bottom: 5px; }"
            "div.about-list { margin: 4px 0 8px 0; }"
            "div.about-item { margin-bottom: 3px; }"
            "ol.howto-list, ul.tips-list, ul.related-list { margin: 4px 0 8px 0; padding-left: 20px; }"
            "ol.howto-list li, ul.tips-list li, ul.related-list li { margin-bottom: 3px; }"
            "ul.statuses-list { margin: 4px 0 10px 0; padding-left: 20px; }"
            "li.status-item { margin-bottom: 10px; page-break-inside: avoid; }"
            ".status-name { font-weight: bold; font-size: %1pt; color: #111827; }"
            ".status-description { margin: 2px 0 5px 0; color: #24292f; }"
            "table.data-table { width: 100%; border-collapse: collapse; margin-top: 4px; margin-bottom: 10px; }"
            "table.status-detail-table { margin-top: 4px; margin-bottom: 4px; }"
            "table.data-table th, table.data-table td { text-align: left; vertical-align: top; border: 1px solid #e4e8ed; padding: 4px 6px; }"
            "table.data-table thead th { background-color: #f6f8fa; color: #1f2328; font-weight: bold; }"
            "table.status-detail-table tbody th { background-color: #fafbfc; color: #24292f; font-weight: bold; }"
            ".col-compact { white-space: nowrap; }"
            "ul.cell-list { margin: 0; padding-left: 16px; }"
            "ul.cell-list li { margin-bottom: 2px; }"
            ".option-choices { margin-top: 3px; color: #57606a; }"
            ".doc-notice { background-color: #fafbfc; border: 1px solid #e4e8ed; padding: 6px 8px; font-style: italic; color: #57606a; margin-bottom: 10px; }"
            "div.subsection-title { font-size: %1pt; font-weight: bold; color: #334e68; margin-top: 10px; margin-bottom: 4px; page-break-after: avoid; }"
            "code, kbd, pre { font-family: %9; }"
            "pre.doc-code-pre { font-family: %9; font-size: %1pt; color: #1f2328; margin-top: 0px; margin-bottom: 0px; }"
            "table.doc-code { width: 100%; border-collapse: collapse; margin-top: 5px; margin-bottom: 8px; page-break-inside: avoid; }"
            "td.doc-code-cell { background-color: #fafbfc; border: 1px solid #e4e8ed; padding-top: 5px; padding-bottom: 5px; padding-left: 7px; padding-right: 7px; }"
            "table.doc-notice-box { width: 100%; border-collapse: collapse; margin-top: 5px; margin-bottom: 8px; page-break-inside: avoid; }"
            "td.doc-notice-cell { background-color: #fafbfc; border: 1px solid #e4e8ed; padding-top: 5px; padding-bottom: 5px; padding-left: 8px; padding-right: 8px; }"
            "td.notice-note { border-left: 3px solid #0969da; }"
            "td.notice-tip { border-left: 3px solid #17592c; }"
            "td.notice-important { border-left: 3px solid #6e4710; }"
            "td.notice-warning { border-left: 3px solid #cf222e; }"
            ".notice-label { font-weight: bold; }"
            "div.doc-figure { margin-top: 6px; margin-bottom: 8px; page-break-inside: avoid; }"
            "div.doc-figure-image {line-height: 1.0; margin-top: 0px; margin-bottom: 4px; }"
            "div.doc-figure-caption { font-size: %2pt; color: #57606a; font-style: italic; margin-top: 2px; margin-bottom: 6px; }"
            "table.doc-media { width: 100%; border-collapse: collapse; margin-top: 5px; margin-bottom: 8px; }"
            "table.doc-media td { border: none; padding-top: 0px; padding-bottom: 0px; }"
            "div.doc-media { margin-top: 5px; margin-bottom: 8px; }"
            "div.doc-media-image { margin-top: 0px; margin-bottom: 4px; }"
            "div.doc-media-text { margin-top: 0px; margin-bottom: 0px; }"
            ".ph-none { font-style: italic; color: #6e7781; }"
            ".ph-key { font-family: %9; font-weight: bold; font-style: italic; color: #1f2328; }"
            ".ph-command { font-family: %9; font-style: normal; color: #0550ae; }"
            ".ph-action { font-weight: bold; color: #1f2328; }"
            ".ph-ui { font-style: italic; font-weight: no; color: #374151; }"
            ".ph-prompt { font-style: italic; color: #6e4710; }"
            ".ph-option { font-weight: normal; color: #1a56db; }"
            ".ph-choice { font-family: %9; font-style: italic; font-weight: normal; color: #17592c; }")
    .arg(basePt)
    .arg(subPt)
    .arg(h1Pt)
    .arg(chapterPt)
    .arg(h2Pt)
    .arg(coverPt)
    .arg(subgroupPt)
    .arg(primaryCss)
    .arg(monoCss);
}

QString LC_HelpHtmlRenderer::buildPdfStylesheet(int bodyFontPt, const QString& primaryFontFamily, const QString& monospaceFontFamily) {
    return QStringLiteral("<style>%1</style>").arg(buildPdfCssRules(bodyFontPt, primaryFontFamily, monospaceFontFamily));
}

QString LC_HelpHtmlRenderer::formatShortcutHtml(const QString& shortcutText, const QString& emptyLabel) {
    const QStringList parts = shortcutText.split(QLatin1Char(','), Qt::SkipEmptyParts);
    QStringList formatted;
    for (const QString& part : parts) {
        const QString trimmed = part.trimmed();
        if (!trimmed.isEmpty()) {
            formatted.append(wrapPlaceholder(LC_CompoundStringPlaceholderType::Key, trimmed.toHtmlEscaped()));
        }
    }
    if (formatted.isEmpty()) {
        const QString fallback = emptyLabel.isEmpty() ? tr("Not Assigned") : emptyLabel;
        return QStringLiteral("<span class=\"ph-none\">%1</span>").arg(fallback.toHtmlEscaped());
    }
    return formatted.join(QStringLiteral(", "));
}

QString LC_HelpHtmlRenderer::wrapHtmlDocument(const QString& title, const QString& css, const QString& bodyClass, const QString& bodyHtml) {
    return QStringLiteral(
        "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>%1</title>%2</head>" "<body class=\"%3\">%4</body></html>").arg(
        title.toHtmlEscaped(), css, bodyClass.toHtmlEscaped(), bodyHtml);
}

QString LC_HelpHtmlRenderer::renderHeader(const QString& iconPath, int iconSizePx, const QString& title, const QString& subtitleHtml,
                                          const QString& trailingActionHtml, const QString& backlinkHtml) {
    const bool hasIcon = !iconPath.isEmpty();
    const bool hasRightColumn = !subtitleHtml.isEmpty() || !trailingActionHtml.isEmpty();
    const bool hasSecondRow = !backlinkHtml.isEmpty() || !trailingActionHtml.isEmpty();

    const QString row1BottomClass = hasSecondRow ? QString() : QStringLiteral(" doc-header-bottom");
    const QString row1IconOffsetClass = (hasIcon && hasSecondRow) ? QStringLiteral(" doc-header-title-with-icon") : QString();
    const QString row1VAlign = hasSecondRow ? QStringLiteral("bottom") : QStringLiteral("middle");

    QString html = QStringLiteral("<table class=\"doc-header\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><tr>");

    if (hasIcon) {
        const QString rowSpanAttr = hasSecondRow ? QStringLiteral(" rowspan=\"2\"") : QString();
        html += QStringLiteral(
                "<td class=\"doc-header-icon doc-header-bottom\"%1 width=\"1%\" align=\"left\" valign=\"middle\" "
                "style=\"padding-right: %2px;\"><img src=\"%3\" width=\"%4\" height=\"%4\" alt=\"%5\"></td>")
                .arg(rowSpanAttr)
                .arg(HEADER_ICON_SPACING_PX)
                .arg(iconPath.toHtmlEscaped())
                .arg(iconSizePx)
                .arg(title.toHtmlEscaped());
    }

    // Row 1: Title (left) and ID / summary count (top-right)
    html += QStringLiteral("<td class=\"doc-header-title%1%2\" align=\"left\" valign=\"%3\"><div class=\"doc-title\">%4</div></td>")
            .arg(row1IconOffsetClass, row1BottomClass, row1VAlign, title.toHtmlEscaped());
    if (hasRightColumn) {
        html += QStringLiteral("<td class=\"doc-header-meta%1%2 col-compact\" width=\"1%\" align=\"right\" valign=\"%3\">%4</td>")
                .arg(row1IconOffsetClass, row1BottomClass, row1VAlign, subtitleHtml);
    }
    html += QStringLiteral("</tr>");

    // Row 2: Backlink (left, under title) and Run Tool (right, under ID)
    if (hasSecondRow) {
        const QString wrappedActionHtml = trailingActionHtml.isEmpty()
                                              ? QString()
                                              : QStringLiteral("<div class=\"doc-action-link\">%1</div>").arg(trailingActionHtml);
        html += QStringLiteral("<tr><td class=\"doc-header-backlink doc-header-bottom\" align=\"left\" valign=\"top\">%1</td>")
                .arg(backlinkHtml);
        if (hasRightColumn) {
            html += QStringLiteral("<td class=\"doc-header-action doc-header-bottom col-compact\" width=\"1%\" align=\"right\" valign=\"top\">%1</td>")
                    .arg(wrappedActionHtml);
        }
        html += QStringLiteral("</tr>");
    }

    html += QStringLiteral("</table>");
    return html;
}

QString LC_HelpHtmlRenderer::renderInlineIcon(const QString& iconPath, int sizePx) {
    if (iconPath.isEmpty()) {
        return QString();
    }
    return QStringLiteral("<img src=\"%1\" width=\"%2\" height=\"%2\">&nbsp;").arg(iconPath.toHtmlEscaped()).arg(sizePx);
}

QString LC_HelpHtmlRenderer::renderIconList(const QList<LC_HelpIconListItem>& items, bool alignIconTop) {
    if (items.isEmpty()) {
        return QString();
    }

    const QString vAlign = alignIconTop ? QStringLiteral("top") : QStringLiteral("middle");
    QString html = QStringLiteral("<table class=\"icon-list-table\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">");
    for (const LC_HelpIconListItem& item : items) {
        QString iconCellHtml;
        if (!item.m_iconPath.isEmpty()) {
            iconCellHtml = QStringLiteral("<img src=\"%1\" width=\"%2\" height=\"%2\">").arg(item.m_iconPath.toHtmlEscaped()).arg(
                item.m_iconSizePx);
        }

        html += QStringLiteral("<tr>");
        html += QStringLiteral(
                "<td class=\"icon-list-icon col-compact\" width=\"1%\" align=\"left\" valign=\"%1\" "
                "style=\"padding-right: %2px;\">%3</td>").
                arg(vAlign).arg(ICON_LIST_SPACING_PX).arg(iconCellHtml);
        html += QStringLiteral("<td class=\"icon-list-text\" align=\"left\" valign=\"%1\">%2</td>").arg(vAlign, item.m_contentHtml);
        html += QStringLiteral("</tr>");
    }
    html += QStringLiteral("</table>");
    return html;
}

QString LC_HelpHtmlRenderer::renderKeyValueBox(const QString& cssClass, const QList<LC_HelpKeyValueRow>& rows, bool compactLayout) {
    if (rows.isEmpty()) {
        return QString();
    }

    const bool hasTrailing = std::any_of(rows.cbegin(), rows.cend(), [](const LC_HelpKeyValueRow& row) {
        return !row.m_trailingHtml.isEmpty();
    });
    const int rowCount = static_cast<int>(rows.size());

    auto buildRowClass = [](int index) -> QString {
        QStringList classes;
        if (index == 0) {
            classes.append(QStringLiteral("kv-row-first"));
        }
        classes.append(QStringLiteral("kv-row-sep"));
        return QStringLiteral(" class=\"%1\"").arg(classes.join(QLatin1Char(' ')));
    };

    if (compactLayout) {
        QString html = QStringLiteral("<table class=\"%1-stacked\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">").arg(
            cssClass.toHtmlEscaped());
        for (int i = 0; i < rowCount; ++i) {
            const LC_HelpKeyValueRow& row = rows.at(i);
            html += QStringLiteral("<tr%1><td align=\"left\" valign=\"top\"><strong>%2:</strong> %3</td>").arg(
                buildRowClass(i), row.m_labelHtml, row.m_valueHtml);
            if (hasTrailing) {
                html += QStringLiteral("<td class=\"col-compact kv-trailing\" width=\"1%\" align=\"right\" valign=\"top\">%1</td>").arg(
                    row.m_trailingHtml);
            }
            html += QStringLiteral("</tr>");
        }
        html += QStringLiteral("</table>");
        return html;
    }

    QString html = QStringLiteral("<table class=\"%1\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">").arg(cssClass.toHtmlEscaped());
    for (int i = 0; i < rowCount; ++i) {
        const LC_HelpKeyValueRow& row = rows.at(i);
        html += QStringLiteral(
            "<tr%1>" "<th class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%2</th>"
            "<td align=\"left\" valign=\"top\">%3</td>").arg(buildRowClass(i), row.m_labelHtml, row.m_valueHtml);
        if (hasTrailing) {
            html += QStringLiteral("<td class=\"col-compact kv-trailing\" width=\"1%\" align=\"right\" valign=\"top\">%1</td>").arg(
                row.m_trailingHtml);
        }
        html += QStringLiteral("</tr>");
    }
    html += QStringLiteral("</table>");
    return html;
}

QString LC_HelpHtmlRenderer::renderToc(const QString& title, const QList<LC_HelpTocEntry>& entries) {
    if (entries.isEmpty()) {
        return QString();
    }

    QString html = QStringLiteral(
        "<table class=\"doc-toc\" width=\"100%\"><tr><td>"
        "<div class=\"toc-title\">%1</div><ul class=\"toc-list\">").arg(title.toHtmlEscaped());
    for (const LC_HelpTocEntry& entry : entries) {
        /*
         * Nested entries are indented instead of nested in a second list: a flat
         * list with an inline depth style renders identically in QTextDocument and
         * in a browser, and keeps the anchor map of the PDF generator intact.
         */
        if (entry.m_level > 2) {
            html += QStringLiteral("<li class=\"toc-level-%1\" style=\"margin-left: %2px;\">"
                      "<a href=\"#%3\">%4</a></li>").
                    arg(entry.m_level).arg((entry.m_level - 2) * 16).arg(entry.m_anchor.toHtmlEscaped(), entry.m_label.toHtmlEscaped());
        }
        else {
            html += QStringLiteral("<li><a href=\"#%1\">%2</a></li>").arg(entry.m_anchor.toHtmlEscaped(), entry.m_label.toHtmlEscaped());
        }
    }
    html += QStringLiteral("</ul></td></tr></table>");
    return html;
}

QString LC_HelpHtmlRenderer::renderSectionStart(const QString& anchorId, const QString& title, const QString& intro, int headingLevel) {
    const bool isSubsection = (headingLevel > 2);
    const QString className = isSubsection ? QStringLiteral("subsection-title") : QStringLiteral("section-title");

    QString html;
    if (!anchorId.isEmpty()) {
        html += QStringLiteral("<div class=\"%1\"><a name=\"%2\">%3</a></div>").arg(
            className, anchorId.toHtmlEscaped(), title.toHtmlEscaped());
    }
    else {
        html += QStringLiteral("<div class=\"%1\">%2</div>").arg(className, title.toHtmlEscaped());
    }
    if (!intro.isEmpty()) {
        html += QStringLiteral("<p class=\"section-intro\">%1</p>").arg(intro.toHtmlEscaped());
    }
    return html;
}

QString LC_HelpHtmlRenderer::renderNotice(const QString& text) {
    return QStringLiteral("<div class=\"doc-notice\">%1</div>").arg(text.toHtmlEscaped());
}

QString LC_HelpHtmlRenderer::renderPlaceholderLegend() {
    QString html;
    html += QStringLiteral("<table class=\"data-table\" width=\"100%\"><thead><tr>");
    html += QStringLiteral("<th class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%1</th>").arg(tr("Style").toHtmlEscaped());
    html += QStringLiteral("<th align=\"left\" valign=\"top\">%1</th>").arg(tr("Meaning").toHtmlEscaped());
    html += QStringLiteral("</tr></thead><tbody>");

    const QList<QPair<QString, QString>> items = {
        {QStringLiteral("<kbd class=\"ph-key\">Shift</kbd>"), tr("Keyboard key or shortcut chord")},
        {QStringLiteral("<code class=\"ph-command\">close</code>"), tr("Command-line keyword typed while a tool is active")},
        {QStringLiteral("<strong class=\"ph-action\">click</strong>"), tr("Mouse or pointer gesture")},
        {QStringLiteral("<em class=\"ph-ui\">Command line</em>"), tr("User interface surface, menu, or toolbar element")},
        {QStringLiteral("<span class=\"ph-prompt\">\u201CSpecify first point\u201D</span>"), tr("Prompt displayed in the command line")},
        {QStringLiteral("<span class=\"ph-option\">Pen mode</span>"), tr("Label of a control in the Tool Options bar")},
        {QStringLiteral("<span class=\"ph-choice\">Active</span>"), tr("Selectable choice inside a Tool Options drop-down or selector")}
    };

    for (const auto& item : items) {
        html += QStringLiteral(
            "<tr><td class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"top\">%1</td>"
            "<td align=\"left\" valign=\"top\">%2</td></tr>").arg(item.first, item.second.toHtmlEscaped());
    }

    html += QStringLiteral("</tbody></table>");
    return html;
}

QString LC_HelpHtmlRenderer::formatRichText(const LC_CompoundString& text, LC_HelpRenderMode mode) {
    const QString& raw = text.text();
    if (raw.isEmpty()) {
        return QString();
    }

    const QStringList errors = text.validate();
    if (!errors.isEmpty()) {
        LC_ERR << "LC_DocsHtmlRenderer::formatRichText(): Placeholder validation failed:" << errors.join(QStringLiteral("; ")) << "| text:"
            << raw;
        return raw.toHtmlEscaped();
    }

    return text.expand([](const QString& chunk) {
                           return chunk.toHtmlEscaped();
                       }, [mode](const LC_CompoundStringPlaceholder& placeholder) {
                           const QString escaped = placeholder.text.toHtmlEscaped();
                           if (!placeholder.isLink()) {
                               return wrapPlaceholder(placeholder.type, escaped);
                           }
                           const QString href = formatLinkHref(placeholder.linkKind, placeholder.targetId, placeholder.targetAnchor, mode);
                           if (href.isEmpty()) {
                               return wrapPlaceholder(placeholder.type, escaped);
                           }
                           return QStringLiteral("<a href=\"%1\">%2</a>").arg(href.toHtmlEscaped(),
                                                                              wrapPlaceholder(placeholder.type, escaped));
                       });
}

QString LC_HelpHtmlRenderer::formatLinkHref(LC_StringLinkKind kind, const QString& targetId, const QString& targetAnchor,
                                            LC_HelpRenderMode mode) {
    const bool inApp = (mode == LC_HelpRenderMode::InApp);

    auto appendAnchor = [&targetAnchor](const QString& base) -> QString {
        if (targetAnchor.isEmpty()) {
            return base;
        }
        return base + QLatin1Char('#') + targetAnchor;
    };

    auto defaultAnchor = [&targetAnchor](const QString& fallbackAnchor) -> QString {
        return targetAnchor.isEmpty() ? fallbackAnchor : targetAnchor;
    };

    switch (kind) {
        case LC_StringLinkKind::None: {
            return QString();
        }
        case LC_StringLinkKind::Action: {
            if (inApp) {
                return appendAnchor(QStringLiteral("action-help:") + targetId);
            }
            return QStringLiteral("#") + defaultAnchor(targetId);
        }
        case LC_StringLinkKind::Group: {
            if (inApp) {
                return appendAnchor(QStringLiteral("group:") + targetId);
            }
            return QStringLiteral("#") + defaultAnchor(QStringLiteral("group-") + targetId);
        }
        case LC_StringLinkKind::Page: {
            if (inApp) {
                return appendAnchor(QStringLiteral("page:") + targetId);
            }
            return QStringLiteral("#") + defaultAnchor(pageAnchorId(targetId));
        }
        case LC_StringLinkKind::Anchor: {
            return QStringLiteral("#") + targetAnchor;
        }
    }
    return QString();
}

QString LC_HelpHtmlRenderer::wrapPlaceholder(LC_CompoundStringPlaceholderType type, const QString& escapedText) {
    switch (type) {
        case LC_CompoundStringPlaceholderType::Key: {
            return QStringLiteral("<kbd class=\"ph-key\">%1</kbd>").arg(escapedText);
        }
        case LC_CompoundStringPlaceholderType::Command: {
            return QStringLiteral("<code class=\"ph-command\">%1</code>").arg(escapedText);
        }
        case LC_CompoundStringPlaceholderType::Action: {
            return QStringLiteral("<strong class=\"ph-action\">%1</strong>").arg(escapedText);
        }
        case LC_CompoundStringPlaceholderType::UiElement: {
            return QStringLiteral("<em class=\"ph-ui\">%1</em>").arg(escapedText);
        }
        case LC_CompoundStringPlaceholderType::Prompt: {
            return QStringLiteral("<span class=\"ph-prompt\">\u201C%1\u201D</span>").arg(escapedText);
        }
        case LC_CompoundStringPlaceholderType::Option: {
            return QStringLiteral("<span class=\"ph-option\">%1</span>").arg(escapedText);
        }
        case LC_CompoundStringPlaceholderType::Choice: {
            return QStringLiteral("<span class=\"ph-choice\">%1</span>").arg(escapedText);
        }
    }
    return escapedText;
}

QString LC_HelpHtmlRenderer::renderBacklinkHtml(const QString& href, const QString& targetTitle) {
    if (href.isEmpty() || targetTitle.isEmpty()) {
        return QString();
    }
    const QString linkText = tr("Up to %1").arg(targetTitle);
    const QString tooltip = tr("Go to %1").arg(targetTitle);
    return QStringLiteral("<div class=\"doc-backlink\"><a href=\"%1\" title=\"%2\">%3</a></div>").arg(
        href.toHtmlEscaped(), tooltip.toHtmlEscaped(), linkText.toHtmlEscaped());
}

QString LC_HelpHtmlRenderer::wrapStyledInAppDocument(const QString& title, const QString& bodyHtml, const QPalette& palette,
                                                     const LC_HelpHtmlOptions& options) {
    const QString css = (options.m_mode == LC_HelpRenderMode::Pdf)
                            ? buildPdfStylesheet(options.m_bodyFontPt, options.m_primaryFontFamily, options.m_monospaceFontFamily)
                            : buildInAppStylesheet(palette, options);
    return wrapHtmlDocument(title, css, QStringLiteral("action-doc"), bodyHtml);
}

QString LC_HelpHtmlRenderer::renderBottomNav(const LC_HelpNavLinks& navLinks) {
    if (!navLinks.m_hasBar) {
        return QString();
    }

    auto renderNavLink = [](const QString& href, const QString& label, const QString& tooltip) -> QString {
        if (href.isEmpty()) {
            return QStringLiteral("<span class=\"doc-nav-disabled\">%1</span>").arg(label.toHtmlEscaped());
        }
        return QStringLiteral("<a href=\"%1\" title=\"%2\">%3</a>").arg(href.toHtmlEscaped(), tooltip.toHtmlEscaped(),
                                                                        label.toHtmlEscaped());
    };

    const QString prevHtml = renderNavLink(navLinks.m_prevHref, tr("< Previous"), navLinks.m_prevTooltip);
    const QString upHtml = (!navLinks.m_upHref.isEmpty() && !navLinks.m_upLabel.isEmpty())
                               ? renderNavLink(navLinks.m_upHref, navLinks.m_upLabel, navLinks.m_upTooltip)
                               : QString();
    const QString nextHtml = renderNavLink(navLinks.m_nextHref, tr("Next >"), navLinks.m_nextTooltip);

    return QStringLiteral(
        "<table class=\"doc-bottom-nav\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">"
        "<tr>"
        "<td width=\"33%\" align=\"left\" valign=\"middle\">%1</td>"
        "<td width=\"34%\" align=\"center\" valign=\"middle\">%2</td>"
        "<td width=\"33%\" align=\"right\" valign=\"middle\">%3</td>"
        "</tr>" "</table>").arg(prevHtml, upHtml, nextHtml);
}

QString LC_HelpHtmlRenderer::renderDataTable(const QString& cssClass, const QList<LC_HelpTableColumn>& columns,
                                             const QList<LC_HelpTableRow>& rows, bool compactLayout) {
    if (rows.isEmpty()) {
        return QString();
    }

    /*
     * Compact layout: the same rows rendered as a stacked list. A per-cell table
     * cannot survive a phone-width pane, and the row already carries the stacked
     * strings for exactly this case.
     */
    if (compactLayout) {
        QString html = QStringLiteral("<ul class=\"stacked-list\">");
        for (const LC_HelpTableRow& row : rows) {
            html += QStringLiteral("<li>");
            html += row.m_stackedTitleHtml;
            html += row.m_stackedTitleSuffixHtml;
            html += row.m_stackedMetaHtml;
            html += row.m_stackedBodyHtml;
            html += QStringLiteral("</li>");
        }
        html += QStringLiteral("</ul>");
        return html;
    }

    auto cellAttributes = [](const LC_HelpTableColumn* column, const QString& tag) -> QString {
        QString attributes = QStringLiteral("<") + tag;
        if (column != nullptr) {
            if (column->m_compactWidth) {
                attributes += QStringLiteral(" class=\"col-compact\" width=\"1%\"");
            }
            else if (column->m_widthPercent > 0) {
                attributes += QStringLiteral(" width=\"%1%\"").arg(column->m_widthPercent);
            }
        }
        return attributes + QStringLiteral(" align=\"left\" valign=\"top\">");
    };

    QString html = QStringLiteral("<table");
    if (!cssClass.isEmpty()) {
        html += QStringLiteral(" class=\"%1\"").arg(cssClass.toHtmlEscaped());
    }
    html += QStringLiteral(" width=\"100%\"><thead><tr>");
    for (const LC_HelpTableColumn& column : columns) {
        html += cellAttributes(&column, QStringLiteral("th")) + column.m_headerHtml + QStringLiteral("</th>");
    }
    html += QStringLiteral("</tr></thead><tbody>");
    for (const LC_HelpTableRow& row : rows) {
        html += QStringLiteral("<tr>");
        for (int i = 0; i < static_cast<int>(row.m_cellsHtml.size()); ++i) {
            const LC_HelpTableColumn* column = (i < static_cast<int>(columns.size())) ? &columns.at(i) : nullptr;
            html += cellAttributes(column, QStringLiteral("td")) + row.m_cellsHtml.at(i) + QStringLiteral("</td>");
        }
        html += QStringLiteral("</tr>");
    }
    html += QStringLiteral("</tbody></table>");
    return html;
}

QString LC_HelpHtmlRenderer::renderParagraphs(const QStringList& paragraphsHtml) {
    QString html;
    for (const QString& paragraph : paragraphsHtml) {
        if (paragraph.trimmed().isEmpty()) {
            continue;
        }
        html += QStringLiteral("<p>%1</p>").arg(paragraph);
    }
    return html;
}

QString LC_HelpHtmlRenderer::renderBulletList(const QStringList& itemsHtml, bool ordered) {
    QString html;
    for (const QString& item : itemsHtml) {
        if (item.trimmed().isEmpty()) {
            continue;
        }
        html += QStringLiteral("<li>%1</li>").arg(item);
    }
    if (html.isEmpty()) {
        return QString();
    }
    return ordered
               ? QStringLiteral("<ol class=\"howto-list\">%1</ol>").arg(html)
               : QStringLiteral("<ul class=\"tips-list\">%1</ul>").arg(html);
}

QString LC_HelpHtmlRenderer::renderStepList(const QStringList& stepsHtml) {
    return renderBulletList(stepsHtml, true);
}

QString LC_HelpHtmlRenderer::renderCodeBlock(const QString& codeHtml, const QString& caption) {
    if (codeHtml.isEmpty()) {
        return QString();
    }
    QString html = QStringLiteral(
        "<table class=\"doc-code\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">"
        "<tr><td class=\"doc-code-cell\"><pre class=\"doc-code-pre\">%1</pre></td></tr></table>").arg(codeHtml.toHtmlEscaped());
    if (!caption.isEmpty()) {
        html += QStringLiteral("<div class=\"doc-figure-caption\">%1</div>").arg(caption.toHtmlEscaped());
    }
    return html;
}

namespace {
    bool isLciIconPath(const QString& imagePath) {
        return imagePath.endsWith(QStringLiteral(".lci"), Qt::CaseInsensitive);
    }

    int naturalImageWidthPx(const QString& imagePath) {
        if (imagePath.isEmpty() || isLciIconPath(imagePath)) {
            return 0;
        }

        QString resourcePath = imagePath;
        if (resourcePath.startsWith(QStringLiteral("qrc:/"))) {
            resourcePath = QStringLiteral(":/") + resourcePath.mid(5);
        }
        if (!resourcePath.startsWith(QLatin1Char(':'))) {
            return 0;
        }

        if (resourcePath.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive)) {
            QSvgRenderer renderer(resourcePath);
            if (!renderer.isValid()) {
                return 0;
            }
            QSize size = renderer.defaultSize();
            if (size.width() <= 0 || size.height() <= 0) {
                return 0;
            }
            constexpr int maxRasterPixelSize = 1024;
            if (size.width() > maxRasterPixelSize || size.height() > maxRasterPixelSize) {
                size.scale(QSize(maxRasterPixelSize, maxRasterPixelSize), Qt::KeepAspectRatio);
            }
            return size.width();
        }

        QImageReader reader(resourcePath);
        const QSize size = reader.size();
        return (size.isValid() && size.width() > 0) ? size.width() : 0;
    }

    int resolveConstrainedImageWidthPx(const QString& imagePath, int requestedMaxWidthPx, int containerLimitPx) {
        const int req = qMax(0, requestedMaxWidthPx);
        const int cap = qMax(0, containerLimitPx);

        if (isLciIconPath(imagePath)) {
            if (req <= 0) {
                return 0;
            }
            return (cap > 0) ? qMin(req, cap) : req;
        }

        int effectiveLimit = 0;
        if (req > 0 && cap > 0) {
            effectiveLimit = qMin(req, cap);
        }
        else {
            effectiveLimit = qMax(req, cap);
        }

        const int naturalWidth = naturalImageWidthPx(imagePath);
        if (naturalWidth > 0) {
            if (effectiveLimit > 0 && naturalWidth > effectiveLimit) {
                return effectiveLimit;
            }
            return 0;
        }

        return effectiveLimit;
    }

    /*
     * Inline <img> for figures and media blocks. A width is emitted only when the
     * caller knows one: QTextDocument keeps the natural aspect ratio for a
     * single-axis width, and an unknown width must not become width="0".
     */
    QString buildImageTag(const QString& imagePath, const QString& altText, int widthPx) {
        QString html = QStringLiteral("<img src=\"%1\" alt=\"%2\"").arg(imagePath.toHtmlEscaped(), altText.toHtmlEscaped());
        if (widthPx > 0) {
            html += QStringLiteral(" width=\"%1\"").arg(widthPx);
        }
        return html + QStringLiteral(">");
    }
}

QString LC_HelpHtmlRenderer::renderFigure(const QString& imagePath, const QString& altText, const LC_CompoundString& caption, int maxWidthPx,
                                          int containerMaxWidthPx, LC_HelpRenderMode mode) {
    if (imagePath.isEmpty()) {
        return QString();
    }

    const int widthPx = resolveConstrainedImageWidthPx(imagePath, maxWidthPx, containerMaxWidthPx);

    QString html = QStringLiteral("<div class=\"doc-figure\">");
    html += QStringLiteral("<div class=\"doc-figure-image\">%1</div>").arg(buildImageTag(imagePath, altText, widthPx));
    if (!caption.isEmpty()) {
        html += QStringLiteral("<div class=\"doc-figure-caption\">%1</div>").arg(formatRichText(caption, mode));
    }
    html += QStringLiteral("</div>");
    return html;
}

QString LC_HelpHtmlRenderer::renderMediaTextBlock(const LC_HelpMediaBlock& block, bool compactLayout, LC_HelpRenderMode mode) {
    const bool hasImage = !block.m_imagePath.isEmpty();
    const bool hasText = !block.m_textColumnHtml.isEmpty();
    const QString captionHtml = block.m_caption.isEmpty()
                                    ? QString()
                                    : QStringLiteral("<div class=\"doc-figure-caption\">%1</div>").arg(
                                        formatRichText(block.m_caption, mode));
    if (!hasImage && !hasText && captionHtml.isEmpty()) {
        return QString();
    }

    const bool sideBySide = !compactLayout && hasImage && hasText && (block.m_side != LC_HelpMediaSide::None);

    const int percent = std::clamp(block.m_imageColumnPercent, 10, 90);
    int containerLimitPx = qMax(0, block.m_containerMaxWidthPx);
    if (sideBySide && containerLimitPx > 0) {
        containerLimitPx = qMax(40, (containerLimitPx * percent / 100) - 12);
    }

    const int imageWidthPx = resolveConstrainedImageWidthPx(block.m_imagePath, block.m_imageMaxWidthPx, containerLimitPx);

    const QString imageHtml = hasImage
                                  ? QStringLiteral("<div class=\"doc-media-image\">%1</div>").arg(
                                      buildImageTag(block.m_imagePath, block.m_imageAlt, imageWidthPx))
                                  : QString();
    const QString textHtml = hasText ? QStringLiteral("<div class=\"doc-media-text\">%1</div>").arg(block.m_textColumnHtml) : QString();

    if (!sideBySide) {
        QString html = QStringLiteral("<div class=\"doc-media\">");
        html += imageHtml;
        html += textHtml;
        html += captionHtml;
        html += QStringLiteral("</div>");
        return html;
    }

    const bool imageFirst = (block.m_side == LC_HelpMediaSide::ImageLeft);
    const QString imageCell = QStringLiteral(
            "<td class=\"doc-media-image\" width=\"%1%\" align=\"left\" " "valign=\"top\" style=\"padding-%2: 10px;\">%3</td>").arg(percent)
       .
        arg(imageFirst ? QStringLiteral("right") : QStringLiteral("left")).arg(imageHtml);
    const QString textCell = QStringLiteral("<td class=\"doc-media-text\" width=\"%1%\" align=\"left\" " "valign=\"top\">%2</td>").
                             arg(100 - percent).arg(block.m_textColumnHtml);

    QString html = QStringLiteral("<table class=\"doc-media\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><tr>");
    html += imageFirst ? imageCell + textCell : textCell + imageCell;
    html += QStringLiteral("</tr></table>");
    html += captionHtml;
    return html;
}

QString LC_HelpHtmlRenderer::renderNoticeBox(LC_HelpNoticeKind kind, const QString& bodyHtml) {
    if (bodyHtml.isEmpty()) {
        return QString();
    }

    QString label;
    QString kindClass;
    switch (kind) {
        case LC_HelpNoticeKind::Note:
            label = tr("Note");
            kindClass = QStringLiteral("notice-note");
            break;
        case LC_HelpNoticeKind::Tip:
            label = tr("Tip");
            kindClass = QStringLiteral("notice-tip");
            break;
        case LC_HelpNoticeKind::Important:
            label = tr("Important");
            kindClass = QStringLiteral("notice-important");
            break;
        case LC_HelpNoticeKind::Warning:
            label = tr("Warning");
            kindClass = QStringLiteral("notice-warning");
            break;
        case LC_HelpNoticeKind::Generic:
            break;
    }

    const QString classAttribute = kindClass.isEmpty() ? QString() : QStringLiteral(" ") + kindClass;
    QString html = QStringLiteral("<table class=\"doc-notice-box\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><tr>");
    html += QStringLiteral("<td class=\"doc-notice-cell%1\">").arg(classAttribute);
    if (!label.isEmpty()) {
        html += QStringLiteral("<strong class=\"notice-label\">%1:</strong> ").arg(label.toHtmlEscaped());
    }
    html += bodyHtml;
    html += QStringLiteral("</td></tr></table>");
    return html;
}

QString LC_HelpHtmlRenderer::renderPdfGroupHeader(const QString& iconPath, int iconSizePx, const QString& title, const QString& description,
                                                  bool isChapter) {
    const QString tableClass = isChapter ? QStringLiteral("pdf-chapter-header") : QStringLiteral("pdf-subgroup-header");
    const QString cellClass = isChapter ? QStringLiteral("pdf-chapter-cell") : QStringLiteral("pdf-subgroup-cell");
    const QString titleHtml = isChapter
                                  ? QStringLiteral("<div class=\"chapter-title\">%1</div>").arg(title.toHtmlEscaped())
                                  : QStringLiteral("<div class=\"subgroup-title\">%1</div>").arg(title.toHtmlEscaped());

    QString html = QStringLiteral(
        "<table class=\"%1\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">" "<tr><td class=\"%2\" align=\"left\" valign=\"top\">"
        "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><tr>").arg(tableClass, cellClass);

    if (!iconPath.isEmpty()) {
        html += QStringLiteral(
                "<td width=\"1%\" align=\"left\" valign=\"middle\" style=\"padding-right: %1px;\">"
                "<img src=\"%2\" width=\"%3\" height=\"%3\" alt=\"%4\">" "</td>").arg(HEADER_ICON_SPACING_PX).arg(iconPath.toHtmlEscaped()).
                                                                                  arg(iconSizePx).arg(title.toHtmlEscaped());
    }

    html += QStringLiteral("<td align=\"left\" valign=\"middle\">%1</td></tr></table></td></tr></table>").arg(titleHtml);

    if (!description.isEmpty()) {
        html += QStringLiteral("<p class=\"doc-summary\">%1</p>").arg(description.toHtmlEscaped());
    }
    return html;
}

QString LC_HelpHtmlRenderer::renderPdfCoverHtml(const QString& title, const QStringList& metaParts, bool includePlaceholderLegend) {
    QString html = QStringLiteral("<div class=\"pdf-cover-title\">%1</div>").arg(title.toHtmlEscaped());

    QStringList escapedMeta;
    escapedMeta.reserve(metaParts.size());
    for (const QString& part : metaParts) {
        if (!part.isEmpty()) {
            escapedMeta.append(part.toHtmlEscaped());
        }
    }
    if (!escapedMeta.isEmpty()) {
        html += QStringLiteral("<p class=\"pdf-cover-meta\">%1</p>").arg(escapedMeta.join(QStringLiteral(" &bull; ")));
    }

    if (includePlaceholderLegend) {
        html += renderSectionStart(QString(), tr("Formatting Legend"),
                                   tr("Visual styles used throughout this manual for keys, commands, prompts, and options."));
        html += renderPlaceholderLegend();
    }
    return html;
}

QString LC_HelpHtmlRenderer::renderPdfMasterToc(const QList<LC_HelpPdfTocEntry>& tocEntries, const QHash<QString, int>& anchorPages,
                                                bool isMeasurePass) {
    if (tocEntries.isEmpty()) {
        return QString();
    }

    QString html = QStringLiteral("<div class=\"pdf-anchor-block pdf-page-break\"><a name=\"pdf-toc\">&nbsp;</a></div>");
    html += QStringLiteral(
            "<table class=\"pdf-chapter-header\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">"
            "<tr><td class=\"pdf-chapter-cell\" align=\"left\" valign=\"middle\">" "<div class=\"chapter-title\">%1</div>"
            "</td></tr></table>").
        arg(tr("Table of Contents").toHtmlEscaped());

    html += QStringLiteral("<table class=\"toc-table\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><thead><tr>");
    html += QStringLiteral("<th align=\"left\" valign=\"top\">%1</th>").arg(tr("Section / Topic").toHtmlEscaped());
    html += QStringLiteral("<th class=\"col-compact\" width=\"1%\" align=\"right\" valign=\"top\">%1</th>").arg(tr("Page").toHtmlEscaped());
    html += QStringLiteral("</tr></thead><tbody>");

    for (const LC_HelpPdfTocEntry& entry : tocEntries) {
        const int indentPx = entry.m_depth * 14;
        const QString labelHtml = entry.m_isGroup
                                      ? QStringLiteral("<strong>%1</strong>").arg(entry.m_label.toHtmlEscaped())
                                      : entry.m_label.toHtmlEscaped();

        QString pageText;
        if (isMeasurePass) {
            pageText = QStringLiteral("8888");
        }
        else {
            const int pageNum = anchorPages.value(entry.m_anchor, 0);
            pageText = (pageNum > 0) ? QString::number(pageNum) : QStringLiteral("-");
        }

        html += QStringLiteral(
            "<tr>" "<td align=\"left\" valign=\"top\" style=\"padding-left: %1px;\"><a href=\"#%2\">%3</a></td>"
            "<td class=\"col-compact\" width=\"1%\" align=\"right\" valign=\"top\">%4</td>" "</tr>").arg(indentPx).arg(
            entry.m_anchor.toHtmlEscaped(), labelHtml, pageText.toHtmlEscaped());
    }

    html += QStringLiteral("</tbody></table>");
    return html;
}

QString LC_HelpHtmlRenderer::renderPdfBackLinksHtml(bool includePdfNavLinks, bool includeToc, const QString& parentAnchor,
                                                    const QString& parentTitle) {
    if (!includePdfNavLinks) {
        return QString();
    }

    QStringList backLinks;
    if (includeToc) {
        backLinks.append(QStringLiteral("<a href=\"#pdf-toc\">%1</a>").arg(tr("Back to Contents").toHtmlEscaped()));
    }
    if (!parentAnchor.isEmpty() && !parentTitle.isEmpty()) {
        backLinks.append(
            QStringLiteral("<a href=\"#%1\">%2</a>").arg(parentAnchor.toHtmlEscaped(), tr("Back to %1").arg(parentTitle).toHtmlEscaped()));
    }
    if (backLinks.isEmpty()) {
        return QString();
    }
    return QStringLiteral("<p class=\"pdf-back-links\">%1</p>").arg(backLinks.join(QStringLiteral(" | ")));
}

QString LC_HelpHtmlRenderer::buildHtmlExportStylesheet(int bodyFontPt, const QString& extraCss, const QString& primaryFontFamily,
                                                       const QString& monospaceFontFamily) {
    const int basePt = qMax(6, bodyFontPt);
    const int subPt = qMax(6, basePt - 1);

    QString css = buildPdfCssRules(basePt, primaryFontFamily, monospaceFontFamily);
   css += QStringLiteral(
        "body.action-doc { max-width: 960px; margin-top: 24px; margin-bottom: 32px; "
        "margin-left: auto; margin-right: auto; padding-left: 20px; padding-right: 20px; }"
        "body.action-doc.has-sidebar { max-width: none; margin: 0; padding: 0; }"
        ".doc-layout { display: flex; align-items: flex-start; min-height: 100vh; }"
        "nav.doc-sidebar { width: 280px; flex: 0 0 280px; position: sticky; top: 0; max-height: 100vh; "
        "overflow-y: auto; box-sizing: border-box; padding: 16px 12px 24px 16px; "
        "background-color: #f6f8fa; border-right: 1px solid #d0d7de; }"
        ".doc-sidebar-title { font-size: %2pt; font-weight: bold; color: #1d3557; margin: 0 0 10px 0; "
        "padding-bottom: 6px; border-bottom: 1px solid #d0d7de; }"
        "ul.toc-tree { list-style: none; margin: 0; padding-left: 0; }"
        "ul.toc-tree ul.toc-tree { padding-left: 14px; margin-top: 2px; }"
        "ul.toc-tree li { margin: 2px 0; line-height: 1.35; }"
        "li.toc-node-leaf { padding-left: 14px; }"
        ".doc-sidebar a { display: inline-block; padding: 2px 4px; border-radius: 3px; color: #1f2328; }"
        ".doc-sidebar a:hover { background-color: #eaeef2; text-decoration: none; }"
        ".doc-sidebar a.active { background-color: #ddf4ff; color: #0969da; font-weight: bold; }"
        "details.toc-group > summary { cursor: pointer; padding: 2px 0; }"
        "details.toc-group > summary a { display: inline; }"
        "main.doc-content { flex: 1 1 auto; min-width: 0; margin: 0; padding: 24px 32px 32px 32px; box-sizing: border-box; }" // flex
        // "main.doc-content { flex: 1 1 auto; min-width: 0; max-width: 960px; margin: 0 auto; " // fixed
        "padding: 24px 28px 32px 28px; box-sizing: border-box; }"
        "@media (max-width: 820px) { "
        ".doc-layout { flex-direction: column; } "
        "nav.doc-sidebar { width: 100%; flex: 0 0 auto; position: static; max-height: none; "
        "border-right: none; border-bottom: 1px solid #d0d7de; } "
        "main.doc-content { width: 100%; padding: 18px 16px 28px 16px; } "
        "}"
        "@media print { "
        "nav.doc-sidebar { display: none; } "
        "main.doc-content { max-width: none; margin: 0; padding: 0; } "
        "}"
        "a:hover { text-decoration: underline; }"
        ".pdf-page-break { margin-top: 28px; border-top: 1px solid #d0d7de; padding-top: 8px; }"
        "table.doc-bottom-nav { width: 100%; border-collapse: collapse; margin-top: 18px; }"
        "table.doc-bottom-nav td { border: none; border-top: 1px solid #e6eaef; "
        "padding-top: 8px; padding-bottom: 4px; font-size: %1pt; }"
        "table.doc-bottom-nav a { font-size: %1pt; }"
        ".doc-nav-disabled { font-size: %1pt; color: #6e7781; }"
        ".doc-figure-image img, .doc-media-image img { max-width: 100%; height: auto; }"
        ".doc-ico { display: inline-block; background-repeat: no-repeat; background-position: center; "
        "background-size: contain; vertical-align: middle; "
        "-webkit-print-color-adjust: exact; print-color-adjust: exact; }").arg(subPt).arg(basePt);

    if (!extraCss.isEmpty()) {
        css += extraCss;
    }
    return QStringLiteral("<style>%1</style>").arg(css);
}

QString LC_HelpHtmlRenderer::wrapBrowserHtmlDocument(const QString& title, const QString& css, const QString& bodyClass,
                                                     const QString& bodyHtml, const QString& sidebarHtml,
                                                     const QString& scriptHtml) {
    if (sidebarHtml.isEmpty()) {
        return QStringLiteral(
            "<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
            "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
            "<title>%1</title>%2</head>"
            "<body class=\"%3\">%4%5</body></html>")
            .arg(title.toHtmlEscaped(), css, bodyClass.toHtmlEscaped(), bodyHtml, scriptHtml);
    }

    const QString fullBodyClass = bodyClass + QStringLiteral(" has-sidebar");
    return QStringLiteral(
        "<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
        "<title>%1</title>%2</head>"
        "<body class=\"%3\"><div class=\"doc-layout\">"
        "<nav class=\"doc-sidebar\" aria-label=\"%4\">%5</nav>"
        "<main class=\"doc-content\">%6</main>"
        "</div>%7</body></html>")
        .arg(title.toHtmlEscaped(),
             css,
             fullBodyClass.toHtmlEscaped(),
             tr("Table of Contents").toHtmlEscaped(),
             sidebarHtml,
             bodyHtml,
             scriptHtml);
}

QString LC_HelpHtmlRenderer::renderHtmlSidebarToc(const QString& title,
                                                    const QList<LC_HelpSidebarEntry>& entries,
                                                    const QString& activeHref) {
    if (entries.isEmpty()) {
        return QString();
    }

    bool containsActive = false;
    const QString treeHtml = renderSidebarSubtree(entries, 0, static_cast<int>(entries.size()), activeHref, containsActive);

    QString html;
    if (!title.isEmpty()) {
        html += QStringLiteral("<div class=\"doc-sidebar-title\">%1</div>").arg(title.toHtmlEscaped());
    }
    html += QStringLiteral("<ul class=\"toc-tree\">%1</ul>").arg(treeHtml);
    return html;
}

QString LC_HelpHtmlRenderer::renderHtmlSidebarScript(bool singleFileMode) {
    if (singleFileMode) {
        return QStringLiteral(
            "<script>(function(){"
            "var sb=document.querySelector('.doc-sidebar');"
            "if(!sb){return;}"
            "function activate(href){"
            "if(!href){return;}"
            "sb.querySelectorAll('a.active').forEach(function(el){el.classList.remove('active');});"
            "var links=sb.querySelectorAll('a[href]');"
            "for(var i=0;i<links.length;++i){"
            "if(links[i].getAttribute('href')===href){"
            "links[i].classList.add('active');"
            "var p=links[i].parentElement;"
            "while(p&&p!==sb){if(p.tagName==='DETAILS'){p.open=true;}p=p.parentElement;}"
            "links[i].scrollIntoView({block:'nearest'});"
            "break;"
            "}}}"
            "sb.querySelectorAll('a[href]').forEach(function(link){"
            "link.addEventListener('click',function(e){"
            "if(link.closest('summary')){e.stopPropagation();}"
            "activate(link.getAttribute('href'));"
            "});});"
            "window.addEventListener('hashchange',function(){activate(window.location.hash);});"
            "if(window.location.hash){activate(window.location.hash);}"
            "})();</script>");
    }

    return QStringLiteral(
        "<script>(function(){"
        "var sb=document.querySelector('.doc-sidebar');"
        "if(!sb){return;}"
        "var active=sb.querySelector('a.active');"
        "if(active){active.scrollIntoView({block:'nearest'});}"
        "sb.querySelectorAll('summary a').forEach(function(link){"
        "link.addEventListener('click',function(e){e.stopPropagation();});"
        "});"
        "})();</script>");
}

QString LC_HelpHtmlRenderer::renderHtmlMasterToc(const QList<LC_HelpPdfTocEntry>& tocEntries) {
    if (tocEntries.isEmpty()) {
        return QString();
    }

    QString html = QStringLiteral("<div class=\"pdf-anchor-block pdf-page-break\"><a name=\"pdf-toc\">&nbsp;</a></div>");
    html += QStringLiteral(
            "<table class=\"pdf-chapter-header\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">"
            "<tr><td class=\"pdf-chapter-cell\" align=\"left\" valign=\"middle\">" "<div class=\"chapter-title\">%1</div>"
            "</td></tr></table>").
        arg(tr("Table of Contents").toHtmlEscaped());

    html += QStringLiteral("<table class=\"toc-table\" width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><tbody>");
    for (const LC_HelpPdfTocEntry& entry : tocEntries) {
        const int indentPx = entry.m_depth * 14;
        const QString labelHtml = entry.m_isGroup
                                      ? QStringLiteral("<strong>%1</strong>").arg(entry.m_label.toHtmlEscaped())
                                      : entry.m_label.toHtmlEscaped();
        html += QStringLiteral("<tr><td align=\"left\" valign=\"top\" style=\"padding-left: %1px;\">" "<a href=\"#%2\">%3</a></td></tr>").
                arg(indentPx).arg(entry.m_anchor.toHtmlEscaped(), labelHtml);
    }
    html += QStringLiteral("</tbody></table>");
    return html;
}
