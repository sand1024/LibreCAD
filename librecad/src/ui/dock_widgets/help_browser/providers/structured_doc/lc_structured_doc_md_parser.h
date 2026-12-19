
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

#ifndef LC_STRUCTURED_DOC_MD_PARSER_H
#define LC_STRUCTURED_DOC_MD_PARSER_H

#include <QByteArray>
#include <QString>
#include <QStringList>

#include "lc_structured_doc_descriptor.h"

enum class LC_StructuredDocKind {
    Page,
    Group
};

struct LC_StructuredDocParseResult {
    LC_StructuredDocKind m_kind{LC_StructuredDocKind::Page};
    LC_StructuredDocDescriptor m_page;
    LC_StructuredDocGroup m_group;

    bool isPage() const { return m_kind == LC_StructuredDocKind::Page; }
    bool isGroup() const { return m_kind == LC_StructuredDocKind::Group; }
};

class LC_StructuredDocMdParser {
public:
    static bool parse(const QByteArray& markdownUtf8, LC_StructuredDocParseResult& result,
                      QStringList* errors = nullptr, bool allowPartial = false,
                      const QString& expectedId = QString());
    static bool parse(const QString& markdown, LC_StructuredDocParseResult& result,
                      QStringList* errors = nullptr, bool allowPartial = false,
                      const QString& expectedId = QString());
    static bool parseFile(const QString& filePath, LC_StructuredDocParseResult& result,
                          QStringList* errors = nullptr, bool allowPartial = false,
                          const QString& expectedId = QString());

    static bool parsePage(const QByteArray& markdownUtf8, LC_StructuredDocDescriptor& descriptor,
                          QStringList* errors = nullptr, bool allowPartial = false,
                          const QString& expectedId = QString());
    static bool parsePage(const QString& markdown, LC_StructuredDocDescriptor& descriptor,
                          QStringList* errors = nullptr, bool allowPartial = false,
                          const QString& expectedId = QString());
    static bool parsePageFile(const QString& filePath, LC_StructuredDocDescriptor& descriptor,
                              QStringList* errors = nullptr, bool allowPartial = false,
                              const QString& expectedId = QString());

    static bool parseGroup(const QByteArray& markdownUtf8, LC_StructuredDocGroup& group,
                           QStringList* errors = nullptr, bool allowPartial = false,
                           const QString& expectedId = QString());
    static bool parseGroup(const QString& markdown, LC_StructuredDocGroup& group,
                           QStringList* errors = nullptr, bool allowPartial = false,
                           const QString& expectedId = QString());
    static bool parseGroupFile(const QString& filePath, LC_StructuredDocGroup& group,
                               QStringList* errors = nullptr, bool allowPartial = false,
                               const QString& expectedId = QString());
};

#endif
