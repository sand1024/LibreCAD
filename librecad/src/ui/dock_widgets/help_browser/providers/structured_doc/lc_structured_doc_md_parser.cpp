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

#include "lc_structured_doc_md_parser.h"

#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <utility>

#include "lc_md_parser_utils.h"
#include "md4c.h"
#include "rs_debug.h"

#ifndef MD4C_USE_UTF8
#error "MD4C_USE_UTF8 must be defined when compiling lc_structured_doc_md_parser.cpp"
#endif

namespace {

struct LC_FrontmatterData {
    LC_StructuredDocKind m_kind{LC_StructuredDocKind::Page};
    QString m_id;
    QString m_parent;
    QString m_iconPath;
    int m_weight{100};
};

struct LC_BodyChunk {
    enum class Kind {
        Markdown,
        Media,
        IconLinks
    };

    Kind m_kind{Kind::Markdown};
    QString m_attrSpec;
    QByteArray m_utf8;
};

struct LC_UlItemDraft {
    bool m_hasKeyPrefix{false};
    bool m_hadInvalidKeyMarkup{false};
    bool m_hasPlaceholders{false};
    QString m_keyLabel;
    QString m_plainText;
    LC_CompoundString m_kvValue;
    LC_CompoundString m_bulletText;
};

struct LC_TableDraft {
    QList<LC_StructuredDocBlock::TableColumn> m_columns;
    QList<QList<LC_CompoundString>> m_rows;
    QList<QStringList> m_rowCellIcons;
};

enum class LC_FigAttrState {
    None,
    CheckStart,
    ReadingBrace,
    Done
};

struct LC_FigureDraft {
    bool m_seenImage{false};
    bool m_capturingAlt{false};
    QString m_path;
    QString m_alt;
    QString m_title;
    int m_maxWidthPx{0};
    LC_FigAttrState m_attrState{LC_FigAttrState::None};
    QString m_attrBuffer;

    void reset() {
        m_seenImage = false;
        m_capturingAlt = false;
        m_path.clear();
        m_alt.clear();
        m_title.clear();
        m_maxWidthPx = 0;
        m_attrState = LC_FigAttrState::None;
        m_attrBuffer.clear();
    }
};

struct LC_NoticeDraft {
    bool m_active{false};
    LC_StructuredDocBlock::NoticeKind m_kind{LC_StructuredDocBlock::NoticeKind::Generic};
    bool m_checkedTag{false};
    LC_MdTextAccumulator m_text;

    void reset() {
        m_active = false;
        m_kind = LC_StructuredDocBlock::NoticeKind::Generic;
        m_checkedTag = false;
        m_text.clear();
    }
};

void appendUniqueKeyword(const QString& rawItem, QStringList& outKeywords, QSet<QString>& seenKeywords) {
    const QString item = rawItem.trimmed();
    if (item.isEmpty() || seenKeywords.contains(item)) {
        return;
    }
    seenKeywords.insert(item);
    outKeywords.append(item);
}

bool isDisallowedLocalizableFrontmatterKey(const QString& key) {
    return key == QStringLiteral("title")
        || key == QStringLiteral("subtitle")
        || key == QStringLiteral("summary")
        || key == QStringLiteral("description")
        || key == QStringLiteral("keywords")
        || key == QStringLiteral("home_meta");
}

bool parseFrontmatter(const QByteArray& utf8, LC_FrontmatterData& outData,
                      QByteArray& outBody, QStringList& errors) {
    outData = LC_FrontmatterData{};
    QList<QByteArray> fmLines;
    if (!LC_MdParserUtils::extractFrontmatterLines(utf8, fmLines, outBody, errors)) {
        return false;
    }

    QSet<QString> seenKeys;

    for (qsizetype i = 0; i < fmLines.size(); ++i) {
        const QString line = QString::fromUtf8(fmLines.at(i)).trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }

        const qsizetype colon = line.indexOf(QLatin1Char(':'));
        if (colon < 0) {
            errors.append(QStringLiteral("Invalid YAML frontmatter line %1: '%2'").arg(i + 2).arg(line));
            continue;
        }

        const QString key = line.left(colon).trimmed();
        const QString rawValue = line.mid(colon + 1).trimmed();

        if (seenKeys.contains(key)) {
            errors.append(QStringLiteral("Duplicate '%1' key in YAML frontmatter").arg(key));
            continue;
        }
        seenKeys.insert(key);

        if (key == QStringLiteral("kind")) {
            const QString kindStr = LC_MdParserUtils::stripMatchingQuotes(rawValue).trimmed().toLower();
            if (kindStr == QStringLiteral("page")) {
                outData.m_kind = LC_StructuredDocKind::Page;
            }
            else if (kindStr == QStringLiteral("group")) {
                outData.m_kind = LC_StructuredDocKind::Group;
            }
            else {
                errors.append(QStringLiteral("Invalid frontmatter 'kind' value '%1'; expected 'page' or 'group'").arg(rawValue));
            }
        }
        else if (key == QStringLiteral("id")) {
            outData.m_id = LC_MdParserUtils::stripMatchingQuotes(rawValue).trimmed();
        }
        else if (key == QStringLiteral("parent")) {
            outData.m_parent = LC_MdParserUtils::stripMatchingQuotes(rawValue).trimmed();
        }
        else if (key == QStringLiteral("icon")) {
            outData.m_iconPath = LC_MdParserUtils::stripMatchingQuotes(rawValue).trimmed();
        }
        else if (key == QStringLiteral("weight")) {
            bool ok = false;
            const int weight = LC_MdParserUtils::stripMatchingQuotes(rawValue).trimmed().toInt(&ok, 10);
            if (!ok || weight < 0) {
                errors.append(QStringLiteral("Invalid frontmatter 'weight' value '%1'; expected non-negative integer").arg(rawValue));
            }
            else {
                outData.m_weight = weight;
            }
        }
        else if (isDisallowedLocalizableFrontmatterKey(key)) {
            errors.append(QStringLiteral("Frontmatter key '%1' is disallowed; localizable fields must be placed in the Markdown body").arg(key));
        }
        else {
            errors.append(QStringLiteral("Unknown YAML frontmatter key '%1'").arg(key));
        }
    }

    if (outData.m_id.isEmpty()) {
        errors.append(QStringLiteral("YAML frontmatter is missing required 'id'"));
    }

    return errors.isEmpty();
}

bool detectCodeFenceStart(const QString& trimmedLeft, QChar& outChar, int& outLen) {
    if (trimmedLeft.size() < 3) {
        return false;
    }
    const QChar c = trimmedLeft.at(0);
    if (c != QLatin1Char('`') && c != QLatin1Char('~')) {
        return false;
    }
    int len = 0;
    while (len < trimmedLeft.size() && trimmedLeft.at(len) == c) {
        ++len;
    }
    if (len < 3) {
        return false;
    }
    if (c == QLatin1Char('`') && trimmedLeft.mid(len).contains(QLatin1Char('`'))) {
        return false;
    }
    outChar = c;
    outLen = len;
    return true;
}

bool isCodeFenceEnd(const QString& trimmedLeft, QChar fenceChar, int fenceLen) {
    if (trimmedLeft.size() < fenceLen) {
        return false;
    }
    int len = 0;
    while (len < trimmedLeft.size() && trimmedLeft.at(len) == fenceChar) {
        ++len;
    }
    if (len < fenceLen) {
        return false;
    }
    return trimmedLeft.mid(len).trimmed().isEmpty();
}

QList<LC_BodyChunk> splitTopLevelChunks(const QByteArray& bodyUtf8, QStringList& errors) {
    QList<LC_BodyChunk> chunks;
    const QList<QByteArray> lines = bodyUtf8.split('\n');

    QByteArray currentLines;
    bool inContainer = false;
    LC_BodyChunk::Kind containerKind = LC_BodyChunk::Kind::Media;
    QString containerAttrs;

    bool inCodeFence = false;
    QChar fenceChar;
    int fenceLen = 0;

    auto flushMarkdown = [&]() {
        if (!currentLines.isEmpty()) {
            LC_BodyChunk chunk;
            chunk.m_kind = LC_BodyChunk::Kind::Markdown;
            chunk.m_utf8 = std::move(currentLines);
            currentLines.clear();
            chunks.append(std::move(chunk));
        }
    };

    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QByteArray& rawLine = lines.at(i);
        const QString lineStr = QString::fromUtf8(rawLine);
        const QString trimmed = lineStr.trimmed();

        QString trimmedUpTo3 = lineStr;
        int leadingSpaces = 0;
        while (leadingSpaces < 3 && leadingSpaces < trimmedUpTo3.size()
               && trimmedUpTo3.at(leadingSpaces) == QLatin1Char(' ')) {
            ++leadingSpaces;
        }
        trimmedUpTo3 = trimmedUpTo3.mid(leadingSpaces);

        if (inCodeFence) {
            if (isCodeFenceEnd(trimmedUpTo3, fenceChar, fenceLen)) {
                inCodeFence = false;
            }
            if (!currentLines.isEmpty()) {
                currentLines.append('\n');
            }
            currentLines.append(rawLine);
            continue;
        }

        if (detectCodeFenceStart(trimmedUpTo3, fenceChar, fenceLen)) {
            inCodeFence = true;
            if (!currentLines.isEmpty()) {
                currentLines.append('\n');
            }
            currentLines.append(rawLine);
            continue;
        }

        if (trimmed.startsWith(QStringLiteral(":::"))) {
            const QString rest = trimmed.mid(3).trimmed();
            if (inContainer) {
                if (!rest.isEmpty()) {
                    errors.append(QStringLiteral("Nested container fence ':::%1' inside an open container is not supported").arg(rest));
                    continue;
                }
                LC_BodyChunk chunk;
                chunk.m_kind = containerKind;
                chunk.m_attrSpec = containerAttrs;
                chunk.m_utf8 = std::move(currentLines);
                currentLines.clear();
                chunks.append(std::move(chunk));
                inContainer = false;
                containerAttrs.clear();
                continue;
            }

            if (rest.isEmpty()) {
                errors.append(QStringLiteral("Unexpected closing ':::' fence outside of a container"));
                continue;
            }

            flushMarkdown();
            if (rest == QStringLiteral("media") || rest.startsWith(QStringLiteral("media "))) {
                inContainer = true;
                containerKind = LC_BodyChunk::Kind::Media;
                containerAttrs = rest.mid(5).trimmed();
            }
            else if (rest == QStringLiteral("icon-links") || rest.startsWith(QStringLiteral("icon-links "))) {
                inContainer = true;
                containerKind = LC_BodyChunk::Kind::IconLinks;
                containerAttrs = rest.mid(10).trimmed();
            }
            else {
                errors.append(QStringLiteral("Unknown container fence ':::%1'").arg(rest));
                inContainer = true;
                containerKind = LC_BodyChunk::Kind::Media;
                containerAttrs.clear();
            }
            continue;
        }

        if (!currentLines.isEmpty()) {
            currentLines.append('\n');
        }
        currentLines.append(rawLine);
    }

    if (inContainer) {
        errors.append(QStringLiteral("Unterminated ':::' container fence (missing closing ':::')"));
    }
    else {
        flushMarkdown();
    }

    return chunks;
}

bool parseBracedAttrList(const QString& attrStr, QStringList& outTokens, QStringList& errors,
                         const QString& context) {
    outTokens.clear();
    const QString trimmed = attrStr.trimmed();
    if (trimmed.isEmpty()) {
        return true;
    }
    if (!trimmed.startsWith(QLatin1Char('{')) || !trimmed.endsWith(QLatin1Char('}'))) {
        errors.append(QStringLiteral("Invalid attribute syntax '%1' in %2; expected '{...}'").arg(trimmed, context));
        return false;
    }
    const QString inner = trimmed.mid(1, trimmed.size() - 2).trimmed();
    if (inner.isEmpty()) {
        errors.append(QStringLiteral("Empty attribute block '{}' in %1").arg(context));
        return false;
    }
    outTokens = inner.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    return true;
}

bool parsePercentToken(const QString& token, int& outPercent) {
    if (!token.endsWith(QLatin1Char('%'))) {
        return false;
    }
    bool ok = false;
    const int val = token.left(token.size() - 1).toInt(&ok, 10);
    if (!ok) {
        return false;
    }
    outPercent = val;
    return true;
}

bool parseHeadingTextAndAttrs(const QString& rawHeading, QString& outTitle, QString& outId,
                              bool& outSearchable, QSet<QString>& seenSectionIds, QStringList& errors) {
    outTitle.clear();
    outId.clear();
    outSearchable = false;

    const QString trimmed = rawHeading.trimmed();
    if (trimmed.endsWith(QLatin1Char('}'))) {
        const qsizetype openBrace = trimmed.lastIndexOf(QLatin1Char('{'));
        if (openBrace >= 0) {
            outTitle = trimmed.left(openBrace).trimmed();
            const QString attrBlock = trimmed.mid(openBrace).trimmed();
            QStringList tokens;
            if (parseBracedAttrList(attrBlock, tokens, errors, QStringLiteral("section heading"))) {
                for (const QString& token : tokens) {
                    if (token.startsWith(QLatin1Char('#'))) {
                        const QString id = token.mid(1).trimmed();
                        if (id.isEmpty()) {
                            errors.append(QStringLiteral("Empty section anchor '#' in heading '%1'").arg(trimmed));
                        }
                        else if (!outId.isEmpty()) {
                            errors.append(QStringLiteral("Multiple anchor ids in heading '%1'").arg(trimmed));
                        }
                        else if (seenSectionIds.contains(id)) {
                            errors.append(QStringLiteral("Duplicate section id '#%1'").arg(id));
                        }
                        else {
                            outId = id;
                            seenSectionIds.insert(id);
                        }
                    }
                    else if (token == QStringLiteral("+search") || token == QStringLiteral("searchable")) {
                        outSearchable = true;
                    }
                    else {
                        errors.append(QStringLiteral("Unknown section heading attribute '%1' in '%2'").arg(token, trimmed));
                    }
                }
            }
        }
        else {
            outTitle = trimmed;
        }
    }
    else {
        outTitle = trimmed;
    }

    if (outTitle.isEmpty()) {
        errors.append(QStringLiteral("Section heading title cannot be empty"));
        return false;
    }
    return true;
}

LC_StructuredDocBlock::TableColumn parseTableHeaderCell(const QString& rawHeader, QStringList& errors) {
    LC_StructuredDocBlock::TableColumn col;
    const QString trimmed = rawHeader.trimmed();

    if (trimmed.endsWith(QLatin1Char('}'))) {
        const qsizetype openBrace = trimmed.lastIndexOf(QLatin1Char('{'));
        if (openBrace >= 0) {
            col.m_title = trimmed.left(openBrace).trimmed();
            const QString attrBlock = trimmed.mid(openBrace).trimmed();
            QStringList tokens;
            if (parseBracedAttrList(attrBlock, tokens, errors, QStringLiteral("table column header"))) {
                for (const QString& token : tokens) {
                    int pct = 0;
                    if (token == QStringLiteral("+search") || token == QStringLiteral("primary")) {
                        col.m_searchableInPrimaryMode = true;
                    }
                    else if (token == QStringLiteral("+compact") || token == QStringLiteral("compact")) {
                        col.m_compactWidth = true;
                    }
                    else if (token == QStringLiteral("+wrap") || token == QStringLiteral("wrap")) {
                        col.m_allowWrap = true;
                    }
                    else if (parsePercentToken(token, pct)) {
                        if (pct < 1 || pct > 100) {
                            errors.append(QStringLiteral("Table column width '%1' must be between 1% and 100%").arg(token));
                        }
                        else {
                            col.m_widthPercent = pct;
                        }
                    }
                    else {
                        errors.append(QStringLiteral("Unknown table header attribute '%1' in '%2'").arg(token, trimmed));
                    }
                }
                if (col.m_compactWidth && col.m_allowWrap) {
                    errors.append(QStringLiteral("Table column header '%1' cannot combine '+compact' and '+wrap'").arg(trimmed));
                }
            }
        }
        else {
            col.m_title = trimmed;
        }
    }
    else {
        col.m_title = trimmed;
    }

    if (col.m_title.isEmpty()) {
        errors.append(QStringLiteral("Table column header title cannot be empty"));
    }
    return col;
}

int parseFigureWidthSpec(const QString& attrBlock, QStringList& errors) {
    const QString inner = attrBlock.mid(1, attrBlock.size() - 2).trimmed();
    if (!inner.startsWith(QStringLiteral("w="))) {
        errors.append(QStringLiteral("Invalid image attribute '%1'; expected '{w=<pixels>}'").arg(attrBlock));
        return 0;
    }
    bool ok = false;
    const int width = inner.mid(2).trimmed().toInt(&ok, 10);
    if (!ok || width <= 0) {
        errors.append(QStringLiteral("Invalid image width in '%1'; expected positive integer").arg(attrBlock));
        return 0;
    }
    return width;
}

bool parseNoticeTag(const QString& tagName, LC_StructuredDocBlock::NoticeKind& outKind) {
    if (tagName == QStringLiteral("NOTE")) {
        outKind = LC_StructuredDocBlock::NoticeKind::Note;
        return true;
    }
    if (tagName == QStringLiteral("TIP")) {
        outKind = LC_StructuredDocBlock::NoticeKind::Tip;
        return true;
    }
    if (tagName == QStringLiteral("IMPORTANT")) {
        outKind = LC_StructuredDocBlock::NoticeKind::Important;
        return true;
    }
    if (tagName == QStringLiteral("WARNING")) {
        outKind = LC_StructuredDocBlock::NoticeKind::Warning;
        return true;
    }
    return false;
}

void stripNoticeTagFromParagraph(LC_MdTextAccumulator& acc, LC_NoticeDraft& notice, QStringList& errors) {
    if (notice.m_checkedTag) {
        return;
    }
    notice.m_checkedTag = true;

    const QString plain = acc.plainText();
    const QString trimmed = plain.trimmed();
    if (!trimmed.startsWith(QStringLiteral("[!"))) {
        return;
    }
    const qsizetype closeBracket = trimmed.indexOf(QLatin1Char(']'));
    if (closeBracket < 0) {
        return;
    }

    const QString tagName = trimmed.mid(2, closeBracket - 2).trimmed();
    LC_StructuredDocBlock::NoticeKind kind = LC_StructuredDocBlock::NoticeKind::Generic;
    if (tagName == QStringLiteral("META")) {
        errors.append(QStringLiteral("Notice tag '[!META]' is only allowed in the lead area of 'kind: group'"));
    }
    else if (!parseNoticeTag(tagName, kind)) {
        errors.append(QStringLiteral("Unknown notice callout tag '[!%1]'").arg(tagName));
    }
    else {
        notice.m_kind = kind;
    }

    const QList<LC_MdTextSegment>& segs = acc.segments();
    if (segs.isEmpty() || segs.first().m_isPlaceholder) {
        return;
    }

    LC_MdTextAccumulator stripped;
    bool strippedFirst = false;
    for (const LC_MdTextSegment& seg : segs) {
        if (!strippedFirst && !seg.m_isPlaceholder) {
            strippedFirst = true;
            const qsizetype idx = seg.m_literal.indexOf(QLatin1Char(']'));
            if (idx >= 0) {
                QString tail = seg.m_literal.mid(idx + 1);
                qsizetype ws = 0;
                while (ws < tail.size() && tail.at(ws).isSpace()) {
                    ++ws;
                }
                tail = tail.mid(ws);
                stripped.appendLiteralRaw(tail);
                continue;
            }
        }
        if (seg.m_isPlaceholder) {
            stripped.appendPlaceholder(seg.m_placeholder);
        }
        else {
            stripped.appendLiteralRaw(seg.m_literal);
        }
    }
    acc = std::move(stripped);
}

class LC_StructuredParserState {
public:
    enum class Mode {
        Document,
        MediaContainer
    };

    explicit LC_StructuredParserState(Mode mode, QStringList& errors)
        : m_mode(mode)
        , m_errors(errors) {
    }

    void setDocKind(LC_StructuredDocKind kind) { m_docKind = kind; }
    void setExpectedSectionActive(bool active) { m_hasActiveSection = active; }

    const QString& docTitle() const { return m_docTitle; }
    const QString& docSubtitle() const { return m_docSubtitle; }
    QString leadSummaryText() const { return m_leadParagraphs.join(QStringLiteral("\n\n")); }
    const QStringList& leadKeywords() const { return m_leadKeywords; }
    const QString& leadHomeMeta() const { return m_leadHomeMeta; }
    const QList<LC_StructuredDocSection>& sections() const { return m_sections; }
    const QList<LC_StructuredDocBlock>& mediaBlocks() const { return m_mediaBlocks; }

    bool hasActiveSection() const { return m_hasActiveSection; }

    void flushPendingParagraphsBlock() {
        if (m_pendingParagraphs.isEmpty()) {
            return;
        }
        LC_StructuredDocBlock block(LC_StructuredDocBlock::Kind::Paragraphs);
        block.setParagraphs(m_pendingParagraphs);
        appendBlock(std::move(block));
        m_pendingParagraphs.clear();
    }

    void appendExternalBlock(LC_StructuredDocBlock block) {
        flushPendingParagraphsBlock();
        m_awaitingIntro = false;
        appendBlock(std::move(block));
    }

    void finalizeDocument() {
        if (m_mode == Mode::Document && (!m_sawDocTitle || m_docTitle.trimmed().isEmpty())) {
            addError(QStringLiteral("Document is missing required '# Title' H1 heading at the start of the body"));
        }
        flushPendingParagraphsBlock();
        flushActiveSection();
    }

    int onEnterBlock(MD_BLOCKTYPE type, void* detail) {
        if (m_unsupportedDepth > 0) {
            ++m_unsupportedDepth;
            return 0;
        }

        if ((m_noticeDraft.m_active || m_inLeadMetaQuote) && type != MD_BLOCK_P) {
            addError(QStringLiteral("Only paragraphs are allowed inside a blockquote"));
            ++m_unsupportedDepth;
            return 0;
        }

        if (m_mode == Mode::Document && !m_hasActiveSection) {
            const bool allowedLeadBlock = (type == MD_BLOCK_DOC)
                || (type == MD_BLOCK_H)
                || (type == MD_BLOCK_P)
                || (type == MD_BLOCK_UL)
                || (type == MD_BLOCK_LI && m_listDepth > 0)
                || (type == MD_BLOCK_QUOTE);
            if (!allowedLeadBlock) {
                addError(QStringLiteral("Block type is not allowed in the lead area before the first '##' or '###' section heading"));
                if (type != MD_BLOCK_HR) {
                    ++m_unsupportedDepth;
                }
                return 0;
            }
            if (!m_sawDocTitle && type != MD_BLOCK_DOC && type != MD_BLOCK_H) {
                addError(QStringLiteral("Document body must begin with '# Title' before lead content"));
                ++m_unsupportedDepth;
                return 0;
            }
        }

        if (m_mode == Mode::MediaContainer) {
            if (type != MD_BLOCK_DOC && type != MD_BLOCK_P) {
                addError(QStringLiteral("Only a figure paragraph and text paragraphs are allowed inside ':::media'"));
                ++m_unsupportedDepth;
                return 0;
            }
        }

        switch (type) {
            case MD_BLOCK_DOC:
                return 0;

            case MD_BLOCK_H: {
                flushPendingParagraphsBlock();
                const auto* hDetail = static_cast<const MD_BLOCK_H_DETAIL*>(detail);
                if (hDetail == nullptr) {
                    return -1;
                }
                m_headingLevel = static_cast<int>(hDetail->level);
                m_headingAccumulator.clear();
                m_awaitingIntro = false;
                return 0;
            }

            case MD_BLOCK_P: {
                if (m_listDepth > 0) {
                    if (!m_liAccumulator.isEmpty()) {
                        m_liAccumulator.appendLiteralRaw(QStringLiteral("\n\n"));
                    }
                    if (!m_kvValueAccumulator.isEmpty()) {
                        m_kvValueAccumulator.appendLiteralRaw(QStringLiteral("\n\n"));
                    }
                    return 0;
                }
                m_inParagraph = true;
                m_blockAccumulator.clear();
                m_figureDraft.reset();
                resetIntroTrack();
                return 0;
            }

            case MD_BLOCK_UL:
                return enterListBlock(false);

            case MD_BLOCK_OL:
                return enterListBlock(true);

            case MD_BLOCK_LI: {
                const auto* liDetail = static_cast<const MD_BLOCK_LI_DETAIL*>(detail);
                if (liDetail != nullptr && liDetail->is_task != 0) {
                    addError(QStringLiteral("Task list items ('- [ ]') are not supported"));
                }
                m_liAccumulator.clear();
                m_kvValueAccumulator.clear();
                if (m_mode == Mode::Document && !m_hasActiveSection) {
                    m_stepBoldState.disable();
                    m_kvBoldState.disable();
                }
                else if (m_inOrderedList) {
                    m_stepBoldState.reset(LC_MdLeadingBoldState::Mode::StepSeparator);
                }
                else {
                    m_kvBoldState.reset(LC_MdLeadingBoldState::Mode::ColonOnly);
                }
                return 0;
            }

            case MD_BLOCK_TABLE:
                flushPendingParagraphsBlock();
                m_awaitingIntro = false;
                m_inTable = true;
                m_tableDraft = LC_TableDraft{};
                return 0;

            case MD_BLOCK_THEAD:
                m_inTableHead = true;
                return 0;

            case MD_BLOCK_TBODY:
                m_inTableHead = false;
                return 0;

            case MD_BLOCK_TR:
                m_currentRowCells.clear();
                m_currentRowCellIcons.clear();
                return 0;

            case MD_BLOCK_TH:
            case MD_BLOCK_TD:
                m_inTableCell = true;
                m_cellAccumulator.clear();
                m_cellIconSeen = false;
                m_currentCellIcon.clear();
                m_cellCapturingImgAlt = false;
                m_cellImgAlt.clear();
                m_cellCheckAttr = false;
                return 0;

            case MD_BLOCK_QUOTE:
                flushPendingParagraphsBlock();
                m_awaitingIntro = false;
                if (m_mode == Mode::Document && !m_hasActiveSection) {
                    if (m_docKind != LC_StructuredDocKind::Group) {
                        addError(QStringLiteral("Blockquotes are not allowed in the lead area of 'kind: page'"));
                        ++m_unsupportedDepth;
                        return 0;
                    }
                    if (m_sawLeadHomeMeta) {
                        addError(QStringLiteral("Only one '> [!META]' blockquote is allowed in the lead area"));
                        ++m_unsupportedDepth;
                        return 0;
                    }
                    m_awaitingLeadSubtitle = false;
                    m_sawLeadHomeMeta = true;
                    m_inLeadMetaQuote = true;
                    m_leadMetaCheckedTag = false;
                    return 0;
                }
                m_noticeDraft.reset();
                m_noticeDraft.m_active = true;
                return 0;

            case MD_BLOCK_CODE:
                flushPendingParagraphsBlock();
                m_awaitingIntro = false;
                m_inCodeBlock = true;
                m_codeBuffer.clear();
                return 0;

            case MD_BLOCK_HR:
                addError(QStringLiteral("Horizontal rules ('---') are not supported inside the document body"));
                return 0;

            case MD_BLOCK_HTML:
                addError(QStringLiteral("Raw HTML blocks are not supported"));
                ++m_unsupportedDepth;
                return 0;
        }
        return 0;
    }

    int onLeaveBlock(MD_BLOCKTYPE type, [[maybe_unused]] void* detail) {
        if (m_unsupportedDepth > 0) {
            --m_unsupportedDepth;
            return 0;
        }

        switch (type) {
            case MD_BLOCK_DOC:
                flushPendingParagraphsBlock();
                return 0;

            case MD_BLOCK_H:
                finalizeHeading();
                return 0;

            case MD_BLOCK_P:
                finalizeParagraph();
                return 0;

            case MD_BLOCK_UL:
                --m_listDepth;
                finalizeUnorderedList();
                return 0;

            case MD_BLOCK_OL:
                --m_listDepth;
                finalizeOrderedList();
                return 0;

            case MD_BLOCK_LI:
                finalizeListItem();
                return 0;

            case MD_BLOCK_TABLE:
                m_inTable = false;
                finalizeTable();
                return 0;

            case MD_BLOCK_THEAD:
                m_inTableHead = false;
                return 0;

            case MD_BLOCK_TBODY:
                return 0;

            case MD_BLOCK_TR:
                if (!m_inTableHead) {
                    if (m_currentRowCells.size() != m_tableDraft.m_columns.size()) {
                        addError(QStringLiteral("Table row has %1 cells; expected %2 to match header")
                                     .arg(m_currentRowCells.size())
                                     .arg(m_tableDraft.m_columns.size()));
                    }
                    m_tableDraft.m_rows.append(m_currentRowCells);
                    m_tableDraft.m_rowCellIcons.append(m_currentRowCellIcons);
                }
                return 0;

            case MD_BLOCK_TH:
                m_inTableCell = false;
                m_cellAccumulator.flushPendingText(m_errors);
                if (m_cellAccumulator.hasPlaceholders()) {
                    addError(QStringLiteral("Table column header '%1' must not contain placeholders or links")
                                 .arg(m_cellAccumulator.plainText()));
                }
                m_tableDraft.m_columns.append(parseTableHeaderCell(m_cellAccumulator.plainText(), m_errors));
                m_cellAccumulator.clear();
                return 0;

            case MD_BLOCK_TD:
                m_inTableCell = false;
                m_cellAccumulator.flushPendingText(m_errors);
                m_currentRowCells.append(m_cellAccumulator.buildCompoundString(m_errors));
                m_currentRowCellIcons.append(m_currentCellIcon);
                m_cellAccumulator.clear();
                m_currentCellIcon.clear();
                m_cellIconSeen = false;
                return 0;

            case MD_BLOCK_QUOTE:
                finalizeNotice();
                return 0;

            case MD_BLOCK_CODE:
                finalizeCodeBlock();
                return 0;

            default:
                return 0;
        }
    }

    int onEnterSpan(MD_SPANTYPE type, void* detail) {
        if (m_unsupportedDepth > 0 || m_inCodeBlock) {
            return 0;
        }

        if (type == MD_SPAN_DEL) {
            addError(QStringLiteral("Strikethrough formatting ('~~...~~') is not supported"));
            return 0;
        }

        if (isTrackingWholeEm()) {
            if (type == MD_SPAN_EM && !m_introSawTopLevelEm && !m_introHasOutsideContent && m_blockAccumulator.isEmpty()) {
                m_introSawTopLevelEm = true;
                m_introEmDepth = 1;
                return 0;
            }
            if (m_introEmDepth > 0) {
                if (type == MD_SPAN_EM) {
                    ++m_introEmDepth;
                }
            }
            else {
                m_introHasOutsideContent = true;
            }
        }

        if (type == MD_SPAN_IMG) {
            return enterImageSpan(static_cast<const MD_SPAN_IMG_DETAIL*>(detail));
        }

        if (m_listDepth > 0 && type == MD_SPAN_STRONG) {
            LC_MdLeadingBoldState& boldState = m_inOrderedList ? m_stepBoldState : m_kvBoldState;
            if (boldState.onEnterStrong(m_codeSpanDepth, m_link.m_active)) {
                return 0;
            }
        }

        if (m_listDepth > 0) {
            if (m_inOrderedList) {
                if (m_stepBoldState.isCapturing()) {
                    m_stepBoldState.onEnterNonStrongSpan(m_errors, QStringLiteral("Step name in ordered list must be plain text"));
                    return 0;
                }
                m_stepBoldState.onEnterNonStrongSpan(m_errors, QString());
            }
            else {
                m_kvBoldState.onEnterNonStrongSpan(m_errors, QString());
            }
        }

        if (type == MD_SPAN_CODE) {
            if (LC_MdTextAccumulator* acc = currentAccumulator(); acc != nullptr) {
                acc->flushPendingText(m_errors);
            }
            if (m_listDepth > 0 && !m_inOrderedList && m_kvBoldState.hasPrefix()) {
                m_kvValueAccumulator.flushPendingText(m_errors);
            }
            ++m_codeSpanDepth;
            return 0;
        }

        if (type == MD_SPAN_A) {
            if (m_mode == Mode::Document && !m_hasActiveSection) {
                addError(QStringLiteral("Cross-reference links are not allowed in document lead area"));
            }
            if (m_link.m_active) {
                addError(QStringLiteral("Nested links are not supported"));
                return 0;
            }
            if (LC_MdTextAccumulator* acc = currentAccumulator(); acc != nullptr) {
                acc->flushPendingText(m_errors);
            }
            if (m_listDepth > 0 && !m_inOrderedList && m_kvBoldState.hasPrefix()) {
                m_kvValueAccumulator.flushPendingText(m_errors);
            }
            if (!LC_MdParserUtils::beginLinkSpan(static_cast<const MD_SPAN_A_DETAIL*>(detail), m_link, m_errors)) {
                return -1;
            }
            return 0;
        }

        return 0;
    }

    int onLeaveSpan(MD_SPANTYPE type, [[maybe_unused]] void* detail) {
        if (m_unsupportedDepth > 0 || m_inCodeBlock) {
            return 0;
        }

        if (isTrackingWholeEm() && type == MD_SPAN_EM && m_introEmDepth > 0) {
            --m_introEmDepth;
            if (m_introEmDepth == 0) {
                m_introEmClosed = true;
            }
            return 0;
        }

        if (type == MD_SPAN_IMG) {
            if (m_figureDraft.m_capturingAlt) {
                m_figureDraft.m_capturingAlt = false;
                m_figureDraft.m_attrState = LC_FigAttrState::CheckStart;
            }
            if (m_cellCapturingImgAlt) {
                m_cellCapturingImgAlt = false;
                if (!m_cellImgAlt.trimmed().isEmpty()) {
                    addError(QStringLiteral("Table cell icon '![](...)' must have empty alt text"));
                }
                m_cellCheckAttr = true;
            }
            return 0;
        }

        if (m_figureDraft.m_capturingAlt || m_cellCapturingImgAlt) {
            return 0;
        }

        if (m_listDepth > 0 && type == MD_SPAN_STRONG) {
            LC_MdLeadingBoldState& boldState = m_inOrderedList ? m_stepBoldState : m_kvBoldState;
            if (boldState.isCapturing()) {
                boldState.onLeaveStrong();
                return 0;
            }
        }

        if (type == MD_SPAN_CODE) {
            if (m_codeSpanDepth > 0) {
                --m_codeSpanDepth;
            }
            return 0;
        }

        if (type == MD_SPAN_A) {
            if (m_link.m_active) {
                LC_CompoundStringPlaceholder ph;
                if (LC_MdParserUtils::buildLinkPlaceholder(m_link, ph, m_errors)) {
                    if (LC_MdTextAccumulator* acc = currentAccumulator(); acc != nullptr) {
                        acc->appendPlaceholder(ph);
                    }
                    if (m_listDepth > 0 && !m_inOrderedList && m_kvBoldState.hasPrefix()) {
                        m_kvValueAccumulator.appendPlaceholder(ph);
                    }
                }
                m_link.reset();
            }
            return 0;
        }

        return 0;
    }

    int onText(MD_TEXTTYPE type, const MD_CHAR* text, MD_SIZE size) {
        if (m_unsupportedDepth > 0) {
            return 0;
        }

        if (m_inCodeBlock) {
            m_codeBuffer.append(QString::fromUtf8(text, static_cast<int>(size)));
            return 0;
        }

        QString chunk = LC_MdParserUtils::mdTextToQString(type, text, size);
        if (chunk.isEmpty()) {
            return 0;
        }

        if (type == MD_TEXT_HTML) {
            addError(QStringLiteral("Raw HTML spans are not supported"));
            return 0;
        }

        if (m_figureDraft.m_capturingAlt) {
            m_figureDraft.m_alt.append(chunk);
            return 0;
        }

        if (m_cellCapturingImgAlt) {
            m_cellImgAlt.append(chunk);
            return 0;
        }

        if (m_cellCheckAttr) {
            if (!chunk.trimmed().isEmpty()) {
                m_cellCheckAttr = false;
                if (chunk.trimmed().startsWith(QStringLiteral("{w="))) {
                    addError(QStringLiteral("Image width attribute '{w=...}' is not supported inside table cells"));
                }
            }
        }

        if (m_inParagraph && m_figureDraft.m_seenImage && m_figureDraft.m_attrState != LC_FigAttrState::Done) {
            if (!consumeFigureAttributeText(type, chunk)) {
                return 0;
            }
        }

        if (isTrackingWholeEm()) {
            if ((m_introEmClosed || !m_introSawTopLevelEm) && !chunk.trimmed().isEmpty()) {
                m_introHasOutsideContent = true;
            }
        }

        if (m_listDepth > 0) {
            return handleListItemText(chunk);
        }

        if (m_link.m_active) {
            if (chunk.contains(QStringLiteral("[["))) {
                addError(QStringLiteral("Link label must not contain '[[...]]' placeholders"));
            }
            m_link.m_label.append(chunk);
            return 0;
        }

        LC_MdTextAccumulator* acc = currentAccumulator();
        if (acc == nullptr) {
            return 0;
        }

        if (m_codeSpanDepth > 0) {
            LC_MdParserUtils::appendCheckedLiteral(*acc, chunk, m_errors);
        }
        else {
            acc->appendPendingText(chunk);
        }
        return 0;
    }

private:
    Mode m_mode;
    QStringList& m_errors;
    LC_StructuredDocKind m_docKind{LC_StructuredDocKind::Page};

    bool m_sawDocTitle{false};
    QString m_docTitle;
    QString m_docSubtitle;
    bool m_awaitingLeadSubtitle{false};
    QStringList m_leadParagraphs;
    QStringList m_leadKeywords;
    QSet<QString> m_seenLeadKeywords;
    bool m_sawLeadKeywordsList{false};
    QString m_leadHomeMeta;
    bool m_sawLeadHomeMeta{false};
    bool m_inLeadMetaQuote{false};
    bool m_leadMetaCheckedTag{false};

    bool m_hasActiveSection{false};
    LC_StructuredDocSection m_currentSection;
    QSet<QString> m_seenSectionIds;
    QList<LC_StructuredDocSection> m_sections;
    QList<LC_StructuredDocBlock> m_mediaBlocks;
    QList<LC_CompoundString> m_pendingParagraphs;

    bool m_awaitingIntro{false};
    bool m_introSawTopLevelEm{false};
    bool m_introEmClosed{false};
    bool m_introHasOutsideContent{false};
    int m_introEmDepth{0};

    int m_headingLevel{0};
    LC_MdTextAccumulator m_headingAccumulator;

    bool m_inParagraph{false};
    LC_MdTextAccumulator m_blockAccumulator;
    LC_FigureDraft m_figureDraft;

    int m_listDepth{0};
    bool m_inOrderedList{false};
    LC_MdTextAccumulator m_liAccumulator;
    LC_MdTextAccumulator m_kvValueAccumulator;
    LC_MdLeadingBoldState m_stepBoldState;
    LC_MdLeadingBoldState m_kvBoldState;
    QList<LC_UlItemDraft> m_ulItems;
    QList<LC_NamedDescription> m_stepItems;

    bool m_inTable{false};
    bool m_inTableHead{false};
    bool m_inTableCell{false};
    bool m_cellIconSeen{false};
    bool m_cellCapturingImgAlt{false};
    QString m_cellImgAlt;
    bool m_cellCheckAttr{false};
    LC_MdTextAccumulator m_cellAccumulator;
    QList<LC_CompoundString> m_currentRowCells;
    QStringList m_currentRowCellIcons;
    QString m_currentCellIcon;
    LC_TableDraft m_tableDraft;

    LC_NoticeDraft m_noticeDraft;

    bool m_inCodeBlock{false};
    QString m_codeBuffer;

    int m_codeSpanDepth{0};
    int m_unsupportedDepth{0};
    LC_MdActiveLink m_link;

    void addError(const QString& msg) {
        m_errors.append(msg);
    }

    void resetIntroTrack() {
        m_introSawTopLevelEm = false;
        m_introEmClosed = false;
        m_introHasOutsideContent = false;
        m_introEmDepth = 0;
    }

    bool isTrackingWholeEm() const {
        return m_inParagraph
            && !m_figureDraft.m_seenImage
            && !m_noticeDraft.m_active
            && !m_inLeadMetaQuote
            && ((m_hasActiveSection && m_awaitingIntro)
                || (m_mode == Mode::Document && !m_hasActiveSection && m_awaitingLeadSubtitle));
    }

    LC_MdTextAccumulator* currentAccumulator() {
        if (m_headingLevel > 0) {
            return &m_headingAccumulator;
        }
        if (m_inTableCell) {
            return &m_cellAccumulator;
        }
        if (m_listDepth > 0) {
            return &m_liAccumulator;
        }
        if (m_inParagraph) {
            return &m_blockAccumulator;
        }
        return nullptr;
    }

    void appendBlock(LC_StructuredDocBlock block) {
        if (m_mode == Mode::MediaContainer) {
            m_mediaBlocks.append(std::move(block));
        }
        else {
            m_currentSection.addBlock(std::move(block));
        }
    }

    void flushActiveSection() {
        if (!m_hasActiveSection) {
            return;
        }
        m_sections.append(std::move(m_currentSection));
        m_currentSection = LC_StructuredDocSection{};
        m_hasActiveSection = false;
    }

    int enterListBlock(bool ordered) {
        if (m_listDepth > 0) {
            addError(QStringLiteral("Nested lists are not supported"));
            ++m_unsupportedDepth;
            return 0;
        }
        if (m_mode == Mode::Document && !m_hasActiveSection) {
            if (ordered) {
                addError(QStringLiteral("Ordered lists are not allowed in the lead area before the first section"));
                ++m_unsupportedDepth;
                return 0;
            }
            if (m_sawLeadKeywordsList) {
                addError(QStringLiteral("Only one '- keyword' list is allowed in the lead area"));
                ++m_unsupportedDepth;
                return 0;
            }
            m_awaitingLeadSubtitle = false;
            m_sawLeadKeywordsList = true;
        }
        flushPendingParagraphsBlock();
        m_awaitingIntro = false;
        ++m_listDepth;
        m_inOrderedList = ordered;
        m_ulItems.clear();
        m_stepItems.clear();
        return 0;
    }

    int enterImageSpan(const MD_SPAN_IMG_DETAIL* imgDetail) {
        if (imgDetail == nullptr) {
            return -1;
        }
        const QString src = QString::fromUtf8(imgDetail->src.text, static_cast<int>(imgDetail->src.size)).trimmed();
        const QString title = QString::fromUtf8(imgDetail->title.text, static_cast<int>(imgDetail->title.size)).trimmed();

        if (m_inTable && m_inTableCell && !m_inTableHead) {
            if (m_cellIconSeen || !m_cellAccumulator.isEmpty()) {
                addError(QStringLiteral("Table cell icon '![](...)' is only allowed once at the start of a cell"));
                return 0;
            }
            if (!title.isEmpty()) {
                addError(QStringLiteral("Table cell icon '![](...)' must not have an image title"));
            }
            if (src.isEmpty()) {
                addError(QStringLiteral("Table cell icon has an empty path"));
            }
            m_cellIconSeen = true;
            m_currentCellIcon = src;
            m_cellCapturingImgAlt = true;
            m_cellImgAlt.clear();
            return 0;
        }

        if (m_mode == Mode::Document && !m_hasActiveSection) {
            addError(QStringLiteral("Images are not allowed in document lead area"));
            return 0;
        }

        if (!m_inParagraph || m_listDepth > 0 || m_noticeDraft.m_active || m_inTable) {
            addError(QStringLiteral("Images are only allowed in Figure blocks, MediaText blocks, IconLinks, or table body cells"));
            return 0;
        }

        if (m_figureDraft.m_seenImage) {
            addError(QStringLiteral("Multiple images in the same paragraph are not supported"));
            return 0;
        }
        if (!m_blockAccumulator.isEmpty()) {
            addError(QStringLiteral("Inline images mid-paragraph are not supported; place '![alt](path)' at the start of a paragraph"));
            return 0;
        }

        m_figureDraft.m_seenImage = true;
        m_figureDraft.m_capturingAlt = true;
        m_figureDraft.m_path = src;
        m_figureDraft.m_title = title;
        if (src.isEmpty()) {
            addError(QStringLiteral("Figure image has an empty path"));
        }
        if (!title.isEmpty()) {
            bool ok = false;
            const int titleWidth = title.toInt(&ok, 10);
            if (!ok || titleWidth <= 0) {
                addError(QStringLiteral("Invalid figure width title '%1'; expected positive integer").arg(title));
            }
            else {
                m_figureDraft.m_maxWidthPx = titleWidth;
            }
        }
        return 0;
    }

    bool consumeFigureAttributeText(MD_TEXTTYPE type, QString& inOutChunk) {
        if (m_figureDraft.m_attrState == LC_FigAttrState::CheckStart) {
            if (type == MD_TEXT_SOFTBR || type == MD_TEXT_BR) {
                m_figureDraft.m_attrState = LC_FigAttrState::Done;
                return false;
            }
            if (inOutChunk.startsWith(QLatin1Char('{'))) {
                m_figureDraft.m_attrState = LC_FigAttrState::ReadingBrace;
                m_figureDraft.m_attrBuffer.clear();
            }
            else {
                m_figureDraft.m_attrState = LC_FigAttrState::Done;
                return true;
            }
        }

        if (m_figureDraft.m_attrState == LC_FigAttrState::ReadingBrace) {
            if (type == MD_TEXT_SOFTBR || type == MD_TEXT_BR) {
                addError(QStringLiteral("Unterminated '{...}' attribute after figure image"));
                m_figureDraft.m_attrState = LC_FigAttrState::Done;
                return false;
            }
            m_figureDraft.m_attrBuffer.append(inOutChunk);
            const qsizetype closeBrace = m_figureDraft.m_attrBuffer.indexOf(QLatin1Char('}'));
            if (closeBrace < 0) {
                return false;
            }
            const QString attrBlock = m_figureDraft.m_attrBuffer.left(closeBrace + 1);
            const QString remainder = m_figureDraft.m_attrBuffer.mid(closeBrace + 1);
            if (!m_figureDraft.m_title.isEmpty()) {
                addError(QStringLiteral("Figure specifies both image title width and '%1'").arg(attrBlock));
            }
            m_figureDraft.m_maxWidthPx = parseFigureWidthSpec(attrBlock, m_errors);
            m_figureDraft.m_attrState = LC_FigAttrState::Done;
            if (remainder.trimmed().isEmpty()) {
                return false;
            }
            inOutChunk = remainder;
        }
        return true;
    }

    int handleListItemText(QString& chunk) {
        if (m_inOrderedList) {
            bool prefixDone = false;
            if (m_stepBoldState.processText(chunk, m_errors,
                                            QStringLiteral("Step name in ordered list must not contain placeholders"),
                                            prefixDone)) {
                return 0;
            }
            if (m_link.m_active) {
                if (chunk.contains(QStringLiteral("[["))) {
                    addError(QStringLiteral("Link label must not contain '[[...]]' placeholders"));
                }
                m_link.m_label.append(chunk);
                return 0;
            }
            if (m_codeSpanDepth > 0) {
                LC_MdParserUtils::appendCheckedLiteral(m_liAccumulator, chunk, m_errors);
            }
            else {
                m_liAccumulator.appendPendingText(chunk);
            }
            return 0;
        }

        if (m_link.m_active) {
            if (chunk.contains(QStringLiteral("[["))) {
                addError(QStringLiteral("Link label must not contain '[[...]]' placeholders"));
            }
            m_link.m_label.append(chunk);
            return 0;
        }

        const bool wasCapturing = m_kvBoldState.isCapturing();
        const bool hadPrefixBefore = m_kvBoldState.hasPrefix();
        QString valueChunk = chunk;
        bool prefixJustCompleted = false;
        m_kvBoldState.processText(valueChunk, m_errors, QString(), prefixJustCompleted);

        if (m_codeSpanDepth > 0) {
            LC_MdParserUtils::appendCheckedLiteral(m_liAccumulator, chunk, m_errors);
            if (!wasCapturing && (hadPrefixBefore || prefixJustCompleted)) {
                LC_MdParserUtils::appendCheckedLiteral(m_kvValueAccumulator, valueChunk, m_errors);
            }
        }
        else {
            m_liAccumulator.appendPendingText(chunk);
            if (!wasCapturing && (hadPrefixBefore || prefixJustCompleted)) {
                m_kvValueAccumulator.appendPendingText(valueChunk);
            }
        }
        return 0;
    }

    void finalizeHeading() {
        m_headingAccumulator.flushPendingText(m_errors);
        const int level = m_headingLevel;
        m_headingLevel = 0;

        if (level == 1) {
            if (m_headingAccumulator.hasPlaceholders()) {
                addError(QStringLiteral("Document title '# ...' must not contain placeholders or links"));
            }
            const QString rawTitle = m_headingAccumulator.plainText().trimmed();
            m_headingAccumulator.clear();

            if (m_hasActiveSection || m_sawDocTitle) {
                addError(QStringLiteral("Only one '# Title' H1 heading is allowed, at the start of the body before any section"));
                return;
            }
            if (rawTitle.isEmpty()) {
                addError(QStringLiteral("Document title '# ...' cannot be empty"));
                return;
            }
            if (rawTitle.endsWith(QLatin1Char('}')) && rawTitle.lastIndexOf(QLatin1Char('{')) >= 0) {
                addError(QStringLiteral("Attributes '{...}' are not allowed on document '# Title' heading"));
            }
            m_docTitle = rawTitle;
            m_sawDocTitle = true;
            m_awaitingLeadSubtitle = true;
            return;
        }

        if (level != 2 && level != 3) {
            addError(QStringLiteral("Unsupported heading level %1 ('%2'); only '#' for document title and '##' / '###' for sections are allowed")
                         .arg(level)
                         .arg(m_headingAccumulator.plainText().trimmed()));
            m_headingAccumulator.clear();
            return;
        }
        if (m_headingAccumulator.hasPlaceholders()) {
            addError(QStringLiteral("Section heading '%1' must not contain placeholders or links")
                         .arg(m_headingAccumulator.plainText()));
        }

        QString title;
        QString sectionId;
        bool searchable = false;
        parseHeadingTextAndAttrs(m_headingAccumulator.plainText(), title, sectionId, searchable,
                                 m_seenSectionIds, m_errors);
        m_headingAccumulator.clear();

        m_awaitingLeadSubtitle = false;
        flushActiveSection();
        m_currentSection = LC_StructuredDocSection(sectionId, title, level);
        m_currentSection.setSearchableInPrimaryMode(searchable);
        m_hasActiveSection = true;
        m_awaitingIntro = true;
    }

    void finalizeLeadMetaParagraph() {
        if (m_blockAccumulator.hasPlaceholders()) {
            addError(QStringLiteral("Placeholders and links are not allowed inside '> [!META]'"));
        }
        QString text = m_blockAccumulator.plainText().trimmed();
        if (!m_leadMetaCheckedTag) {
            m_leadMetaCheckedTag = true;
            if (!text.startsWith(QStringLiteral("[!META]"))
                || (text.size() > 7 && !text.at(7).isSpace())) {
                addError(QStringLiteral("Only '> [!META]' blockquotes are allowed in the lead area of 'kind: group'"));
                return;
            }
            text = text.mid(7).trimmed();
        }
        if (!text.isEmpty()) {
            if (!m_leadHomeMeta.isEmpty()) {
                m_leadHomeMeta.append(QStringLiteral("\n\n"));
            }
            m_leadHomeMeta.append(text);
        }
    }

    void finalizeParagraph() {
        if (m_listDepth > 0) {
            m_liAccumulator.flushPendingText(m_errors);
            m_kvValueAccumulator.flushPendingText(m_errors);
            return;
        }

        m_blockAccumulator.flushPendingText(m_errors);
        m_inParagraph = false;

        if (m_figureDraft.m_attrState == LC_FigAttrState::ReadingBrace) {
            addError(QStringLiteral("Unterminated '{...}' attribute after figure image"));
        }

        if (m_mode == Mode::Document && !m_hasActiveSection) {
            if (m_inLeadMetaQuote) {
                finalizeLeadMetaParagraph();
                m_blockAccumulator.clear();
                return;
            }
            if (m_blockAccumulator.hasPlaceholders()) {
                addError(QStringLiteral("Placeholders and links are not allowed in document subtitle or summary/description"));
            }
            const bool checkSubtitle = m_awaitingLeadSubtitle;
            m_awaitingLeadSubtitle = false;

            const QString plain = m_blockAccumulator.plainText().trimmed();
            if (checkSubtitle && m_introSawTopLevelEm && m_introEmClosed && !m_introHasOutsideContent) {
                m_docSubtitle = plain;
            }
            else if (!plain.isEmpty()) {
                m_leadParagraphs.append(plain);
            }
            m_blockAccumulator.clear();
            return;
        }

        if (m_noticeDraft.m_active) {
            stripNoticeTagFromParagraph(m_blockAccumulator, m_noticeDraft, m_errors);
            const LC_MdTextAccumulator cleaned = m_blockAccumulator;
            if (!cleaned.plainText().trimmed().isEmpty() || cleaned.hasPlaceholders()) {
                m_noticeDraft.m_text.mergeWithSeparator(cleaned, QStringLiteral("\n\n"));
            }
            m_blockAccumulator.clear();
            return;
        }

        if (m_figureDraft.m_seenImage) {
            m_awaitingIntro = false;
            flushPendingParagraphsBlock();
            LC_StructuredDocBlock fig(LC_StructuredDocBlock::Kind::Figure);
            fig.setImagePath(m_figureDraft.m_path);
            fig.setImageAlt(m_figureDraft.m_alt);
            fig.setImageMaxWidthPx(m_figureDraft.m_maxWidthPx);
            if (!m_blockAccumulator.isEmpty()) {
                fig.setCaption(m_blockAccumulator.buildCompoundString(m_errors));
            }
            appendBlock(std::move(fig));
            m_figureDraft.reset();
            m_blockAccumulator.clear();
            return;
        }

        if (m_awaitingIntro) {
            m_awaitingIntro = false;
            const bool isItalicIntro = m_introSawTopLevelEm && m_introEmClosed && !m_introHasOutsideContent;
            const QString plain = m_blockAccumulator.plainText().trimmed();
            const bool isLabeledIntro = !isItalicIntro && plain.startsWith(QStringLiteral("intro:"));
            if (isItalicIntro || isLabeledIntro) {
                if (m_blockAccumulator.hasPlaceholders()) {
                    addError(QStringLiteral("Section intro must be plain text without placeholders or links"));
                }
                QString introText = plain;
                if (isLabeledIntro) {
                    introText = introText.mid(6).trimmed();
                }
                m_currentSection.setIntro(introText);
                m_blockAccumulator.clear();
                return;
            }
        }

        m_pendingParagraphs.append(m_blockAccumulator.buildCompoundString(m_errors));
        m_blockAccumulator.clear();
    }

    void finalizeListItem() {
        m_liAccumulator.flushPendingText(m_errors);
        m_kvValueAccumulator.flushPendingText(m_errors);

        if (m_inOrderedList) {
            QString stepName = m_stepBoldState.label().trimmed();
            if (!m_stepBoldState.hasPrefix() || stepName.isEmpty()) {
                const QString msg = QStringLiteral("Ordered list step is missing leading '**Step:**' prefix");
                LC_ERR << msg;
                addError(msg);
                stepName.clear();
            }
            m_stepItems.append(LC_NamedDescription{stepName, m_liAccumulator.buildCompoundString(m_errors)});
            m_stepBoldState.disable();
        }
        else {
            LC_UlItemDraft item;
            item.m_hasKeyPrefix = m_kvBoldState.hasPrefix();
            item.m_hadInvalidKeyMarkup = m_kvBoldState.hadInvalidMarkup();
            item.m_hasPlaceholders = m_liAccumulator.hasPlaceholders();
            item.m_keyLabel = m_kvBoldState.label().trimmed();
            item.m_plainText = m_liAccumulator.plainText();
            item.m_kvValue = m_kvValueAccumulator.buildCompoundString(m_errors);
            item.m_bulletText = m_liAccumulator.buildCompoundString(m_errors);
            m_ulItems.append(std::move(item));
            m_kvBoldState.disable();
        }

        m_liAccumulator.clear();
        m_kvValueAccumulator.clear();
    }

    void finalizeUnorderedList() {
        if (m_mode == Mode::Document && !m_hasActiveSection) {
            for (const LC_UlItemDraft& item : m_ulItems) {
                if (item.m_hasPlaceholders) {
                    addError(QStringLiteral("Placeholders and links are not allowed in lead keywords list"));
                }
                appendUniqueKeyword(item.m_plainText, m_leadKeywords, m_seenLeadKeywords);
            }
            m_ulItems.clear();
            return;
        }

        int keyCount = 0;
        for (const LC_UlItemDraft& item : m_ulItems) {
            if (item.m_hasKeyPrefix) {
                ++keyCount;
            }
        }

        if (keyCount == 0) {
            LC_StructuredDocBlock block(LC_StructuredDocBlock::Kind::Bullets);
            for (const LC_UlItemDraft& item : m_ulItems) {
                block.addBullet(item.m_bulletText);
            }
            appendBlock(std::move(block));
            m_ulItems.clear();
            return;
        }

        if (keyCount != m_ulItems.size()) {
            addError(QStringLiteral("Unordered list mixes '**Key:**' items and plain bullet items"));
            m_ulItems.clear();
            return;
        }

        LC_StructuredDocBlock block(LC_StructuredDocBlock::Kind::KeyValue);
        for (const LC_UlItemDraft& item : m_ulItems) {
            if (item.m_hadInvalidKeyMarkup) {
                addError(QStringLiteral("KeyValue label '%1' must be plain text without placeholders or nested formatting")
                             .arg(item.m_keyLabel));
            }
            if (item.m_keyLabel.isEmpty()) {
                addError(QStringLiteral("KeyValue item has an empty '**Key:**' label"));
            }
            block.addKeyValue(LC_StructuredDocBlock::KeyValueItem{item.m_keyLabel, item.m_kvValue});
        }
        appendBlock(std::move(block));
        m_ulItems.clear();
    }

    void finalizeOrderedList() {
        LC_StructuredDocBlock block(LC_StructuredDocBlock::Kind::Steps);
        block.setSteps(m_stepItems);
        appendBlock(std::move(block));
        m_stepItems.clear();
    }

    void finalizeTable() {
        if (m_tableDraft.m_columns.isEmpty()) {
            addError(QStringLiteral("Table is missing header columns"));
            return;
        }
        LC_StructuredDocBlock block(LC_StructuredDocBlock::Kind::Table);
        block.setTableColumns(m_tableDraft.m_columns);
        for (qsizetype r = 0; r < m_tableDraft.m_rows.size(); ++r) {
            block.addTableRow(m_tableDraft.m_rows.at(r), m_tableDraft.m_rowCellIcons.at(r));
        }
        appendBlock(std::move(block));
    }

    void finalizeNotice() {
        if (m_inLeadMetaQuote) {
            if (m_leadHomeMeta.trimmed().isEmpty()) {
                addError(QStringLiteral("'> [!META]' blockquote cannot be empty"));
            }
            m_inLeadMetaQuote = false;
            m_leadMetaCheckedTag = false;
            return;
        }

        LC_StructuredDocBlock block(LC_StructuredDocBlock::Kind::Notice);
        block.setNoticeKind(m_noticeDraft.m_kind);
        block.setNoticeText(m_noticeDraft.m_text.buildCompoundString(m_errors));
        if (block.noticeText().isEmpty()) {
            addError(QStringLiteral("Notice blockquote cannot be empty"));
        }
        appendBlock(std::move(block));
        m_noticeDraft.reset();
    }

    void finalizeCodeBlock() {
        m_inCodeBlock = false;
        if (m_codeBuffer.endsWith(QLatin1Char('\n'))) {
            m_codeBuffer.chop(1);
        }
        const QStringList lines = m_codeBuffer.isEmpty()
            ? QStringList{}
            : m_codeBuffer.split(QLatin1Char('\n'));
        LC_StructuredDocBlock block(LC_StructuredDocBlock::Kind::CodeBlock);
        block.setCodeLines(lines);
        appendBlock(std::move(block));
        m_codeBuffer.clear();
    }
};

class LC_IconLinksParserState {
public:
    explicit LC_IconLinksParserState(QStringList& errors)
        : m_errors(errors) {
    }

    const QList<LC_StructuredDocBlock::IconLinkItem>& items() const { return m_items; }

    int onEnterBlock(MD_BLOCKTYPE type, void* detail) {
        if (m_unsupportedDepth > 0) {
            ++m_unsupportedDepth;
            return 0;
        }

        if (type == MD_BLOCK_DOC) {
            return 0;
        }
        if (type == MD_BLOCK_UL) {
            if (m_listDepth > 0) {
                m_errors.append(QStringLiteral("Nested lists are not supported inside ':::icon-links'"));
                ++m_unsupportedDepth;
                return 0;
            }
            ++m_listDepth;
            return 0;
        }
        if (type == MD_BLOCK_LI) {
            const auto* liDetail = static_cast<const MD_BLOCK_LI_DETAIL*>(detail);
            if (liDetail != nullptr && liDetail->is_task != 0) {
                m_errors.append(QStringLiteral("Task list items are not supported inside ':::icon-links'"));
            }
            m_inItem = true;
            m_sawIcon = false;
            m_sawLink = false;
            m_capturingImgAlt = false;
            m_imgAlt.clear();
            m_currentItem = LC_StructuredDocBlock::IconLinkItem{};
            m_trailingText.clear();
            m_link.reset();
            return 0;
        }
        if (type == MD_BLOCK_P && m_inItem) {
            return 0;
        }

        m_errors.append(QStringLiteral("Only bullet list items ('- ...') are allowed inside ':::icon-links'"));
        ++m_unsupportedDepth;
        return 0;
    }

    int onLeaveBlock(MD_BLOCKTYPE type, [[maybe_unused]] void* detail) {
        if (m_unsupportedDepth > 0) {
            --m_unsupportedDepth;
            return 0;
        }

        if (type == MD_BLOCK_UL) {
            --m_listDepth;
            return 0;
        }
        if (type == MD_BLOCK_LI) {
            finalizeItem();
            m_inItem = false;
            return 0;
        }
        return 0;
    }

    int onEnterSpan(MD_SPANTYPE type, void* detail) {
        if (m_unsupportedDepth > 0 || !m_inItem) {
            return 0;
        }

        if (type == MD_SPAN_DEL) {
            m_errors.append(QStringLiteral("Strikethrough formatting is not supported inside ':::icon-links'"));
            return 0;
        }
        if (type == MD_SPAN_IMG) {
            const auto* imgDetail = static_cast<const MD_SPAN_IMG_DETAIL*>(detail);
            if (imgDetail == nullptr) {
                return -1;
            }
            if (m_sawIcon || m_sawLink || !m_trailingText.trimmed().isEmpty()) {
                m_errors.append(QStringLiteral("Icon image in ':::icon-links' must appear only once at the start of the item"));
                return 0;
            }
            m_sawIcon = true;
            m_capturingImgAlt = true;
            m_imgAlt.clear();
            m_currentItem.m_iconPath = QString::fromUtf8(imgDetail->src.text, static_cast<int>(imgDetail->src.size)).trimmed();
            return 0;
        }
        if (type == MD_SPAN_A) {
            if (m_sawLink) {
                m_errors.append(QStringLiteral("Multiple links in a single ':::icon-links' item are not supported"));
                return 0;
            }
            if (!m_trailingText.trimmed().isEmpty()) {
                m_errors.append(QStringLiteral("Unexpected text before '[Title](href)' in ':::icon-links' item"));
                m_trailingText.clear();
            }
            if (!LC_MdParserUtils::beginLinkSpan(static_cast<const MD_SPAN_A_DETAIL*>(detail), m_link, m_errors)) {
                return -1;
            }
            m_sawLink = true;
            return 0;
        }
        return 0;
    }

    int onLeaveSpan(MD_SPANTYPE type, [[maybe_unused]] void* detail) {
        if (m_unsupportedDepth > 0 || !m_inItem) {
            return 0;
        }

        if (type == MD_SPAN_IMG) {
            m_capturingImgAlt = false;
            if (!m_imgAlt.trimmed().isEmpty()) {
                m_errors.append(QStringLiteral("Icon image in ':::icon-links' must have empty alt text"));
            }
            return 0;
        }
        if (type == MD_SPAN_A && m_link.m_active) {
            m_currentItem.m_title = m_link.m_label.trimmed();
            m_currentItem.m_href = m_link.m_rawHref;
            if (m_currentItem.m_title.isEmpty()) {
                m_errors.append(QStringLiteral("Link in ':::icon-links' has an empty title"));
            }
            if (m_currentItem.m_href.isEmpty()) {
                m_errors.append(QStringLiteral("Link in ':::icon-links' has an empty href"));
            }
            m_link.reset();
            return 0;
        }
        return 0;
    }

    int onText(MD_TEXTTYPE type, const MD_CHAR* text, MD_SIZE size) {
        if (m_unsupportedDepth > 0 || !m_inItem) {
            return 0;
        }
        if (type == MD_TEXT_HTML) {
            m_errors.append(QStringLiteral("Raw HTML is not supported inside ':::icon-links'"));
            return 0;
        }
        const QString chunk = LC_MdParserUtils::mdTextToQString(type, text, size);
        if (chunk.isEmpty()) {
            return 0;
        }
        if (m_capturingImgAlt) {
            m_imgAlt.append(chunk);
            return 0;
        }
        if (chunk.contains(QStringLiteral("[["))) {
            m_errors.append(QStringLiteral("Placeholders '[[...]]' are not allowed inside ':::icon-links'"));
        }
        if (m_link.m_active) {
            m_link.m_label.append(chunk);
            return 0;
        }
        m_trailingText.append(chunk);
        return 0;
    }

private:
    QStringList& m_errors;
    int m_listDepth{0};
    int m_unsupportedDepth{0};
    bool m_inItem{false};
    bool m_sawIcon{false};
    bool m_sawLink{false};
    bool m_capturingImgAlt{false};
    QString m_imgAlt;
    LC_MdActiveLink m_link;
    QString m_trailingText;
    LC_StructuredDocBlock::IconLinkItem m_currentItem;
    QList<LC_StructuredDocBlock::IconLinkItem> m_items;

    static bool isIconLinkSeparator(QChar c) {
        return c == QChar(0x2014)
            || c == QChar(0x2013)
            || c == QLatin1Char('-')
            || c == QLatin1Char(':');
    }

    void finalizeItem() {
        if (!m_sawLink) {
            m_errors.append(QStringLiteral("Item in ':::icon-links' is missing required '[Title](href)' link"));
            return;
        }
        const QString trimmed = m_trailingText.trimmed();
        if (!trimmed.isEmpty()) {
            if (!isIconLinkSeparator(trimmed.at(0))) {
                m_errors.append(QStringLiteral("Expected separator ('—', '–', '-', or ':') before description in ':::icon-links' item '%1'")
                                    .arg(m_currentItem.m_title));
            }
            else {
                m_currentItem.m_description = trimmed.mid(1).trimmed();
            }
        }
        m_items.append(m_currentItem);
    }
};

template <typename StateType>
int runMd4cParse(const QByteArray& utf8, StateType& state, unsigned extraFlags = 0) {
    MD_PARSER parser{};
    parser.abi_version = 0;
    parser.flags = MD_FLAG_COLLAPSEWHITESPACE
        | MD_FLAG_NOHTMLBLOCKS
        | MD_FLAG_NOHTMLSPANS
        | MD_FLAG_STRIKETHROUGH
        | MD_FLAG_TASKLISTS
        | extraFlags;
    parser.enter_block = [](MD_BLOCKTYPE type, void* detail, void* userdata) -> int {
        auto* s = static_cast<StateType*>(userdata);
        return (s != nullptr) ? s->onEnterBlock(type, detail) : -1;
    };
    parser.leave_block = [](MD_BLOCKTYPE type, void* detail, void* userdata) -> int {
        auto* s = static_cast<StateType*>(userdata);
        return (s != nullptr) ? s->onLeaveBlock(type, detail) : -1;
    };
    parser.enter_span = [](MD_SPANTYPE type, void* detail, void* userdata) -> int {
        auto* s = static_cast<StateType*>(userdata);
        return (s != nullptr) ? s->onEnterSpan(type, detail) : -1;
    };
    parser.leave_span = [](MD_SPANTYPE type, void* detail, void* userdata) -> int {
        auto* s = static_cast<StateType*>(userdata);
        return (s != nullptr) ? s->onLeaveSpan(type, detail) : -1;
    };
    parser.text = [](MD_TEXTTYPE type, const MD_CHAR* text, MD_SIZE size, void* userdata) -> int {
        auto* s = static_cast<StateType*>(userdata);
        return (s != nullptr) ? s->onText(type, text, size) : -1;
    };
    return md_parse(utf8.constData(), static_cast<MD_SIZE>(utf8.size()), &parser, &state);
}

LC_StructuredDocBlock parseMediaChunk(const LC_BodyChunk& chunk, QStringList& errors) {
    LC_StructuredDocBlock block(LC_StructuredDocBlock::Kind::MediaText);

    if (!chunk.m_attrSpec.isEmpty()) {
        QStringList tokens;
        if (parseBracedAttrList(chunk.m_attrSpec, tokens, errors, QStringLiteral("':::media'"))) {
            for (const QString& token : tokens) {
                int pct = 0;
                if (token == QStringLiteral("left")) {
                    block.setMediaPlacement(LC_StructuredDocBlock::MediaPlacement::ImageLeft);
                }
                else if (token == QStringLiteral("right")) {
                    block.setMediaPlacement(LC_StructuredDocBlock::MediaPlacement::ImageRight);
                }
                else if (parsePercentToken(token, pct)) {
                    if (pct < 1 || pct > 100) {
                        errors.append(QStringLiteral("Invalid width percentage '%1' in ':::media'; expected 1%..100%").arg(token));
                    }
                    else {
                        block.setImageColumnPercent(pct);
                    }
                }
                else {
                    errors.append(QStringLiteral("Unknown attribute '%1' in ':::media'").arg(token));
                }
            }
        }
    }

    LC_StructuredParserState subState(LC_StructuredParserState::Mode::MediaContainer, errors);
    subState.setExpectedSectionActive(true);
    if (runMd4cParse(chunk.m_utf8, subState) != 0) {
        errors.append(QStringLiteral("md4c failed while parsing ':::media' container"));
    }

    const QList<LC_StructuredDocBlock>& blocks = subState.mediaBlocks();
    bool sawFigure = false;
    QList<LC_CompoundString> textParagraphs;
    for (const LC_StructuredDocBlock& b : blocks) {
        if (b.kind() == LC_StructuredDocBlock::Kind::Figure) {
            if (sawFigure) {
                errors.append(QStringLiteral("':::media' container supports only one Figure block"));
                continue;
            }
            sawFigure = true;
            block.setImagePath(b.imagePath());
            block.setImageAlt(b.imageAlt());
            block.setImageMaxWidthPx(b.imageMaxWidthPx());
            block.setCaption(b.caption());
        }
        else if (b.kind() == LC_StructuredDocBlock::Kind::Paragraphs) {
            textParagraphs.append(b.paragraphs());
        }
    }

    if (!sawFigure) {
        errors.append(QStringLiteral("':::media' container is missing a leading Figure paragraph"));
    }
    if (textParagraphs.isEmpty()) {
        errors.append(QStringLiteral("':::media' container requires at least one text paragraph"));
    }
    block.setParagraphs(textParagraphs);
    return block;
}

LC_StructuredDocBlock parseIconLinksChunk(const LC_BodyChunk& chunk, QStringList& errors) {
    if (!chunk.m_attrSpec.isEmpty()) {
        errors.append(QStringLiteral("':::icon-links' does not accept attributes ('%1')").arg(chunk.m_attrSpec));
    }

    LC_IconLinksParserState subState(errors);
    if (runMd4cParse(chunk.m_utf8, subState) != 0) {
        errors.append(QStringLiteral("md4c failed while parsing ':::icon-links' container"));
    }
    if (subState.items().isEmpty()) {
        errors.append(QStringLiteral("':::icon-links' container has no valid link items"));
    }

    LC_StructuredDocBlock block(LC_StructuredDocBlock::Kind::IconLinks);
    block.setIconLinks(subState.items());
    return block;
}

void populateResult(const LC_FrontmatterData& fm, const LC_StructuredParserState& state,
                    LC_StructuredDocParseResult& result) {
    result = LC_StructuredDocParseResult{};
    result.m_kind = fm.m_kind;

    if (fm.m_kind == LC_StructuredDocKind::Group) {
        LC_StructuredDocGroup group(fm.m_id, state.docTitle());
        group.setParentPageId(fm.m_parent);
        group.setSubtitle(state.docSubtitle());
        group.setDescription(state.leadSummaryText());
        group.setIconPath(fm.m_iconPath);
        group.setHomeMetaText(state.leadHomeMeta());
        group.setSortWeight(fm.m_weight);
        group.setPrimaryKeywords(state.leadKeywords());
        group.setSections(state.sections());
        result.m_group = std::move(group);
    }
    else {
        LC_StructuredDocDescriptor page(fm.m_id, state.docTitle());
        page.setParentPageId(fm.m_parent);
        page.setSubtitle(state.docSubtitle());
        page.setSummary(state.leadSummaryText());
        page.setIconPath(fm.m_iconPath);
        page.setSortWeight(fm.m_weight);
        page.setPrimaryKeywords(state.leadKeywords());
        page.setSections(state.sections());
        result.m_page = std::move(page);
    }
}

bool readUtf8File(const QString& filePath, QByteArray& outUtf8, QStringList* errors) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errors != nullptr) {
            errors->append(QStringLiteral("Failed to open '%1': %2").arg(filePath, file.errorString()));
        }
        return false;
    }
    outUtf8 = file.readAll();
    return true;
}

bool parseInternal(const QByteArray& markdownUtf8, LC_StructuredDocParseResult& result,
                   QStringList* errors, bool allowPartial, const QString& expectedId,
                   const LC_StructuredDocKind* requiredKind) {
    QStringList localErrors;
    LC_FrontmatterData fm;
    QByteArray body;

    const bool fmOk = parseFrontmatter(markdownUtf8, fm, body, localErrors);
    if (fmOk && requiredKind != nullptr && fm.m_kind != *requiredKind) {
        const QString expectedStr = (*requiredKind == LC_StructuredDocKind::Group)
            ? QStringLiteral("group")
            : QStringLiteral("page");
        const QString actualStr = (fm.m_kind == LC_StructuredDocKind::Group)
            ? QStringLiteral("group")
            : QStringLiteral("page");
        localErrors.append(QStringLiteral("Expected 'kind: %1' document, but found '%2'")
                               .arg(expectedStr, actualStr));
    }
    if (!expectedId.isEmpty() && !fm.m_id.isEmpty() && fm.m_id != expectedId) {
        localErrors.append(QStringLiteral("Frontmatter id '%1' does not match expected id '%2'")
                               .arg(fm.m_id, expectedId));
    }

    if (!localErrors.isEmpty()) {
        if (errors != nullptr) {
            errors->append(localErrors);
        }
        return false;
    }

    const QList<LC_BodyChunk> chunks = splitTopLevelChunks(body, localErrors);
    LC_StructuredParserState state(LC_StructuredParserState::Mode::Document, localErrors);
    state.setDocKind(fm.m_kind);

    for (const LC_BodyChunk& chunk : chunks) {
        if (chunk.m_kind == LC_BodyChunk::Kind::Markdown) {
            if (runMd4cParse(chunk.m_utf8, state, MD_FLAG_TABLES) != 0) {
                localErrors.append(QStringLiteral("md4c failed while parsing Markdown document"));
            }
            continue;
        }

        if (!state.hasActiveSection()) {
            localErrors.append(QStringLiteral("Container fence ':::' is not allowed before the first section heading"));
            continue;
        }

        if (chunk.m_kind == LC_BodyChunk::Kind::Media) {
            state.appendExternalBlock(parseMediaChunk(chunk, localErrors));
        }
        else if (chunk.m_kind == LC_BodyChunk::Kind::IconLinks) {
            state.appendExternalBlock(parseIconLinksChunk(chunk, localErrors));
        }
    }

    state.finalizeDocument();

    if (errors != nullptr) {
        errors->append(localErrors);
    }

    if (!localErrors.isEmpty()) {
        if (allowPartial) {
            populateResult(fm, state, result);
        }
        return false;
    }

    populateResult(fm, state, result);
    return true;
}

} // namespace

bool LC_StructuredDocMdParser::parse(const QByteArray& markdownUtf8, LC_StructuredDocParseResult& result,
                                     QStringList* errors, bool allowPartial, const QString& expectedId) {
    return parseInternal(markdownUtf8, result, errors, allowPartial, expectedId, nullptr);
}

bool LC_StructuredDocMdParser::parse(const QString& markdown, LC_StructuredDocParseResult& result,
                                     QStringList* errors, bool allowPartial, const QString& expectedId) {
    return parse(markdown.toUtf8(), result, errors, allowPartial, expectedId);
}

bool LC_StructuredDocMdParser::parseFile(const QString& filePath, LC_StructuredDocParseResult& result,
                                         QStringList* errors, bool allowPartial, const QString& expectedId) {
    QByteArray utf8;
    if (!readUtf8File(filePath, utf8, errors)) {
        return false;
    }
    return parse(utf8, result, errors, allowPartial, expectedId);
}

bool LC_StructuredDocMdParser::parsePage(const QByteArray& markdownUtf8, LC_StructuredDocDescriptor& descriptor,
                                         QStringList* errors, bool allowPartial, const QString& expectedId) {
    const LC_StructuredDocKind requiredKind = LC_StructuredDocKind::Page;
    LC_StructuredDocParseResult result;
    const bool ok = parseInternal(markdownUtf8, result, errors, allowPartial, expectedId, &requiredKind);
    if (ok || (allowPartial && result.isPage() && !result.m_page.id().isEmpty())) {
        descriptor = std::move(result.m_page);
    }
    return ok;
}

bool LC_StructuredDocMdParser::parsePage(const QString& markdown, LC_StructuredDocDescriptor& descriptor,
                                         QStringList* errors, bool allowPartial, const QString& expectedId) {
    return parsePage(markdown.toUtf8(), descriptor, errors, allowPartial, expectedId);
}

bool LC_StructuredDocMdParser::parsePageFile(const QString& filePath, LC_StructuredDocDescriptor& descriptor,
                                             QStringList* errors, bool allowPartial, const QString& expectedId) {
    QByteArray utf8;
    if (!readUtf8File(filePath, utf8, errors)) {
        return false;
    }
    return parsePage(utf8, descriptor, errors, allowPartial, expectedId);
}

bool LC_StructuredDocMdParser::parseGroup(const QByteArray& markdownUtf8, LC_StructuredDocGroup& group,
                                          QStringList* errors, bool allowPartial, const QString& expectedId) {
    const LC_StructuredDocKind requiredKind = LC_StructuredDocKind::Group;
    LC_StructuredDocParseResult result;
    const bool ok = parseInternal(markdownUtf8, result, errors, allowPartial, expectedId, &requiredKind);
    if (ok || (allowPartial && result.isGroup() && !result.m_group.id().isEmpty())) {
        group = std::move(result.m_group);
    }
    return ok;
}

bool LC_StructuredDocMdParser::parseGroup(const QString& markdown, LC_StructuredDocGroup& group,
                                          QStringList* errors, bool allowPartial, const QString& expectedId) {
    return parseGroup(markdown.toUtf8(), group, errors, allowPartial, expectedId);
}

bool LC_StructuredDocMdParser::parseGroupFile(const QString& filePath, LC_StructuredDocGroup& group,
                                              QStringList* errors, bool allowPartial, const QString& expectedId) {
    QByteArray utf8;
    if (!readUtf8File(filePath, utf8, errors)) {
        return false;
    }
    return parseGroup(utf8, group, errors, allowPartial, expectedId);
}
