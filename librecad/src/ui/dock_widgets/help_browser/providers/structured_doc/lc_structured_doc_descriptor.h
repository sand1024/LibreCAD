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
#ifndef LC_STRUCTURED_DOC_DESCRIPTOR_H
#define LC_STRUCTURED_DOC_DESCRIPTOR_H

#include <QList>
#include <QString>
#include <QStringList>

#include "lc_msg_text.h"

class LC_StructuredDocBlock {
public:
    enum class Kind {
        Paragraphs,
        Bullets,
        Steps,
        KeyValue,
        Table,
        Figure,
        MediaText,
        CodeBlock,
        Notice,
        IconLinks
    };

    enum class MediaPlacement {
        ImageLeft,
        ImageRight
    };

    enum class NoticeKind {
        Generic,
        Note,
        Tip,
        Important,
        Warning
    };

    struct KeyValueItem {
        QString m_label;
        LC_CompoundString m_value;
    };

    struct TableColumn {
        QString m_title;
        bool m_compactWidth{false};
        int m_widthPercent{0};
        bool m_searchableInPrimaryMode{false};
        bool m_allowWrap{false};
    };

    struct IconLinkItem {
        QString m_href;
        QString m_title;
        QString m_iconPath;
        QString m_description;
    };

    LC_StructuredDocBlock() = default;
    explicit LC_StructuredDocBlock(Kind kind);

    Kind kind() const { return m_kind; }
    void setKind(Kind kind) { m_kind = kind; }

    const QList<LC_CompoundString>& paragraphs() const { return m_paragraphs; }
    void setParagraphs(const QList<LC_CompoundString>& paragraphs) { m_paragraphs = paragraphs; }
    void addParagraph(const LC_CompoundString& paragraph) { m_paragraphs.append(paragraph); }

    const QList<LC_CompoundString>& bullets() const { return m_bullets; }
    void setBullets(const QList<LC_CompoundString>& bullets) { m_bullets = bullets; }
    void addBullet(const LC_CompoundString& bullet) { m_bullets.append(bullet); }

    const QList<LC_NamedDescription>& steps() const { return m_steps; }
    void setSteps(const QList<LC_NamedDescription>& steps) { m_steps = steps; }
    void addStep(const LC_NamedDescription& step) { m_steps.append(step); }

    const QList<KeyValueItem>& keyValues() const { return m_keyValues; }
    void setKeyValues(const QList<KeyValueItem>& keyValues) { m_keyValues = keyValues; }
    void addKeyValue(const KeyValueItem& item) { m_keyValues.append(item); }

    const QList<TableColumn>& tableColumns() const { return m_tableColumns; }
    void setTableColumns(const QList<TableColumn>& columns) { m_tableColumns = columns; }

    const QList<QList<LC_CompoundString>>& tableRows() const { return m_tableRows; }
    void setTableRows(const QList<QList<LC_CompoundString>>& rows) { m_tableRows = rows; }

    /*
     * Optional icon per table row, painted inside the first cell before its text.
     *
     * A table cell is a compound string, which the renderer escapes before it reaches the
     * document; an <img> written into a cell would be printed as text. The icon path is therefore
     * carried beside the row instead of inside it, and the formatter prefixes cell 0. The list is
     * kept parallel to m_tableRows: an empty path means "this row has no icon", not "the icons
     * stopped here", so addTableRow() appends to both and the validator compares the two sizes.
     */
    const QStringList& tableRowIcons() const { return m_tableRowIcons; }
    void setTableRowIcons(const QStringList& icons) { m_tableRowIcons = icons; }


    const QList<QStringList>& tableCellIcons() const { return m_tableCellIcons; }
    void setTableCellIcons(const QList<QStringList>& cellIcons) { m_tableCellIcons = cellIcons; }

    void addTableRow(const QList<LC_CompoundString>& row, const QString& iconPath = QString()) {
        m_tableRows.append(row);
        m_tableRowIcons.append(iconPath);
        QStringList cellIcons;
        if (!row.isEmpty()) {
            cellIcons.resize(row.size());
            cellIcons[0] = iconPath;
        }
        m_tableCellIcons.append(std::move(cellIcons));
    }

    void addTableRow(const QList<LC_CompoundString>& row, const QStringList& cellIcons) {
        m_tableRows.append(row);
        m_tableCellIcons.append(cellIcons);
        m_tableRowIcons.append(cellIcons.isEmpty() ? QString() : cellIcons.first());
    }

    const QString& imagePath() const { return m_imagePath; }
    void setImagePath(const QString& path) { m_imagePath = path; }

    const QString& imageAlt() const { return m_imageAlt; }
    void setImageAlt(const QString& alt) { m_imageAlt = alt; }

    const LC_CompoundString& caption() const { return m_caption; }
    void setCaption(const LC_CompoundString& caption) { m_caption = caption; }

    int imageMaxWidthPx() const { return m_imageMaxWidthPx; }
    void setImageMaxWidthPx(int maxWidthPx) { m_imageMaxWidthPx = maxWidthPx; }

    MediaPlacement mediaPlacement() const { return m_mediaPlacement; }
    void setMediaPlacement(MediaPlacement placement) { m_mediaPlacement = placement; }

    int imageColumnPercent() const { return m_imageColumnPercent; }
    void setImageColumnPercent(int percent) { m_imageColumnPercent = percent; }

    const QStringList& codeLines() const { return m_codeLines; }
    void setCodeLines(const QStringList& lines) { m_codeLines = lines; }

    NoticeKind noticeKind() const { return m_noticeKind; }
    void setNoticeKind(NoticeKind kind) { m_noticeKind = kind; }

    const LC_CompoundString& noticeText() const { return m_noticeText; }
    void setNoticeText(const LC_CompoundString& text) { m_noticeText = text; }

    const QList<IconLinkItem>& iconLinks() const { return m_iconLinks; }
    void setIconLinks(const QList<IconLinkItem>& links) { m_iconLinks = links; }
    void addIconLink(const IconLinkItem& link) { m_iconLinks.append(link); }

private:
    Kind m_kind{Kind::Paragraphs};
    QList<LC_CompoundString> m_paragraphs;
    QList<LC_CompoundString> m_bullets;
    QList<LC_NamedDescription> m_steps;
    QList<KeyValueItem> m_keyValues;
    QList<TableColumn> m_tableColumns;
    QList<QList<LC_CompoundString>> m_tableRows;
    QStringList m_tableRowIcons;
    QList<QStringList> m_tableCellIcons;
    QString m_imagePath;
    QString m_imageAlt;
    LC_CompoundString m_caption;
    int m_imageMaxWidthPx{0};
    MediaPlacement m_mediaPlacement{MediaPlacement::ImageLeft};
    int m_imageColumnPercent{40};
    QStringList m_codeLines;
    NoticeKind m_noticeKind{NoticeKind::Generic};
    LC_CompoundString m_noticeText;
    QList<IconLinkItem> m_iconLinks;
};

class LC_StructuredDocSection {
public:
    LC_StructuredDocSection() = default;
    LC_StructuredDocSection(QString id, QString title, int level = 2);

    const QString& id() const { return m_id; }
    void setId(const QString& id) { m_id = id; }

    const QString& title() const { return m_title; }
    void setTitle(const QString& title) { m_title = title; }

    int level() const { return m_level; }
    void setLevel(int level);

    const QString& intro() const { return m_intro; }
    void setIntro(const QString& intro) { m_intro = intro; }

    bool searchableInPrimaryMode() const { return m_searchableInPrimaryMode; }
    void setSearchableInPrimaryMode(bool searchable) { m_searchableInPrimaryMode = searchable; }

    const QList<LC_StructuredDocBlock>& blocks() const { return m_blocks; }
    void setBlocks(const QList<LC_StructuredDocBlock>& blocks) { m_blocks = blocks; }
    void addBlock(const LC_StructuredDocBlock& block) { m_blocks.append(block); }

private:
    QString m_id;
    QString m_title;
    int m_level{2};
    QString m_intro;
    bool m_searchableInPrimaryMode{false};
    QList<LC_StructuredDocBlock> m_blocks;
};

class LC_StructuredDocGroup {
public:
    LC_StructuredDocGroup() = default;
    LC_StructuredDocGroup(QString id, QString title);

    const QString& id() const { return m_id; }
    void setId(const QString& id) { m_id = id; }

    const QString& parentPageId() const { return m_parentPageId; }
    void setParentPageId(const QString& parentPageId) { m_parentPageId = parentPageId; }

    const QString& title() const { return m_title; }
    void setTitle(const QString& title) { m_title = title; }

    const QString& description() const { return m_description; }
    void setDescription(const QString& description) { m_description = description; }

    const QString& iconPath() const { return m_iconPath; }
    void setIconPath(const QString& iconPath) { m_iconPath = iconPath; }

    /*
     * The label the home page prints where "%1 topics" would go. Empty means the count.
     *
     * A group whose children are owned by another provider has no topics of its own, and the
     * home sections are built before the category tree exists, so the real count is not
     * available even in principle: "%1 topics" would print a confident zero. A label is the
     * honest answer there - and a hand-written number would only go stale.
     */
    const QString& homeMetaText() const { return m_homeMetaText; }
    void setHomeMetaText(const QString& homeMetaText) { m_homeMetaText = homeMetaText; }

    int sortWeight() const { return m_sortWeight; }
    void setSortWeight(int weight) { m_sortWeight = weight; }

    const QString& subtitle() const { return m_subtitle; }
    void setSubtitle(const QString& subtitle) { m_subtitle = subtitle; }

    const QStringList& primaryKeywords() const { return m_primaryKeywords; }
    void setPrimaryKeywords(const QStringList& keywords) { m_primaryKeywords = keywords; }

    const QList<LC_StructuredDocSection>& sections() const { return m_sections; }
    void setSections(const QList<LC_StructuredDocSection>& sections) { m_sections = sections; }
    void addSection(const LC_StructuredDocSection& section) { m_sections.append(section); }
private:
    QString m_id;
    QString m_parentPageId;
    QString m_title;
    QString m_subtitle;
    QString m_description;
    QString m_iconPath;
    QString m_homeMetaText;
    QStringList m_primaryKeywords;
    int m_sortWeight{100};
    QList<LC_StructuredDocSection> m_sections;
};

class LC_StructuredDocDescriptor {
public:
    LC_StructuredDocDescriptor() = default;
    LC_StructuredDocDescriptor(QString id, QString title);

    const QString& id() const { return m_id; }
    void setId(const QString& id) { m_id = id; }

    const QString& parentPageId() const { return m_parentPageId; }
    void setParentPageId(const QString& parentPageId) { m_parentPageId = parentPageId; }

    const QString& title() const { return m_title; }
    void setTitle(const QString& title) { m_title = title; }

    const QString& subtitle() const { return m_subtitle; }
    void setSubtitle(const QString& subtitle) { m_subtitle = subtitle; }

    const QString& summary() const { return m_summary; }
    void setSummary(const QString& summary) { m_summary = summary; }

    const QString& iconPath() const { return m_iconPath; }
    void setIconPath(const QString& iconPath) { m_iconPath = iconPath; }

    int sortWeight() const { return m_sortWeight; }
    void setSortWeight(int weight) { m_sortWeight = weight; }

    const QStringList& primaryKeywords() const { return m_primaryKeywords; }
    void setPrimaryKeywords(const QStringList& keywords) { m_primaryKeywords = keywords; }

    const QList<LC_StructuredDocSection>& sections() const { return m_sections; }
    void setSections(const QList<LC_StructuredDocSection>& sections) { m_sections = sections; }
    void addSection(const LC_StructuredDocSection& section) { m_sections.append(section); }


    const QString& description() const { return m_description; }
    void setDescription(const QString& description) { m_description = description; }

private:
    QString m_id;
    QString m_parentPageId;
    QString m_title;
    QString m_subtitle;
    QString m_description;
    QString m_summary;
    QString m_iconPath;
    QString m_homeMetaText;
    int m_sortWeight{100};
    QStringList m_primaryKeywords;
    QList<LC_StructuredDocSection> m_sections;
};

#endif
