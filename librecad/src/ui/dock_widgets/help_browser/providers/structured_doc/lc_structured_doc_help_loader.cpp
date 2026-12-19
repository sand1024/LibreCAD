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

#include "lc_structured_doc_help_loader.h"

#include <algorithm>
#include <utility>

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QPair>
#include <QSet>

#include "lc_structured_doc_md_parser.h"
#include "rs_system.h"

LC_StructuredDocHelpLoader::LC_StructuredDocHelpLoader()
    : LC_HelpLoaderBase(QStringList{})
    , m_useDefaultSystemRoots(true) {
    initDefaultRoots();
}

LC_StructuredDocHelpLoader::LC_StructuredDocHelpLoader(const QString& resourcePrefix,
                                                       const QString& fallbackPrefix,
                                                       const QStringList& excludedSubdirs)
    : LC_HelpLoaderBase(resourcePrefix, fallbackPrefix) {
    LC_SourceRoot root;
    root.m_logicalKey = QStringLiteral("custom");
    root.m_prefixes = resourcePrefixes();
    root.m_excludedSubdirs = normalizeExcludedSubdirs(excludedSubdirs);
    m_sourceRoots.append(std::move(root));
}

LC_StructuredDocHelpLoader::LC_StructuredDocHelpLoader(const QStringList& resourcePrefixes,
                                                       const QStringList& excludedSubdirs)
    : LC_HelpLoaderBase(resourcePrefixes) {
    LC_SourceRoot root;
    root.m_logicalKey = QStringLiteral("custom");
    root.m_prefixes = this->resourcePrefixes();
    root.m_excludedSubdirs = normalizeExcludedSubdirs(excludedSubdirs);
    m_sourceRoots.append(std::move(root));
}

void LC_StructuredDocHelpLoader::initDefaultRoots() {
    RS_SYSTEM->ensureHelpResourcesLoaded();

    m_sourceRoots.clear();

    LC_SourceRoot manualRoot;
    manualRoot.m_logicalKey = QStringLiteral("manual");
    manualRoot.m_prefixes = RS_SYSTEM->helpResourcePrefixes(QStringLiteral("manual"));

    LC_SourceRoot referenceRoot;
    referenceRoot.m_logicalKey = QStringLiteral("reference");
    referenceRoot.m_prefixes = RS_SYSTEM->helpResourcePrefixes(QStringLiteral("reference"));
    referenceRoot.m_excludedSubdirs = {QStringLiteral("actions")};

    QStringList combined;
    combined.append(manualRoot.m_prefixes);
    combined.append(referenceRoot.m_prefixes);
    setResourcePrefixes(combined);

    m_sourceRoots.append(std::move(manualRoot));
    m_sourceRoots.append(std::move(referenceRoot));
}

QString LC_StructuredDocHelpLoader::toScanPath(const QString& prefix) {
    QString normalized = normalizePrefix(prefix);
    if (normalized.startsWith(QStringLiteral("qrc:/"), Qt::CaseInsensitive)) {
        normalized = QStringLiteral(":/") + normalized.mid(5);
    }
    return normalized;
}

QStringList LC_StructuredDocHelpLoader::normalizeExcludedSubdirs(const QStringList& excludedSubdirs) {
    QStringList result;
    for (const QString& dir : excludedSubdirs) {
        QString cleaned = QDir::fromNativeSeparators(dir.trimmed());
        while (cleaned.startsWith(QLatin1Char('/'))) {
            cleaned.remove(0, 1);
        }
        while (cleaned.endsWith(QLatin1Char('/'))) {
            cleaned.chop(1);
        }
        if (!cleaned.isEmpty() && !result.contains(cleaned)) {
            result.append(cleaned);
        }
    }
    return result;
}

bool LC_StructuredDocHelpLoader::isExcludedRelativePath(const QString& relPath,
                                                        const QStringList& excludedSubdirs) {
    for (const QString& excl : excludedSubdirs) {
        if (relPath == excl || relPath.startsWith(excl + QLatin1Char('/'))) {
            return true;
        }
    }
    return false;
}

QList<QPair<QString, QString>> LC_StructuredDocHelpLoader::collectRelativeMarkdownFiles(
    const QString& prefix, const QStringList& excludedSubdirs) {
    QList<QPair<QString, QString>> files;
    const QString scanRoot = toScanPath(prefix);
    if (scanRoot.isEmpty() || !QFileInfo(scanRoot).isDir()) {
        return files;
    }

    const QDir rootDir(scanRoot);
    QDirIterator it(scanRoot, {QStringLiteral("*.md")}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString filePath = it.next();
        const QString relPath = QDir::fromNativeSeparators(rootDir.relativeFilePath(filePath));
        if (relPath.isEmpty() || relPath.startsWith(QStringLiteral("../"))) {
            continue;
        }
        if (isExcludedRelativePath(relPath, excludedSubdirs)) {
            continue;
        }
        files.append(qMakePair(relPath, filePath));
    }

    std::sort(files.begin(), files.end(),
              [](const QPair<QString, QString>& a, const QPair<QString, QString>& b) {
                  return a.first < b.first;
              });
    return files;
}

void LC_StructuredDocHelpLoader::processFile(const QString& filePath, bool allowPartial,
                                             LC_StructuredDocLoadResult& outResult) const {
    ++outResult.m_filesProcessed;

    QByteArray content;
    QString readError;
    if (!loadResource(filePath, content, &readError)) {
        logErrors(filePath, {readError});
        outResult.m_errors.append(QStringLiteral("%1: %2").arg(filePath, readError));
        return;
    }

    if (content.trimmed().isEmpty()) {
        const QString msg = QStringLiteral("Structured doc resource '%1' is empty").arg(filePath);
        logErrors(filePath, {msg});
        outResult.m_errors.append(msg);
        return;
    }

    LC_StructuredDocParseResult parsed;
    QStringList parseErrors;
    const bool ok = LC_StructuredDocMdParser::parse(content, parsed, &parseErrors, allowPartial);
    if (!ok) {
        logErrors(filePath, parseErrors);
        for (const QString& err : parseErrors) {
            outResult.m_errors.append(QStringLiteral("%1: %2").arg(filePath, err));
        }
        if (!allowPartial) {
            return;
        }
    }

    if (parsed.isGroup()) {
        if (!parsed.m_group.id().isEmpty()) {
            outResult.m_groups.append(std::move(parsed.m_group));
        }
    }
    else {
        if (!parsed.m_page.id().isEmpty()) {
            outResult.m_descriptors.append(std::move(parsed.m_page));
        }
    }
}

void LC_StructuredDocHelpLoader::processRoot(const LC_SourceRoot& root, bool allowPartial,
                                             QSet<QString>& seenLogicalPaths,
                                             LC_StructuredDocLoadResult& outResult) const {
    for (const QString& prefix : root.m_prefixes) {
        const QList<QPair<QString, QString>> files =
            collectRelativeMarkdownFiles(prefix, root.m_excludedSubdirs);
        for (const QPair<QString, QString>& entry : files) {
            const QString logicalKey = root.m_logicalKey + QLatin1Char('/') + entry.first;
            if (seenLogicalPaths.contains(logicalKey)) {
                continue;
            }
            seenLogicalPaths.insert(logicalKey);
            processFile(entry.second, allowPartial, outResult);
        }
    }
}

LC_StructuredDocLoadResult LC_StructuredDocHelpLoader::loadAll(bool allowPartial) const {
    LC_StructuredDocLoadResult result;
    if (m_useDefaultSystemRoots) {
        RS_SYSTEM->ensureHelpResourcesLoaded();
    }

    QSet<QString> seenLogicalPaths;
    for (const LC_SourceRoot& root : m_sourceRoots) {
        processRoot(root, allowPartial, seenLogicalPaths, result);
    }
    return result;
}
