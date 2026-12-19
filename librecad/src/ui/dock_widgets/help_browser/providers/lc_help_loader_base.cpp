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

#include "lc_help_loader_base.h"

#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>

#include "rs_debug.h"


LC_HelpLoaderBase::LC_HelpLoaderBase(const QString& resourcePrefix, const QString& fallbackPrefix) {
    QStringList prefixes;
    if (!resourcePrefix.trimmed().isEmpty()) {
        prefixes.append(resourcePrefix);
    }
    if (!fallbackPrefix.trimmed().isEmpty()) {
        prefixes.append(fallbackPrefix);
    }
    setResourcePrefixes(prefixes);
}

LC_HelpLoaderBase::LC_HelpLoaderBase(const QStringList& resourcePrefixes) {
    setResourcePrefixes(resourcePrefixes);
}

const QString& LC_HelpLoaderBase::resourcePrefix() const {
    static const QString empty;
    return m_resourcePrefixes.isEmpty() ? empty : m_resourcePrefixes.first();
}

const QString& LC_HelpLoaderBase::fallbackPrefix() const {
    static const QString empty;
    return (m_resourcePrefixes.size() > 1) ? m_resourcePrefixes.at(1) : empty;
}

void LC_HelpLoaderBase::setResourcePrefix(const QString& resourcePrefix) {
    QStringList updated;
    const QString primary = normalizePrefix(resourcePrefix);
    if (!primary.isEmpty()) {
        updated.append(primary);
    }
    if (m_resourcePrefixes.size() > 1) {
        updated.append(m_resourcePrefixes.mid(1));
    }
    setResourcePrefixes(updated);
}

void LC_HelpLoaderBase::setFallbackPrefix(const QString& fallbackPrefix) {
    QStringList updated;
    if (!m_resourcePrefixes.isEmpty()) {
        updated.append(m_resourcePrefixes.first());
    }
    const QString fallback = normalizePrefix(fallbackPrefix);
    if (!fallback.isEmpty()) {
        updated.append(fallback);
    }
    setResourcePrefixes(updated);
}

void LC_HelpLoaderBase::setResourcePrefixes(const QStringList& resourcePrefixes) {
    QStringList normalizedPrefixes;
    for (const QString& prefix : resourcePrefixes) {
        const QString normalized = normalizePrefix(prefix);
        if (!normalized.isEmpty() && !normalizedPrefixes.contains(normalized)) {
            normalizedPrefixes.append(normalized);
        }
    }
    m_resourcePrefixes = normalizedPrefixes;
    m_filesystemIndexCache.clear();
}

bool LC_HelpLoaderBase::isQrcPrefix(const QString& prefix) {
    return prefix.startsWith(QStringLiteral(":/"))
        || prefix.startsWith(QStringLiteral("qrc:/"), Qt::CaseInsensitive);
}

const QHash<QString, QString>& LC_HelpLoaderBase::filesystemIndexForPrefix(const QString& prefix) const {
    const auto existing = m_filesystemIndexCache.constFind(prefix);
    if (existing != m_filesystemIndexCache.constEnd()) {
        return *existing;
    }

    QStringList discoveredFiles;
    if (QFileInfo(prefix).isDir()) {
        QDirIterator it(prefix, {QStringLiteral("*.md")}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            discoveredFiles.append(it.next());
        }
        discoveredFiles.sort();
    }

    QHash<QString, QString> index;
    for (const QString& filePath : discoveredFiles) {
        const QString fileName = QFileInfo(filePath).fileName();
        if (index.contains(fileName)) {
            LC_ERR << "LC_HelpLoaderBase: Duplicate help file" << fileName
                   << "at" << filePath << "(keeping" << index.value(fileName) << ")";
        }
        else {
            index.insert(fileName, filePath);
        }
    }

    const auto inserted = m_filesystemIndexCache.insert(prefix, std::move(index));
    return *inserted;
}

QString LC_HelpLoaderBase::resolveExistingResourcePath(const QString& id) const {
    if (id.isEmpty()) {
        return QString();
    }

    const QString fileName = composeFileName(id);
    for (const QString& prefix : m_resourcePrefixes) {
        const QString directPath = composeResourcePath(prefix, id);
        if (!directPath.isEmpty() && resourceExists(directPath)) {
            return directPath;
        }

        if (!isQrcPrefix(prefix)) {
            const QHash<QString, QString>& index = filesystemIndexForPrefix(prefix);
            const auto it = index.constFind(fileName);
            if (it != index.constEnd()) {
                return it.value();
            }
        }
    }

    return QString();
}


QString LC_HelpLoaderBase::composeFileName(const QString& id) const {
    return id + QStringLiteral(".md");
}

QString LC_HelpLoaderBase::composeResourcePath(const QString& prefix, const QString& id) const {
    const QString normalized = normalizePrefix(prefix);
    if (normalized.isEmpty() || id.isEmpty()) {
        return QString();
    }
    return normalized + QLatin1Char('/') + composeFileName(id);
}



bool LC_HelpLoaderBase::resourceExists(const QString& resourcePath) const {
    if (resourcePath.isEmpty()) {
        return false;
    }
    return QFile::exists(resourcePath);
}

bool LC_HelpLoaderBase::loadResource(const QString& resourcePath, QByteArray& outContent, QString* error) const {
    outContent.clear();
    if (resourcePath.isEmpty()) {
        if (error != nullptr) {
            *error = QStringLiteral("Resource path is empty");
        }
        return false;
    }

    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error != nullptr) {
            *error = QStringLiteral("Failed to open resource '%1': %2").arg(resourcePath, file.errorString());
        }
        return false;
    }

    outContent = file.readAll();
    return true;
}

QString LC_HelpLoaderBase::normalizePrefix(const QString& prefix) {
    QString result = prefix.trimmed();
    while (result.endsWith(QLatin1Char('/'))) {
        result.chop(1);
    }
    return result;
}

void LC_HelpLoaderBase::logErrors(const QString& context, const QStringList& errors) {
    for (const QString& error : errors) {
        LC_ERR << context << ":" << error;
    }
}
