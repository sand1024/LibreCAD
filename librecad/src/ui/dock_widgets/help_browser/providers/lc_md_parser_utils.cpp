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

#include "lc_md_parser_utils.h"

#include <utility>

#ifndef MD4C_USE_UTF8
#error "MD4C_USE_UTF8 must be defined when compiling lc_md_parser_utils.cpp"
#endif

void LC_MdTextAccumulator::clear() {
    m_segments.clear();
    m_pendingText.clear();
}

bool LC_MdTextAccumulator::isEmpty() const {
    return m_segments.isEmpty() && m_pendingText.isEmpty();
}

void LC_MdTextAccumulator::appendLiteralRaw(const QString& text) {
    if (text.isEmpty()) {
        return;
    }
    if (!m_segments.isEmpty() && !m_segments.last().m_isPlaceholder) {
        m_segments.last().m_literal.append(text);
    }
    else {
        LC_MdTextSegment seg;
        seg.m_isPlaceholder = false;
        seg.m_literal = text;
        m_segments.append(std::move(seg));
    }
}

void LC_MdTextAccumulator::appendPendingText(const QString& text) {
    if (!text.isEmpty()) {
        m_pendingText.append(text);
    }
}

void LC_MdTextAccumulator::appendPlaceholder(const LC_CompoundStringPlaceholder& placeholder) {
    LC_MdTextSegment seg;
    seg.m_isPlaceholder = true;
    seg.m_placeholder = placeholder;
    m_segments.append(std::move(seg));
}

void LC_MdTextAccumulator::mergeWithSeparator(const LC_MdTextAccumulator& other, const QString& separator) {
    if (other.isEmpty()) {
        return;
    }
    if (!isEmpty() && !separator.isEmpty()) {
        appendLiteralRaw(separator);
    }
    for (const LC_MdTextSegment& seg : other.m_segments) {
        if (seg.m_isPlaceholder) {
            appendPlaceholder(seg.m_placeholder);
        }
        else {
            appendLiteralRaw(seg.m_literal);
        }
    }
}

void LC_MdTextAccumulator::flushPendingText(QStringList& errors) {
    if (m_pendingText.isEmpty()) {
        return;
    }
    const QString text = m_pendingText;
    m_pendingText.clear();

    qsizetype pos = 0;
    const qsizetype size = text.size();
    while (pos < size) {
        const qsizetype open = text.indexOf(QStringLiteral("[["), pos);
        if (open < 0) {
            LC_MdParserUtils::appendCheckedLiteral(*this, text.mid(pos), errors);
            break;
        }
        if (open > pos) {
            LC_MdParserUtils::appendCheckedLiteral(*this, text.mid(pos, open - pos), errors);
        }
        const qsizetype close = text.indexOf(QStringLiteral("]]"), open + 2);
        if (close < 0) {
            errors.append(QStringLiteral("Unclosed '[[' placeholder token"));
            LC_MdParserUtils::appendCheckedLiteral(*this, text.mid(open), errors);
            break;
        }
        const QString inside = text.mid(open + 2, close - (open + 2));
        if (inside.contains(QStringLiteral("[["))) {
            errors.append(QStringLiteral("Nested '[[' inside placeholder '[[%1]]'").arg(inside));
            pos = close + 2;
            continue;
        }
        const qsizetype colon = inside.indexOf(QLatin1Char(':'));
        if (colon < 0) {
            errors.append(QStringLiteral("Malformed placeholder '[[%1]]': expected '[[type:value]]'").arg(inside));
            pos = close + 2;
            continue;
        }
        const QString typeKey = inside.left(colon).trimmed();
        const QString value = inside.mid(colon + 1).trimmed();
        if (value.isEmpty()) {
            errors.append(QStringLiteral("Placeholder '[[%1]]' has an empty value").arg(inside));
            pos = close + 2;
            continue;
        }

        LC_CompoundStringPlaceholder ph;
        if (LC_MdParserUtils::parseBracketLink(typeKey, value, inside, ph, errors)) {
            if (ph.isLink()) {
                appendPlaceholder(ph);
            }
            pos = close + 2;
            continue;
        }

        LC_CompoundStringPlaceholderType phType = LC_CompoundStringPlaceholderType::Command;
        if (!LC_MdParserUtils::mapPlaceholderType(typeKey, phType)) {
            errors.append(QStringLiteral("Unknown placeholder type '%1' in '[[%2]]'").arg(typeKey, inside));
            pos = close + 2;
            continue;
        }

        ph.type = phType;
        ph.text = value;
        appendPlaceholder(ph);
        pos = close + 2;
    }
}

bool LC_MdTextAccumulator::hasPlaceholders() const {
    for (const LC_MdTextSegment& seg : m_segments) {
        if (seg.m_isPlaceholder) {
            return true;
        }
    }
    return false;
}

QString LC_MdTextAccumulator::plainText() const {
    QString out;
    for (const LC_MdTextSegment& seg : m_segments) {
        if (seg.m_isPlaceholder) {
            out.append(seg.m_placeholder.text);
        }
        else {
            out.append(seg.m_literal);
        }
    }
    return out;
}

LC_CompoundString LC_MdTextAccumulator::buildCompoundString(QStringList& errors, bool trimEnds) const {
    QList<LC_MdTextSegment> normalized = m_segments;
    if (trimEnds && !normalized.isEmpty()) {
        if (!normalized.first().m_isPlaceholder) {
            qsizetype start = 0;
            const QString& first = normalized.first().m_literal;
            while (start < first.size() && first.at(start).isSpace()) {
                ++start;
            }
            if (start > 0) {
                normalized.first().m_literal = first.mid(start);
            }
            if (normalized.first().m_literal.isEmpty()) {
                normalized.removeFirst();
            }
        }
        if (!normalized.isEmpty() && !normalized.last().m_isPlaceholder) {
            qsizetype end = normalized.last().m_literal.size();
            const QString& last = normalized.last().m_literal;
            while (end > 0 && last.at(end - 1).isSpace()) {
                --end;
            }
            if (end < last.size()) {
                normalized.last().m_literal = last.left(end);
            }
            if (normalized.last().m_literal.isEmpty()) {
                normalized.removeLast();
            }
        }
    }

    QString format;
    QList<LC_CompoundStringPlaceholder> placeholders;
    int nextIndex = 1;

    for (const LC_MdTextSegment& seg : normalized) {
        if (!seg.m_isPlaceholder) {
            format.append(seg.m_literal);
            continue;
        }
        if (nextIndex > 99) {
            errors.append(QStringLiteral("Too many placeholders in a single text (maximum is 99)"));
            break;
        }
        if (format.endsWith(QLatin1Char('%'))) {
            errors.append(QStringLiteral("A literal '%' immediately before placeholder '[[...]]' produces an invalid '%%N' sequence"));
        }
        format.append(QLatin1Char('%'));
        format.append(QString::number(nextIndex));
        placeholders.append(seg.m_placeholder);
        ++nextIndex;
    }

    return LC_CompoundString(format, std::move(placeholders));
}

void LC_MdActiveLink::reset() {
    m_active = false;
    m_kind = LC_StringLinkKind::None;
    m_targetId.clear();
    m_targetAnchor.clear();
    m_label.clear();
    m_rawHref.clear();
}

void LC_MdLeadingBoldState::reset(Mode mode) {
    m_mode = mode;
    m_active = true;
    m_atLeadingPosition = true;
    m_capturing = false;
    m_hasPrefix = false;
    m_awaitingSeparator = false;
    m_hadInvalidMarkup = false;
    m_label.clear();
}

void LC_MdLeadingBoldState::disable() {
    m_active = false;
    m_atLeadingPosition = false;
    m_capturing = false;
    m_awaitingSeparator = false;
}

bool LC_MdLeadingBoldState::matchesSeparator(QChar c) const {
    if (m_mode == Mode::ColonOnly) {
        return LC_MdParserUtils::isColonSeparator(c);
    }
    return LC_MdParserUtils::isStepSeparator(c);
}

bool LC_MdLeadingBoldState::onEnterStrong(int codeSpanDepth, bool linkActive) {
    if (m_active && m_atLeadingPosition && codeSpanDepth == 0 && !linkActive) {
        m_capturing = true;
        m_atLeadingPosition = false;
        return true;
    }
    return false;
}

void LC_MdLeadingBoldState::onEnterNonStrongSpan(QStringList& errors, const QString& invalidMarkupMessage) {
    if (m_capturing) {
        m_hadInvalidMarkup = true;
        if (m_mode == Mode::StepSeparator && !invalidMarkupMessage.isEmpty()) {
            errors.append(invalidMarkupMessage);
        }
        return;
    }
    if (m_active && m_atLeadingPosition) {
        m_atLeadingPosition = false;
    }
}

void LC_MdLeadingBoldState::onLeaveStrong() {
    if (!m_capturing) {
        return;
    }
    m_capturing = false;
    m_label = m_label.trimmed();
    if (!m_label.isEmpty() && matchesSeparator(m_label.back())) {
        m_label.chop(1);
        m_label = m_label.trimmed();
        m_hasPrefix = true;
        m_awaitingSeparator = false;
    }
    else {
        if (m_mode == Mode::StepSeparator) {
            m_hasPrefix = true;
        }
        m_awaitingSeparator = true;
    }
}

bool LC_MdLeadingBoldState::processText(QString& inOutChunk, QStringList& errors,
                                        const QString& placeholderErrorMessage,
                                        bool& outPrefixJustCompleted) {
    outPrefixJustCompleted = false;
    if (!m_active) {
        return false;
    }

    if (m_capturing) {
        if (inOutChunk.contains(QStringLiteral("[["))) {
            m_hadInvalidMarkup = true;
            if (m_mode == Mode::StepSeparator && !placeholderErrorMessage.isEmpty()) {
                errors.append(placeholderErrorMessage);
            }
        }
        m_label.append(inOutChunk);
        return true;
    }

    if (m_atLeadingPosition) {
        if (!inOutChunk.trimmed().isEmpty()) {
            m_atLeadingPosition = false;
        }
    }

    if (m_awaitingSeparator) {
        if (!inOutChunk.trimmed().isEmpty()) {
            m_awaitingSeparator = false;
            qsizetype i = 0;
            while (i < inOutChunk.size() && inOutChunk.at(i).isSpace()) {
                ++i;
            }
            if (i < inOutChunk.size() && matchesSeparator(inOutChunk.at(i))) {
                inOutChunk = inOutChunk.mid(i + 1);
                m_hasPrefix = true;
                outPrefixJustCompleted = true;
            }
        }
    }

    return false;
}

bool LC_MdParserUtils::isStepSeparator(QChar c) {
    return c == QLatin1Char(':')
        || c == QChar(0xFF1A)
        || c == QLatin1Char('-')
        || c == QChar(0x2013)
        || c == QChar(0x2014);
}

bool LC_MdParserUtils::isColonSeparator(QChar c) {
    return c == QLatin1Char(':') || c == QChar(0xFF1A);
}

QString LC_MdParserUtils::stripMatchingQuotes(const QString& value) {
    if (value.size() >= 2) {
        const QChar first = value.front();
        const QChar last = value.back();
        if ((first == QLatin1Char('"') && last == QLatin1Char('"'))
            || (first == QLatin1Char('\'') && last == QLatin1Char('\''))) {
            return value.mid(1, value.size() - 2);
        }
    }
    return value;
}

QString LC_MdParserUtils::decodeEntity(const QString& raw) {
    if (raw == QStringLiteral("&amp;")) {
        return QStringLiteral("&");
    }
    if (raw == QStringLiteral("&lt;")) {
        return QStringLiteral("<");
    }
    if (raw == QStringLiteral("&gt;")) {
        return QStringLiteral(">");
    }
    if (raw == QStringLiteral("&quot;")) {
        return QStringLiteral("\"");
    }
    if (raw == QStringLiteral("&apos;") || raw == QStringLiteral("&#39;")) {
        return QStringLiteral("'");
    }
    if (raw == QStringLiteral("&nbsp;")) {
        return QStringLiteral(" ");
    }
    if (raw.startsWith(QStringLiteral("&#x"), Qt::CaseInsensitive) && raw.endsWith(QLatin1Char(';'))) {
        bool ok = false;
        const uint code = raw.mid(3, raw.size() - 4).toUInt(&ok, 16);
        if (ok && code > 0 && code <= 0x10FFFFu) {
            return QString::fromUcs4(&code, 1);
        }
    }
    if (raw.startsWith(QStringLiteral("&#")) && raw.endsWith(QLatin1Char(';'))) {
        bool ok = false;
        const uint code = raw.mid(2, raw.size() - 3).toUInt(&ok, 10);
        if (ok && code > 0 && code <= 0x10FFFFu) {
            return QString::fromUcs4(&code, 1);
        }
    }
    return raw;
}

QString LC_MdParserUtils::mdTextToQString(MD_TEXTTYPE type, const MD_CHAR* text, MD_SIZE size) {
    switch (type) {
        case MD_TEXT_NORMAL:
        case MD_TEXT_CODE:
        case MD_TEXT_HTML:
        case MD_TEXT_LATEXMATH:
            return QString::fromUtf8(text, static_cast<int>(size));
        case MD_TEXT_ENTITY:
            return decodeEntity(QString::fromUtf8(text, static_cast<int>(size)));
        case MD_TEXT_SOFTBR:
            return QStringLiteral(" ");
        case MD_TEXT_BR:
            return QStringLiteral("\n");
        case MD_TEXT_NULLCHAR:
            return QString(QChar(0xFFFD));
    }
    return QString();
}

bool LC_MdParserUtils::mapPlaceholderType(const QString& key, LC_CompoundStringPlaceholderType& outType) {
    if (key == QStringLiteral("key")) {
        outType = LC_CompoundStringPlaceholderType::Key;
        return true;
    }
    if (key == QStringLiteral("do")) {
        outType = LC_CompoundStringPlaceholderType::Action;
        return true;
    }
    if (key == QStringLiteral("prompt")) {
        outType = LC_CompoundStringPlaceholderType::Prompt;
        return true;
    }
    if (key == QStringLiteral("command") || key == QStringLiteral("cmd")) {
        outType = LC_CompoundStringPlaceholderType::Command;
        return true;
    }
    if (key == QStringLiteral("ui")) {
        outType = LC_CompoundStringPlaceholderType::UiElement;
        return true;
    }
    if (key == QStringLiteral("option")) {
        outType = LC_CompoundStringPlaceholderType::Option;
        return true;
    }
    if (key == QStringLiteral("choice")) {
        outType = LC_CompoundStringPlaceholderType::Choice;
        return true;
    }
    return false;
}

bool LC_MdParserUtils::mapLinkKind(const QString& key, LC_StringLinkKind& outKind) {
    if (key == QStringLiteral("action")) {
        outKind = LC_StringLinkKind::Action;
        return true;
    }
    if (key == QStringLiteral("group")) {
        outKind = LC_StringLinkKind::Group;
        return true;
    }
    if (key == QStringLiteral("page")) {
        outKind = LC_StringLinkKind::Page;
        return true;
    }
    if (key == QStringLiteral("anchor")) {
        outKind = LC_StringLinkKind::Anchor;
        return true;
    }
    return false;
}

void LC_MdParserUtils::checkLiteralPercentTokens(const QString& text, QStringList& errors) {
    const qsizetype size = text.size();
    for (qsizetype i = 0; i < size; ++i) {
        if (text.at(i) != QLatin1Char('%')) {
            continue;
        }
        if (i + 1 < size) {
            const QChar next = text.at(i + 1);
            if (next == QLatin1Char('%')) {
                errors.append(QStringLiteral("Unexpected '%%' in prose; write a single '%'"));
                ++i;
                continue;
            }
            if (next >= QLatin1Char('0') && next <= QLatin1Char('9')) {
                errors.append(QStringLiteral("Unescaped '%' followed by digit '%1' in prose conflicts with placeholder tokens").arg(next));
                continue;
            }
        }
    }
}

void LC_MdParserUtils::appendCheckedLiteral(LC_MdTextAccumulator& target, const QString& text, QStringList& errors) {
    checkLiteralPercentTokens(text, errors);
    target.appendLiteralRaw(text);
}

bool LC_MdParserUtils::parseLinkTargetSpec(LC_StringLinkKind kind, const QString& rawTarget, const QString& context,
                                           QString& outId, QString& outAnchor, QStringList& errors) {
    outId.clear();
    outAnchor.clear();

    if (kind == LC_StringLinkKind::Anchor) {
        QString anchor = rawTarget.trimmed();
        if (anchor.startsWith(QLatin1Char('#'))) {
            anchor = anchor.mid(1).trimmed();
        }
        if (anchor.isEmpty()) {
            errors.append(QStringLiteral("Anchor link '%1' has an empty target").arg(context));
            return false;
        }
        outAnchor = anchor;
        return true;
    }

    const qsizetype hash = rawTarget.indexOf(QLatin1Char('#'));
    if (hash >= 0) {
        outId = rawTarget.left(hash).trimmed();
        outAnchor = rawTarget.mid(hash + 1).trimmed();
        if (outAnchor.isEmpty()) {
            errors.append(QStringLiteral("Link '%1' has an empty anchor after '#'").arg(context));
            return false;
        }
    }
    else {
        outId = rawTarget.trimmed();
    }

    if (outId.isEmpty()) {
        errors.append(QStringLiteral("Link '%1' has an empty target id").arg(context));
        return false;
    }
    return true;
}

bool LC_MdParserUtils::parseLinkHref(const QString& href, LC_StringLinkKind& outKind,
                                     QString& outId, QString& outAnchor, QStringList& errors) {
    outKind = LC_StringLinkKind::None;
    outId.clear();
    outAnchor.clear();

    if (href.startsWith(QLatin1Char('#'))) {
        outKind = LC_StringLinkKind::Anchor;
        return parseLinkTargetSpec(outKind, href, href, outId, outAnchor, errors);
    }

    const qsizetype colon = href.indexOf(QLatin1Char(':'));
    if (colon < 0) {
        errors.append(QStringLiteral("Unsupported link target '%1'; expected action:, group:, page:, or #anchor").arg(href));
        return false;
    }

    const QString scheme = href.left(colon).trimmed();
    if (!mapLinkKind(scheme, outKind) || outKind == LC_StringLinkKind::Anchor) {
        outKind = LC_StringLinkKind::None;
        errors.append(QStringLiteral("Unsupported link scheme '%1' in '%2'").arg(scheme, href));
        return false;
    }
    return parseLinkTargetSpec(outKind, href.mid(colon + 1), href, outId, outAnchor, errors);
}

bool LC_MdParserUtils::parseBracketLink(const QString& typeKey, const QString& rawValue, const QString& inside,
                                        LC_CompoundStringPlaceholder& outPlaceholder, QStringList& errors) {
    LC_StringLinkKind linkKind = LC_StringLinkKind::None;
    if (!mapLinkKind(typeKey, linkKind)) {
        return false;
    }

    QString targetSpec = rawValue;
    QString label;
    const qsizetype pipe = rawValue.indexOf(QLatin1Char('|'));
    if (pipe >= 0) {
        targetSpec = rawValue.left(pipe).trimmed();
        label = rawValue.mid(pipe + 1).trimmed();
        if (label.isEmpty()) {
            errors.append(QStringLiteral("Link placeholder '[[%1]]' has an empty label after '|'").arg(inside));
            return true;
        }
    }

    QString targetId;
    QString targetAnchor;
    if (!parseLinkTargetSpec(linkKind, targetSpec, inside, targetId, targetAnchor, errors)) {
        return true;
    }

    outPlaceholder = LC_CompoundStringPlaceholder{};
    outPlaceholder.type = LC_CompoundStringPlaceholderType::UiElement;
    outPlaceholder.text = label;
    outPlaceholder.linkKind = linkKind;
    outPlaceholder.targetId = targetId;
    outPlaceholder.targetAnchor = targetAnchor;
    return true;
}

bool LC_MdParserUtils::beginLinkSpan(const MD_SPAN_A_DETAIL* detail, LC_MdActiveLink& outLink, QStringList& errors) {
    if (detail == nullptr) {
        return false;
    }
    outLink.reset();
    outLink.m_active = true;
    outLink.m_rawHref = QString::fromUtf8(detail->href.text, static_cast<int>(detail->href.size)).trimmed();
    parseLinkHref(outLink.m_rawHref, outLink.m_kind, outLink.m_targetId, outLink.m_targetAnchor, errors);
    return true;
}

bool LC_MdParserUtils::buildLinkPlaceholder(const LC_MdActiveLink& link,
                                            LC_CompoundStringPlaceholder& outPlaceholder,
                                            QStringList& errors) {
    const QString label = link.m_label.trimmed();
    if (label.isEmpty()) {
        errors.append(QStringLiteral("Link placeholder has an empty label"));
        return false;
    }
    if (link.m_kind == LC_StringLinkKind::None) {
        return false;
    }
    outPlaceholder = LC_CompoundStringPlaceholder{};
    outPlaceholder.type = LC_CompoundStringPlaceholderType::UiElement;
    outPlaceholder.text = label;
    outPlaceholder.linkKind = link.m_kind;
    outPlaceholder.targetId = link.m_targetId;
    outPlaceholder.targetAnchor = link.m_targetAnchor;
    return true;
}

QByteArray LC_MdParserUtils::normalizeUtf8Markdown(const QByteArray& utf8) {
    QByteArray normalized = utf8;
    if (normalized.startsWith("\xEF\xBB\xBF")) {
        normalized.remove(0, 3);
    }
    normalized.replace("\r\n", "\n");
    return normalized;
}

bool LC_MdParserUtils::extractFrontmatterLines(const QByteArray& utf8, QList<QByteArray>& outFrontmatterLines,
                                               QByteArray& outBody, QStringList& errors) {
    outFrontmatterLines.clear();
    outBody.clear();

    const QByteArray normalized = normalizeUtf8Markdown(utf8);
    const QList<QByteArray> lines = normalized.split('\n');
    if (lines.isEmpty() || lines.at(0).trimmed() != "---") {
        errors.append(QStringLiteral("Document must start with YAML frontmatter '---'"));
        return false;
    }

    qsizetype closingLine = -1;
    for (qsizetype i = 1; i < lines.size(); ++i) {
        if (lines.at(i).trimmed() == "---") {
            closingLine = i;
            break;
        }
        outFrontmatterLines.append(lines.at(i));
    }

    if (closingLine < 0) {
        outFrontmatterLines.clear();
        errors.append(QStringLiteral("Unterminated YAML frontmatter (missing closing '---')"));
        return false;
    }

    for (qsizetype i = closingLine + 1; i < lines.size(); ++i) {
        if (i > closingLine + 1) {
            outBody.append('\n');
        }
        outBody.append(lines.at(i));
    }
    return true;
}
