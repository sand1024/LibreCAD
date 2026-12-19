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

#include "lc_structured_docs_formatter.h"

#include <algorithm>
#include <QStringList>

#include "lc_help_browser_widget_options.h"
#include "lc_help_html_renderer.h"

namespace {
    QStringList formatRichTextList(const QList<LC_CompoundString>& items, LC_HelpRenderMode mode) {
        QStringList rendered;
        rendered.reserve(items.size());
        for (const LC_CompoundString& item : items) {
            const QString html = LC_HelpHtmlRenderer::formatRichText(item, mode);
            if (!html.isEmpty()) {
                rendered.append(html);
            }
        }
        return rendered;
    }

    QString formatGroupChildHref(const QString& pageId, bool inApp) {
        if (inApp) {
            return QStringLiteral("page:") + pageId;
        }
        return QStringLiteral("#") + LC_HelpHtmlRenderer::pageAnchorId(pageId);
    }

    QStringList formatStepTextList(const QList<LC_NamedDescription>& steps, LC_HelpRenderMode mode) {
        QStringList rendered;
        rendered.reserve(steps.size());
        for (const LC_NamedDescription& step : steps) {
            QString html = QStringLiteral("<strong>%1</strong>").arg(step.name.toHtmlEscaped());
            const QString descHtml = LC_HelpHtmlRenderer::formatRichText(step.description, mode);
            if (!descHtml.isEmpty()) {
                html += QStringLiteral(" &mdash; %1").arg(descHtml);
            }
            rendered.append(std::move(html));
        }
        return rendered;
    }

    LC_HelpNoticeKind toRendererNoticeKind(LC_StructuredDocBlock::NoticeKind kind) {
        switch (kind) {
            case LC_StructuredDocBlock::NoticeKind::Note: {
                return LC_HelpNoticeKind::Note;
            }
            case LC_StructuredDocBlock::NoticeKind::Tip: {
                return LC_HelpNoticeKind::Tip;
            }
            case LC_StructuredDocBlock::NoticeKind::Important: {
                return LC_HelpNoticeKind::Important;
            }
            case LC_StructuredDocBlock::NoticeKind::Warning: {
                return LC_HelpNoticeKind::Warning;
            }
            case LC_StructuredDocBlock::NoticeKind::Generic: {
                break;
            }
        }
        return LC_HelpNoticeKind::Generic;
    }
}

QString LC_StructuredDocsFormatter::sectionAnchorId(const QString& docId, const QString& sectionId) {
    const QString safeSection = sectionId.isEmpty() ? QStringLiteral("section") : sectionId;
    if (docId.isEmpty()) {
        return safeSection;
    }
    return QStringLiteral("%1-sec-%2").arg(docId, safeSection);
}

QStringList LC_StructuredDocsFormatter::topicAnchorIds(const LC_StructuredDocDescriptor& descriptor) {
    const QString docId = descriptor.id();
    QStringList anchors;
    anchors.append(LC_HelpHtmlRenderer::pageAnchorId(QStringLiteral("topic:") + docId));

    for (const LC_StructuredDocSection& section : descriptor.sections()) {
        // A section without title and intro renders no heading, and so carries no anchor.
        if (!section.title().isEmpty() || !section.intro().isEmpty()) {
            anchors.append(sectionAnchorId(docId, section.id()));
        }
    }
    return anchors;
}

QStringList LC_StructuredDocsFormatter::groupAnchorIds(const LC_StructuredDocGroup& group,
                                                       const QList<const LC_StructuredDocGroup*>& childGroups,
                                                       const QList<const LC_StructuredDocDescriptor*>& childDocs,
                                                       const QList<LC_StructuredDocChildLink>& externalChildren) {
    const QString groupId = group.id();
    QStringList anchors;
    anchors.append(LC_HelpHtmlRenderer::pageAnchorId(QStringLiteral("guide-group:") + groupId));

    bool hasTopicsPlaceholder = false;
    for (const LC_StructuredDocSection& section : group.sections()) {
        if (section.id() == QStringLiteral("topics")) {
            hasTopicsPlaceholder = true;
        }
        if (!section.title().isEmpty() || !section.intro().isEmpty()) {
            anchors.append(sectionAnchorId(groupId, section.id()));
        }
    }

    /*
     * The child lists render either inside the author's "topics" section or after every section.
     * Inside it, the per-category headings are dropped when one list is all there is, because the
     * section heading already names it - the same two branches renderGroupBodyFragment() takes.
     */
    const int nonEmptyCategories = (!childGroups.isEmpty() ? 1 : 0)
        + (!externalChildren.isEmpty() ? 1 : 0)
        + (!childDocs.isEmpty() ? 1 : 0);
    const bool hasChildren = nonEmptyCategories > 0;
    const bool insideTopicsSection = hasTopicsPlaceholder && hasChildren;
    const bool emitCategoryHeadings = hasChildren && (!insideTopicsSection || nonEmptyCategories > 1);
    if (emitCategoryHeadings) {
        if (!childGroups.isEmpty()) {
            anchors.append(QStringLiteral("guide-group-%1-subgroups").arg(groupId));
        }
        if (!externalChildren.isEmpty()) {
            anchors.append(QStringLiteral("guide-group-%1-contents").arg(groupId));
        }
        if (!childDocs.isEmpty()) {
            anchors.append(QStringLiteral("guide-group-%1-topics").arg(groupId));
        }
    }
    return anchors;
}

QString LC_StructuredDocsFormatter::blockToPlainText(const LC_StructuredDocBlock& block) {
    QStringList parts;

    auto appendText = [&parts](const LC_CompoundString& text) {
        const QString plain = text.toPlainText().trimmed();
        if (!plain.isEmpty()) {
            parts.append(plain);
        }
    };

    switch (block.kind()) {
        case LC_StructuredDocBlock::Kind::Paragraphs: {
            for (const LC_CompoundString& p : block.paragraphs()) {
                appendText(p);
            }
            break;
        }
        case LC_StructuredDocBlock::Kind::Bullets: {
            for (const LC_CompoundString& b : block.bullets()) {
                appendText(b);
            }
            break;
        }
        case LC_StructuredDocBlock::Kind::Steps: {
            appendStepsToPlainParts(parts, block.steps());
            break;
        }
        case LC_StructuredDocBlock::Kind::KeyValue: {
            for (const auto& item : block.keyValues()) {
                if (!item.m_label.isEmpty()) {
                    parts.append(item.m_label);
                }
                appendText(item.m_value);
            }
            break;
        }
        case LC_StructuredDocBlock::Kind::Table: {
            for (const auto& col : block.tableColumns()) {
                if (!col.m_title.isEmpty()) {
                    parts.append(col.m_title);
                }
            }
            for (const auto& row : block.tableRows()) {
                for (const LC_CompoundString& cell : row) {
                    appendText(cell);
                }
            }
            break;
        }
        case LC_StructuredDocBlock::Kind::Figure: {
            appendText(block.caption());
            break;
        }
        case LC_StructuredDocBlock::Kind::MediaText: {
            for (const LC_CompoundString& p : block.paragraphs()) {
                appendText(p);
            }
            for (const LC_CompoundString& b : block.bullets()) {
                appendText(b);
            }
            appendStepsToPlainParts(parts, block.steps());
            appendText(block.caption());
            break;
        }
        case LC_StructuredDocBlock::Kind::CodeBlock: {
            for (const QString& line : block.codeLines()) {
                if (!line.trimmed().isEmpty()) {
                    parts.append(line);
                }
            }
            appendText(block.caption());
            break;
        }
        case LC_StructuredDocBlock::Kind::Notice: {
            appendText(block.noticeText());
            break;
        }
        case LC_StructuredDocBlock::Kind::IconLinks: {
            for (const auto& link : block.iconLinks()) {
                if (!link.m_title.isEmpty()) {
                    parts.append(link.m_title);
                }
                if (!link.m_description.isEmpty()) {
                    parts.append(link.m_description);
                }
            }
            break;
        }
    }

    return parts.join(QLatin1Char(' '));
}

QString LC_StructuredDocsFormatter::renderDocument(const LC_StructuredDocDescriptor& descriptor,
                                                   const QPalette& palette,
                                                   const LC_HelpHtmlOptions& htmlOptions,
                                                   const LC_HelpBrowserWidgetOptions& docsOptions,
                                                   const QString& upHref,
                                                   const QString& upTargetTitle,
                                                   const LC_HelpNavLinks& navLinks) {
    const QString body = renderBodyFragment(
        descriptor,
        htmlOptions,
        docsOptions,
        upHref,
        upTargetTitle,
        navLinks);
    return LC_HelpHtmlRenderer::wrapStyledInAppDocument(
        descriptor.title(),
        body,
        palette,
        htmlOptions);
}

QString LC_StructuredDocsFormatter::renderBodyFragment(const LC_StructuredDocDescriptor& descriptor,
                                                       const LC_HelpHtmlOptions& htmlOptions,
                                                       const LC_HelpBrowserWidgetOptions& docsOptions,
                                                       const QString& upHref,
                                                       const QString& upTargetTitle,
                                                       const LC_HelpNavLinks& navLinks,
                                                       const QString& pdfBackLinksHtml) {
    const bool inApp = (htmlOptions.m_mode == LC_HelpRenderMode::InApp);
    const bool hierarchicalLinks = htmlOptions.usesHierarchicalLinks();
    const QString docId = descriptor.id();
    const QString topicAnchor = LC_HelpHtmlRenderer::pageAnchorId(QStringLiteral("topic:") + docId);
    const QString subtitleHtml = descriptor.subtitle().isEmpty()
                                     ? QString()
                                     : QStringLiteral("<div class=\"doc-action-id\">%1</div>")
                                           .arg(descriptor.subtitle().toHtmlEscaped());
    const QString backlinkHtml = (inApp || htmlOptions.m_includePdfNavLinks)
                                     ? LC_HelpHtmlRenderer::renderBacklinkHtml(upHref, upTargetTitle)
                                     : QString();


    QString body;
    if (inApp || htmlOptions.m_multiPageHtml) {
        body += LC_HelpHtmlRenderer::renderPageAnchor(topicAnchor);
    }
    body += LC_HelpHtmlRenderer::renderHeader(
        descriptor.iconPath(),
        LC_HelpHtmlRenderer::headerIconSizePx(htmlOptions),
        descriptor.title(),
        subtitleHtml,
        QString(),
        backlinkHtml);

    if (!descriptor.summary().isEmpty()) {
        body += QStringLiteral("<p class=\"doc-summary\">%1</p>")
                    .arg(descriptor.summary().toHtmlEscaped());
    }

    const QList<LC_StructuredDocSection>& sections = descriptor.sections();
    if (docsOptions.m_includeToc && !sections.isEmpty()) {
        QList<LC_HelpTocEntry> tocEntries;
        tocEntries.reserve(sections.size());
        for (const LC_StructuredDocSection& section : sections) {
            if (section.title().isEmpty()) {
                continue;
            }
            tocEntries.append({
                sectionAnchorId(docId, section.id()),
                section.title(),
                std::clamp(section.level(), 2, 3)
            });
        }
        body += LC_HelpHtmlRenderer::renderToc(tr("Contents"), tocEntries);
    }

    for (const LC_StructuredDocSection& section : sections) {
        const QString anchor = sectionAnchorId(docId, section.id());
        if (!section.title().isEmpty() || !section.intro().isEmpty()) {
            body += LC_HelpHtmlRenderer::renderSectionStart(
                anchor,
                section.title(),
                section.intro(),
                std::clamp(section.level(), 2, 3));
        }
        for (const LC_StructuredDocBlock& block : section.blocks()) {
            body += renderBlock(block, htmlOptions);
        }
    }

    body += LC_HelpHtmlRenderer::renderFooterNav(pdfBackLinksHtml, htmlOptions, navLinks);
    return body;
}

QString LC_StructuredDocsFormatter::renderGroupDocument(const LC_StructuredDocGroup& group,
                                                        const QList<const LC_StructuredDocGroup*>& childGroups,
                                                        const QList<const LC_StructuredDocDescriptor*>& childDocs,
                                                        const QPalette& palette,
                                                        const LC_HelpHtmlOptions& htmlOptions,
                                                        const QString& upHref,
                                                        const QString& upTargetTitle,
                                                        const LC_HelpNavLinks& navLinks,
                                                        const QList<LC_StructuredDocChildLink>& externalChildren,
                                                        const LC_HelpBrowserWidgetOptions& docsOptions) {
    const QString body = renderGroupBodyFragment(
        group,
        childGroups,
        childDocs,
        htmlOptions,
        upHref,
        upTargetTitle,
        navLinks,
        QString(),
        externalChildren,
        docsOptions);
    return LC_HelpHtmlRenderer::wrapStyledInAppDocument(group.title(), body, palette, htmlOptions);
}

QList<LC_HelpTocEntry> LC_StructuredDocsFormatter::buildGroupTocEntries(
    const LC_StructuredDocGroup& group,
    const QList<const LC_StructuredDocGroup*>& childGroups,
    const QList<const LC_StructuredDocDescriptor*>& childDocs,
    const QList<LC_StructuredDocChildLink>& externalChildren,
    bool hasTopicsPlaceholder) {
    QList<LC_HelpTocEntry> tocEntries;
    const QList<LC_StructuredDocSection>& sections = group.sections();
    tocEntries.reserve(sections.size() + 3);

    for (const LC_StructuredDocSection& section : sections) {
        if (section.title().isEmpty()) {
            continue;
        }
        tocEntries.append({
            sectionAnchorId(group.id(), section.id()),
            section.title(),
            std::clamp(section.level(), 2, 3)
        });
    }

    if (!hasTopicsPlaceholder) {
        if (!childGroups.isEmpty()) {
            tocEntries.append({QStringLiteral("guide-group-%1-subgroups").arg(group.id()), tr("Subsections"), 2});
        }
        if (!externalChildren.isEmpty()) {
            tocEntries.append({QStringLiteral("guide-group-%1-contents").arg(group.id()), tr("Contents"), 2});
        }
        if (!childDocs.isEmpty()) {
            tocEntries.append({QStringLiteral("guide-group-%1-topics").arg(group.id()), tr("Topics"), 2});
        }
    }

    return tocEntries;
}

QString LC_StructuredDocsFormatter::renderGroupChildLists(const LC_StructuredDocGroup& group,
                                                            const QList<const LC_StructuredDocGroup*>& childGroups,
                                                            const QList<const LC_StructuredDocDescriptor*>& childDocs,
                                                            const QList<LC_StructuredDocChildLink>& externalChildren,
                                                            const LC_HelpHtmlOptions& htmlOptions,
                                                            bool insideTopicsSection) {
    const bool hierarchicalLinks = htmlOptions.usesHierarchicalLinks();
    const int iconPx = LC_HelpHtmlRenderer::inlineIconSizePx(htmlOptions);
    const int nonEmptyCategories = (!childGroups.isEmpty() ? 1 : 0)
        + (!externalChildren.isEmpty() ? 1 : 0)
        + (!childDocs.isEmpty() ? 1 : 0);
    const bool emitCategoryHeadings = !insideTopicsSection || nonEmptyCategories > 1;
    const int headingLevel = insideTopicsSection ? 3 : 2;

    QString html;

    if (!childGroups.isEmpty()) {
        if (emitCategoryHeadings) {
            html += LC_HelpHtmlRenderer::renderSectionStart(
                QStringLiteral("guide-group-%1-subgroups").arg(group.id()),
                tr("Subsections"),
                QString(),
                headingLevel);
        }

        QList<LC_HelpIconListItem> items;
        items.reserve(childGroups.size());
        for (const LC_StructuredDocGroup* child : childGroups) {
            if (child == nullptr) {
                continue;
            }
            const QString pageId = QStringLiteral("guide-group:") + child->id();
            const QString href = formatGroupChildHref(pageId, hierarchicalLinks);
            QString content = QStringLiteral("<a href=\"%1\"><strong>%2</strong></a>")
                                  .arg(href.toHtmlEscaped(), child->title().toHtmlEscaped());
            if (!child->description().isEmpty()) {
                content += QStringLiteral(" &mdash; %1").arg(child->description().toHtmlEscaped());
            }
            items.append({child->iconPath(), iconPx, content});
        }
        html += LC_HelpHtmlRenderer::renderIconList(items, false);
    }

    if (!externalChildren.isEmpty()) {
        if (emitCategoryHeadings) {
            html += LC_HelpHtmlRenderer::renderSectionStart(
                QStringLiteral("guide-group-%1-contents").arg(group.id()),
                tr("Contents"),
                QString(),
                headingLevel);
        }

        QList<LC_HelpIconListItem> items;
        items.reserve(externalChildren.size());
        for (const LC_StructuredDocChildLink& child : externalChildren) {
            const QString href = formatGroupChildHref(child.m_pageId, hierarchicalLinks);
            QString content = QStringLiteral("<a href=\"%1\"><strong>%2</strong></a>")
                                  .arg(href.toHtmlEscaped(), child.m_title.toHtmlEscaped());
            if (!child.m_description.isEmpty()) {
                content += QStringLiteral(" &mdash; %1").arg(child.m_description.toHtmlEscaped());
            }
            items.append({QString(), iconPx, content});
        }
        html += LC_HelpHtmlRenderer::renderIconList(items, false);
    }

    if (!childDocs.isEmpty()) {
        if (emitCategoryHeadings) {
            html += LC_HelpHtmlRenderer::renderSectionStart(
                QStringLiteral("guide-group-%1-topics").arg(group.id()),
                tr("Topics"),
                QString(),
                headingLevel);
        }

        QList<LC_HelpIconListItem> items;
        items.reserve(childDocs.size());
        for (const LC_StructuredDocDescriptor* doc : childDocs) {
            if (doc == nullptr) {
                continue;
            }
            const QString pageId = QStringLiteral("topic:") + doc->id();
            const QString href = formatGroupChildHref(pageId, hierarchicalLinks);
            QString content = QStringLiteral("<a href=\"%1\"><strong>%2</strong></a>")
                                  .arg(href.toHtmlEscaped(), doc->title().toHtmlEscaped());
            if (!doc->summary().isEmpty()) {
                content += QStringLiteral(" &mdash; %1").arg(doc->summary().toHtmlEscaped());
            }
            items.append({doc->iconPath(), iconPx, content});
        }
        html += LC_HelpHtmlRenderer::renderIconList(items, false);
    }

    return html;
}

QString LC_StructuredDocsFormatter::renderGroupBodyFragment(const LC_StructuredDocGroup& group,
                                                            const QList<const LC_StructuredDocGroup*>& childGroups,
                                                            const QList<const LC_StructuredDocDescriptor*>& childDocs,
                                                            const LC_HelpHtmlOptions& htmlOptions,
                                                            const QString& upHref,
                                                            const QString& upTargetTitle,
                                                            const LC_HelpNavLinks& navLinks,
                                                            const QString& pdfBackLinksHtml,
                                                            const QList<LC_StructuredDocChildLink>& externalChildren,
                                                            const LC_HelpBrowserWidgetOptions& docsOptions) {
    const bool inApp = (htmlOptions.m_mode == LC_HelpRenderMode::InApp);
    const bool hierarchicalLinks = htmlOptions.usesHierarchicalLinks();
    const int topicCount = static_cast<int>(childGroups.size() + childDocs.size() + externalChildren.size());
    const QString groupAnchor = LC_HelpHtmlRenderer::pageAnchorId(QStringLiteral("guide-group:") + group.id());
    const QList<LC_StructuredDocSection>& sections = group.sections();
    const bool hasChildren = !childGroups.isEmpty() || !childDocs.isEmpty() || !externalChildren.isEmpty();

    const QString subtitleText = !group.subtitle().isEmpty()
        ? group.subtitle()
        : ((hasChildren || sections.isEmpty()) ? tr("%1 topics").arg(topicCount) : QString());
    const QString subtitleHtml = subtitleText.isEmpty()
        ? QString()
        : QStringLiteral("<div class=\"doc-action-id\">%1</div>").arg(subtitleText.toHtmlEscaped());

    QString body;
    if (inApp || htmlOptions.m_multiPageHtml) {
        body += LC_HelpHtmlRenderer::renderPageAnchor(groupAnchor);
    }
    body += LC_HelpHtmlRenderer::renderHeader(
        group.iconPath(),
        LC_HelpHtmlRenderer::headerIconSizePx(htmlOptions),
        group.title(),
        subtitleHtml,
        QString(),
        (inApp || htmlOptions.m_includePdfNavLinks)
            ? LC_HelpHtmlRenderer::renderBacklinkHtml(upHref, upTargetTitle)
            : QString());

    if (!group.description().isEmpty()) {
        body += QStringLiteral("<p class=\"doc-summary\">%1</p>")
                    .arg(group.description().toHtmlEscaped());
    }

    bool hasTopicsPlaceholder = false;
    for (const LC_StructuredDocSection& section : sections) {
        if (section.id() == QStringLiteral("topics")) {
            hasTopicsPlaceholder = true;
            break;
        }
    }

    if (docsOptions.m_includeToc && !sections.isEmpty()) {
        const QList<LC_HelpTocEntry> tocEntries = buildGroupTocEntries(
            group, childGroups, childDocs, externalChildren, hasTopicsPlaceholder);
        if (!tocEntries.isEmpty()) {
            body += LC_HelpHtmlRenderer::renderToc(tr("Contents"), tocEntries);
        }
    }

    if (!hasChildren && sections.isEmpty()) {
        body += LC_HelpHtmlRenderer::renderNotice(tr("No guide topics are registered in this section yet."));
    }

    for (const LC_StructuredDocSection& section : sections) {
        const QString anchor = sectionAnchorId(group.id(), section.id());
        if (!section.title().isEmpty() || !section.intro().isEmpty()) {
            body += LC_HelpHtmlRenderer::renderSectionStart(
                anchor,
                section.title(),
                section.intro(),
                std::clamp(section.level(), 2, 3));
        }
        for (const LC_StructuredDocBlock& block : section.blocks()) {
            body += renderBlock(block, htmlOptions);
        }
        if (section.id() == QStringLiteral("topics") && hasChildren) {
            body += renderGroupChildLists(
                group, childGroups, childDocs, externalChildren, htmlOptions, true);
        }
    }

    if (!hasTopicsPlaceholder && hasChildren) {
        body += renderGroupChildLists(
            group, childGroups, childDocs, externalChildren, htmlOptions, false);
    }

    if (!pdfBackLinksHtml.isEmpty()) {
        body += pdfBackLinksHtml;
    }
    if (inApp || (hierarchicalLinks && htmlOptions.m_includePdfNavLinks)) {
        body += LC_HelpHtmlRenderer::renderBottomNav(navLinks);
    }
    return body;
}


QString LC_StructuredDocsFormatter::renderBlock(const LC_StructuredDocBlock& block,
                                                const LC_HelpHtmlOptions& htmlOptions) {
    const LC_HelpRenderMode mode = htmlOptions.usesHierarchicalLinks()
                                       ? LC_HelpRenderMode::InApp
                                       : htmlOptions.m_mode;

    switch (block.kind()) {
        case LC_StructuredDocBlock::Kind::Paragraphs: {
            return LC_HelpHtmlRenderer::renderParagraphs(formatRichTextList(block.paragraphs(), mode));
        }
        case LC_StructuredDocBlock::Kind::Bullets: {
            return LC_HelpHtmlRenderer::renderBulletList(formatRichTextList(block.bullets(), mode), false);
        }
        case LC_StructuredDocBlock::Kind::Steps: {
            return LC_HelpHtmlRenderer::renderStepList(formatStepTextList(block.steps(), mode));
        }
        case LC_StructuredDocBlock::Kind::KeyValue: {
            QList<LC_HelpKeyValueRow> rows;
            rows.reserve(block.keyValues().size());
            for (const auto& item : block.keyValues()) {
                rows.append({
                    item.m_label.toHtmlEscaped(),
                    LC_HelpHtmlRenderer::formatRichText(item.m_value, mode),
                    QString()
                });
            }
            return LC_HelpHtmlRenderer::renderKeyValueBox(
                QStringLiteral("doc-invocation"),
                rows,
                htmlOptions.m_compactLayout);
        }
        case LC_StructuredDocBlock::Kind::Table: {
            return renderTableBlock(block, htmlOptions);
        }
        case LC_StructuredDocBlock::Kind::Figure: {
            return LC_HelpHtmlRenderer::renderFigure(
                block.imagePath(),
                block.imageAlt(),
                block.caption(),
                block.imageMaxWidthPx(),
                htmlOptions.m_maxImageWidthPx,
                mode);
        }
        case LC_StructuredDocBlock::Kind::MediaText: {
            return renderMediaTextBlock(block, htmlOptions);
        }
        case LC_StructuredDocBlock::Kind::CodeBlock: {
            QString html = LC_HelpHtmlRenderer::renderCodeBlock(block.codeLines().join(QLatin1Char('\n')));
            if (!block.caption().isEmpty()) {
                html += QStringLiteral("<div class=\"doc-figure-caption\">%1</div>")
                            .arg(LC_HelpHtmlRenderer::formatRichText(block.caption(), mode));
            }
            return html;
        }
        case LC_StructuredDocBlock::Kind::Notice: {
            return LC_HelpHtmlRenderer::renderNoticeBox(
                toRendererNoticeKind(block.noticeKind()),
                LC_HelpHtmlRenderer::formatRichText(block.noticeText(), mode));
        }
        case LC_StructuredDocBlock::Kind::IconLinks: {
            const int iconPx = LC_HelpHtmlRenderer::inlineIconSizePx(htmlOptions);
            QList<LC_HelpIconListItem> items;
            items.reserve(block.iconLinks().size());
            for (const auto& link : block.iconLinks()) {
                const QString href = LC_HelpHtmlRenderer::formatRawHref(link.m_href, mode);
                appendIconLinkItem(items, href, link.m_title, link.m_description,link.m_iconPath, iconPx);
            }
            return LC_HelpHtmlRenderer::renderIconList(items, false);
        }
    }

    return QString();
}

QString LC_StructuredDocsFormatter::renderTableBlock(const LC_StructuredDocBlock& block,
                                                     const LC_HelpHtmlOptions& htmlOptions) {
    const LC_HelpRenderMode mode = htmlOptions.usesHierarchicalLinks()
                                       ? LC_HelpRenderMode::InApp
                                       : htmlOptions.m_mode;
    const auto& srcCols = block.tableColumns();
    const auto& srcRows = block.tableRows();
    if (srcRows.isEmpty()) {
        return QString();
    }

    QList<LC_HelpTableColumn> columns;
    columns.reserve(srcCols.size());
    bool hasExplicitColumnSizing = false;
    for (const auto& col : srcCols) {
        if (col.m_compactWidth || col.m_widthPercent > 0) {
            hasExplicitColumnSizing = true;
        }
        columns.append({col.m_title.toHtmlEscaped(), col.m_compactWidth, col.m_widthPercent});
    }

    if (!hasExplicitColumnSizing && columns.size() >= 2) {
        switch (htmlOptions.m_tableColumnWidthPolicy) {
            case LC_HelpTableColumnWidthPolicy::ExplicitOnly: {
                break;
            }
            case LC_HelpTableColumnWidthPolicy::AutoCompactLeading: {
                for (qsizetype i = 0; i < columns.size() - 1; ++i) {
                    if (!srcCols.at(i).m_allowWrap) {
                        columns[i].m_compactWidth = true;
                    }
                }
                break;
            }
            case LC_HelpTableColumnWidthPolicy::AutoExpandLastColumn: {
                columns.last().m_widthPercent = 100;
                break;
            }
        }
    }

    QList<LC_HelpTableRow> rows;
    rows.reserve(srcRows.size());
    const QStringList& srcIcons = block.tableRowIcons();
    const QList<QStringList>& srcCellIcons = block.tableCellIcons();
    const int inlineIconPx = LC_HelpHtmlRenderer::inlineIconSizePx(htmlOptions);
    for (int r = 0; r < static_cast<int>(srcRows.size()); ++r) {
        const QList<LC_CompoundString>& srcRow = srcRows.at(r);
        const QStringList rowCellIcons = (r < static_cast<int>(srcCellIcons.size()))
                                             ? srcCellIcons.at(r)
                                             : QStringList{};
        const QString fallbackRowIcon = (r < static_cast<int>(srcIcons.size()))
                                            ? srcIcons.at(r)
                                            : QString();
        LC_HelpTableRow row;
        row.m_cellsHtml.reserve(srcRow.size());
        for (int c = 0; c < static_cast<int>(srcRow.size()); ++c) {
            QString cellHtml = LC_HelpHtmlRenderer::formatRichText(srcRow.at(c), mode);
            QString cellIcon;
            if (c < static_cast<int>(rowCellIcons.size())) {
                cellIcon = rowCellIcons.at(c);
            }
            else if (c == 0) {
                cellIcon = fallbackRowIcon;
            }
            if (!cellIcon.isEmpty()) {
                cellHtml.prepend(LC_HelpHtmlRenderer::renderInlineIcon(cellIcon, inlineIconPx));
            }
            row.m_cellsHtml.append(cellHtml);
        }
        if (!row.m_cellsHtml.isEmpty()) {
            row.m_stackedTitleHtml = QStringLiteral("<strong>%1</strong>").arg(row.m_cellsHtml.at(0));
            QStringList extraMeta;
            QStringList extraBody;
            for (int c = 1; c < static_cast<int>(row.m_cellsHtml.size()); ++c) {
                const QString& cellHtml = row.m_cellsHtml.at(c);
                if (cellHtml.isEmpty()) {
                    continue;
                }
                const QString colTitle = (c < static_cast<int>(srcCols.size()))
                                             ? srcCols.at(c).m_title
                                             : QString();
                const QString prefix = colTitle.isEmpty()
                                           ? QString()
                                           : QStringLiteral("<strong>%1:</strong> ").arg(colTitle.toHtmlEscaped());
                if (c < static_cast<int>(srcCols.size()) && srcCols.at(c).m_compactWidth) {
                    extraMeta.append(prefix + cellHtml);
                }
                else {
                    extraBody.append(QStringLiteral("<div class=\"stacked-block\">%1%2</div>").arg(prefix, cellHtml));
                }
            }
            if (!extraMeta.isEmpty()) {
                row.m_stackedMetaHtml = QStringLiteral("<div class=\"stacked-meta\">%1</div>")
                                            .arg(extraMeta.join(QStringLiteral(" | ")));
            }
            if (!extraBody.isEmpty()) {
                row.m_stackedBodyHtml = extraBody.join(QString());
            }
        }
        rows.append(std::move(row));
    }

    return LC_HelpHtmlRenderer::renderDataTable(
        QStringLiteral("data-table"),
        columns,
        rows,
        htmlOptions.m_compactLayout);
}

QString LC_StructuredDocsFormatter::renderMediaTextBlock(const LC_StructuredDocBlock& block,
                                                         const LC_HelpHtmlOptions& htmlOptions) {
    const LC_HelpRenderMode mode = htmlOptions.usesHierarchicalLinks()
                                       ? LC_HelpRenderMode::InApp
                                       : htmlOptions.m_mode;
    QString textColumnHtml;
    textColumnHtml += LC_HelpHtmlRenderer::renderParagraphs(formatRichTextList(block.paragraphs(), mode));
    textColumnHtml += LC_HelpHtmlRenderer::renderBulletList(formatRichTextList(block.bullets(), mode), false);
    textColumnHtml += LC_HelpHtmlRenderer::renderStepList(formatStepTextList(block.steps(), mode));

    LC_HelpMediaBlock media;
    media.m_side = (block.mediaPlacement() == LC_StructuredDocBlock::MediaPlacement::ImageRight)
                       ? LC_HelpMediaSide::ImageRight
                       : LC_HelpMediaSide::ImageLeft;
    media.m_imagePath = block.imagePath();
    media.m_imageAlt = block.imageAlt();
    media.m_caption = block.caption();
    media.m_imageMaxWidthPx = block.imageMaxWidthPx();
    media.m_containerMaxWidthPx = htmlOptions.m_maxImageWidthPx;
    media.m_imageColumnPercent = block.imageColumnPercent();
    media.m_textColumnHtml = textColumnHtml;

    return LC_HelpHtmlRenderer::renderMediaTextBlock(
        media,
        htmlOptions.m_compactLayout,
        mode);
}

void LC_StructuredDocsFormatter::appendStepsToPlainParts(QStringList& parts,
                                                         const QList<LC_NamedDescription>& steps) {
    for (const LC_NamedDescription& s : steps) {
        if (!s.name.isEmpty()) {
            parts.append(s.name);
        }
        const QString plain = s.description.toPlainText().trimmed();
        if (!plain.isEmpty()) {
            parts.append(plain);
        }
    }
}

void LC_StructuredDocsFormatter::appendIconLinkItem(QList<LC_HelpIconListItem>& items,
                                                    const QString& href,
                                                    const QString& title,
                                                    const QString& description,
                                                    const QString& iconPath,
                                                    int iconPx) {
    QString content = QStringLiteral("<a href=\"%1\"><strong>%2</strong></a>")
                          .arg(href.toHtmlEscaped(), title.toHtmlEscaped());
    if (!description.isEmpty()) {
        content += QStringLiteral(" &mdash; %1").arg(description.toHtmlEscaped());
    }
    items.append({iconPath, iconPx, content});
}
