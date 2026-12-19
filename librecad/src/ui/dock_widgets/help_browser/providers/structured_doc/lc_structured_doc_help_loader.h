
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

#ifndef LC_STRUCTURED_DOC_HELP_LOADER_H
#define LC_STRUCTURED_DOC_HELP_LOADER_H

#include <QList>
#include <QString>
#include <QStringList>

#include "lc_help_loader_base.h"
#include "lc_structured_doc_descriptor.h"

struct LC_StructuredDocLoadResult {
    QList<LC_StructuredDocGroup> m_groups;
    QList<LC_StructuredDocDescriptor> m_descriptors;
    QStringList m_errors;
    int m_filesProcessed{0};
};

class LC_StructuredDocHelpLoader : public LC_HelpLoaderBase {
public:
    struct LC_SourceRoot {
        QString m_logicalKey;
        QStringList m_prefixes;
        QStringList m_excludedSubdirs;
    };

    LC_StructuredDocHelpLoader();
    explicit LC_StructuredDocHelpLoader(const QString& resourcePrefix,
                                        const QString& fallbackPrefix = QString(),
                                        const QStringList& excludedSubdirs = {});
    explicit LC_StructuredDocHelpLoader(const QStringList& resourcePrefixes,
                                        const QStringList& excludedSubdirs = {});
    ~LC_StructuredDocHelpLoader() override = default;

    LC_StructuredDocLoadResult loadAll(bool allowPartial = false) const;

private:
    void initDefaultRoots();
    void processRoot(const LC_SourceRoot& root, bool allowPartial, QSet<QString>& seenLogicalPaths,
                     LC_StructuredDocLoadResult& outResult) const;
    void processFile(const QString& filePath, bool allowPartial,
                     LC_StructuredDocLoadResult& outResult) const;

    static QString toScanPath(const QString& prefix);
    static QStringList normalizeExcludedSubdirs(const QStringList& excludedSubdirs);
    static bool isExcludedRelativePath(const QString& relPath, const QStringList& excludedSubdirs);
    static QList<QPair<QString, QString>> collectRelativeMarkdownFiles(const QString& prefix,
                                                                       const QStringList& excludedSubdirs);

    bool m_useDefaultSystemRoots{false};
    QList<LC_SourceRoot> m_sourceRoots;
};

#endif
