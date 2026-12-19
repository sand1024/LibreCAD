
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

#ifndef LC_HELP_LOADER_BASE_H
#define LC_HELP_LOADER_BASE_H

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>

enum class LC_HelpLoadStatus {
    Success,
    NotFound,
    ParseError,
    ValidationError,
};

struct LC_HelpLoadResult {
    LC_HelpLoadStatus m_status = LC_HelpLoadStatus::NotFound;
    QString m_actionId;
    QStringList m_errors;

    bool isSuccess() const {
        return m_status == LC_HelpLoadStatus::Success;
    }
};

class LC_HelpLoaderBase {
public:
    explicit LC_HelpLoaderBase(const QString& resourcePrefix, const QString& fallbackPrefix = QString());
    explicit LC_HelpLoaderBase(const QStringList& resourcePrefixes);
    virtual ~LC_HelpLoaderBase() = default;

    const QString& resourcePrefix() const;
    const QString& fallbackPrefix() const;
    const QStringList& resourcePrefixes() const {
        return m_resourcePrefixes;
    }

    void setResourcePrefix(const QString& resourcePrefix);
    void setFallbackPrefix(const QString& fallbackPrefix);
    void setResourcePrefixes(const QStringList& resourcePrefixes);

    virtual QString composeFileName(const QString& id) const;
    virtual QString composeResourcePath(const QString& prefix, const QString& id) const;

    QString resolveExistingResourcePath(const QString& id) const;
    bool resourceExists(const QString& resourcePath) const;
    bool loadResource(const QString& resourcePath, QByteArray& outContent, QString* error = nullptr) const;

protected:
    static QString normalizePrefix(const QString& prefix);
    static void logErrors(const QString& context, const QStringList& errors);

private:
    static bool isQrcPrefix(const QString& prefix);
    const QHash<QString, QString>& filesystemIndexForPrefix(const QString& prefix) const;

    QStringList m_resourcePrefixes;
    mutable QHash<QString, QHash<QString, QString>> m_filesystemIndexCache;
};;

#endif
