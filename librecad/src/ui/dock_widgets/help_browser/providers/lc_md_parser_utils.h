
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

#ifndef LC_MD_PARSER_UTILS_H
#define LC_MD_PARSER_UTILS_H

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

#include "lc_msg_text.h"
#include "md4c.h"

struct LC_MdTextSegment {
    bool m_isPlaceholder{false};
    QString m_literal;
    LC_CompoundStringPlaceholder m_placeholder;
};

class LC_MdTextAccumulator {
public:
    void clear();
    bool isEmpty() const;

    void appendLiteralRaw(const QString& text);
    void appendPendingText(const QString& text);
    void appendPlaceholder(const LC_CompoundStringPlaceholder& placeholder);
    void mergeWithSeparator(const LC_MdTextAccumulator& other, const QString& separator);
    void flushPendingText(QStringList& errors);

    bool hasPlaceholders() const;
    bool hasPendingText() const { return !m_pendingText.isEmpty(); }
    const QString& pendingText() const { return m_pendingText; }
    const QList<LC_MdTextSegment>& segments() const { return m_segments; }

    QString plainText() const;
    LC_CompoundString buildCompoundString(QStringList& errors, bool trimEnds = true) const;

private:
    QList<LC_MdTextSegment> m_segments;
    QString m_pendingText;
};

struct LC_MdActiveLink {
    bool m_active{false};
    LC_StringLinkKind m_kind{LC_StringLinkKind::None};
    QString m_targetId;
    QString m_targetAnchor;
    QString m_label;
    QString m_rawHref;

    void reset();
};

class LC_MdLeadingBoldState {
public:
    enum class Mode {
        StepSeparator,
        ColonOnly
    };

    void reset(Mode mode = Mode::StepSeparator);
    void disable();

    bool isActive() const { return m_active; }
    bool isAtLeadingPosition() const { return m_active && m_atLeadingPosition; }
    bool isCapturing() const { return m_active && m_capturing; }
    bool hasPrefix() const { return m_hasPrefix; }
    bool hadInvalidMarkup() const { return m_hadInvalidMarkup; }
    const QString& label() const { return m_label; }

    bool onEnterStrong(int codeSpanDepth, bool linkActive);
    void onEnterNonStrongSpan(QStringList& errors, const QString& invalidMarkupMessage);
    void onLeaveStrong();
    bool processText(QString& inOutChunk, QStringList& errors, const QString& placeholderErrorMessage,
                     bool& outPrefixJustCompleted);

private:
    bool matchesSeparator(QChar c) const;

    Mode m_mode{Mode::StepSeparator};
    bool m_active{false};
    bool m_atLeadingPosition{false};
    bool m_capturing{false};
    bool m_hasPrefix{false};
    bool m_awaitingSeparator{false};
    bool m_hadInvalidMarkup{false};
    QString m_label;
};

class LC_MdParserUtils {
public:
    static bool isStepSeparator(QChar c);
    static bool isColonSeparator(QChar c);
    static QString stripMatchingQuotes(const QString& value);
    static QString decodeEntity(const QString& raw);
    static QString mdTextToQString(MD_TEXTTYPE type, const MD_CHAR* text, MD_SIZE size);

    static bool mapPlaceholderType(const QString& key, LC_CompoundStringPlaceholderType& outType);
    static bool mapLinkKind(const QString& key, LC_StringLinkKind& outKind);

    static void checkLiteralPercentTokens(const QString& text, QStringList& errors);
    static void appendCheckedLiteral(LC_MdTextAccumulator& target, const QString& text, QStringList& errors);

    static bool parseLinkTargetSpec(LC_StringLinkKind kind, const QString& rawTarget, const QString& context,
                                    QString& outId, QString& outAnchor, QStringList& errors);
    static bool parseLinkHref(const QString& href, LC_StringLinkKind& outKind,
                              QString& outId, QString& outAnchor, QStringList& errors);
    static bool parseBracketLink(const QString& typeKey, const QString& rawValue, const QString& inside,
                                 LC_CompoundStringPlaceholder& outPlaceholder, QStringList& errors);

    static bool beginLinkSpan(const MD_SPAN_A_DETAIL* detail, LC_MdActiveLink& outLink, QStringList& errors);
    static bool buildLinkPlaceholder(const LC_MdActiveLink& link, LC_CompoundStringPlaceholder& outPlaceholder,
                                     QStringList& errors);

    static QByteArray normalizeUtf8Markdown(const QByteArray& utf8);
    static bool extractFrontmatterLines(const QByteArray& utf8, QList<QByteArray>& outFrontmatterLines,
                                        QByteArray& outBody, QStringList& errors);
};

#endif
