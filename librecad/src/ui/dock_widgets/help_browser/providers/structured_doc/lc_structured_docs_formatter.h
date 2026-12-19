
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

#ifndef LC_STRUCTURED_DOCS_FORMATTER_H
#define LC_STRUCTURED_DOCS_FORMATTER_H

#include <QCoreApplication>
#include <QList>
#include <QPalette>
#include <QString>
#include <QStringList>

#include "lc_help_browser_widget_options.h"
#include "lc_help_html_renderer.h"
#include "lc_structured_doc_descriptor.h"

struct LC_HelpHtmlOptions;
struct LC_HelpNavLinks;
struct LC_HelpBrowserWidgetOptions;

/*
 * A page that hangs under this group in the category tree but is not owned by this registry -
 * an action group page adopted by a book ("group:builtin" under "Tools Reference").
 *
 * The registry cannot answer for it: the page belongs to another provider, and only the browser
 * knows its title and its place among its siblings. The provider gathers the list from the
 * category tree, in tree order, and hands it over. The formatter treats it as a list of links
 * and nothing else.
 */
struct LC_StructuredDocChildLink {
    QString m_pageId;        // full page id, e.g. "group:builtin"
    QString m_title;
    QString m_description;   // may be empty
};

class LC_StructuredDocsFormatter {
    Q_DECLARE_TR_FUNCTIONS(LC_StructuredDocsFormatter)
public:
    static QString sectionAnchorId(const QString& docId, const QString& sectionId);
    /*
     * The anchors the topic page of \a descriptor renders: its page anchor, then one anchor per
     * section that shows a heading. The conditions are the ones renderTopicDocument() applies, and
     * are kept beside it so that a change there cannot silently leave the link validator behind.
     */
    static QStringList topicAnchorIds(const LC_StructuredDocDescriptor& descriptor);
    /*
     * The anchors the guide group page renders. The child lists depend on which of the three
     * lists are non-empty and on whether the author's "topics" section already carries them, so
     * the caller passes the same lists it passes to renderGroupDocument().
     */
    static QStringList groupAnchorIds(const LC_StructuredDocGroup& group,
                                      const QList<const LC_StructuredDocGroup*>& childGroups,
                                      const QList<const LC_StructuredDocDescriptor*>& childDocs,
                                      const QList<LC_StructuredDocChildLink>& externalChildren);
    static QString blockToPlainText(const LC_StructuredDocBlock& block);

    static QString renderDocument(const LC_StructuredDocDescriptor& descriptor,
                                  const QPalette& palette,
                                  const LC_HelpHtmlOptions& htmlOptions,
                                  const LC_HelpBrowserWidgetOptions& docsOptions,
                                  const QString& upHref = QString(),
                                  const QString& upTargetTitle = QString(),
                                  const LC_HelpNavLinks& navLinks = LC_HelpNavLinks{});

    static QString renderBodyFragment(const LC_StructuredDocDescriptor& descriptor,
                                      const LC_HelpHtmlOptions& htmlOptions,
                                      const LC_HelpBrowserWidgetOptions& docsOptions,
                                      const QString& upHref = QString(),
                                      const QString& upTargetTitle = QString(),
                                      const LC_HelpNavLinks& navLinks = LC_HelpNavLinks{},
                                      const QString& pdfBackLinksHtml = QString());

 static QString renderGroupDocument(const LC_StructuredDocGroup& group,
                                       const QList<const LC_StructuredDocGroup*>& childGroups,
                                       const QList<const LC_StructuredDocDescriptor*>& childDocs,
                                       const QPalette& palette,
                                       const LC_HelpHtmlOptions& htmlOptions,
                                       const QString& upHref = QString(),
                                       const QString& upTargetTitle = QString(),
                                       const LC_HelpNavLinks& navLinks = LC_HelpNavLinks{},
                                       const QList<LC_StructuredDocChildLink>& externalChildren = {},
                                       const LC_HelpBrowserWidgetOptions& docsOptions = LC_HelpBrowserWidgetOptions{});

    static QString renderGroupBodyFragment(const LC_StructuredDocGroup& group,
                                           const QList<const LC_StructuredDocGroup*>& childGroups,
                                           const QList<const LC_StructuredDocDescriptor*>& childDocs,
                                           const LC_HelpHtmlOptions& htmlOptions,
                                           const QString& upHref = QString(),
                                           const QString& upTargetTitle = QString(),
                                           const LC_HelpNavLinks& navLinks = LC_HelpNavLinks{},
                                           const QString& pdfBackLinksHtml = QString(),
                                           const QList<LC_StructuredDocChildLink>& externalChildren = {},
                                           const LC_HelpBrowserWidgetOptions& docsOptions = LC_HelpBrowserWidgetOptions{});

private:
    static QString renderGroupChildLists(const LC_StructuredDocGroup& group,
                                         const QList<const LC_StructuredDocGroup*>& childGroups,
                                         const QList<const LC_StructuredDocDescriptor*>& childDocs,
                                         const QList<LC_StructuredDocChildLink>& externalChildren,
                                         const LC_HelpHtmlOptions& htmlOptions,
                                         bool insideTopicsSection);
    static QList<LC_HelpTocEntry> buildGroupTocEntries(const LC_StructuredDocGroup& group,
                                                       const QList<const LC_StructuredDocGroup*>& childGroups,
                                                       const QList<const LC_StructuredDocDescriptor*>& childDocs,
                                                       const QList<LC_StructuredDocChildLink>& externalChildren,
                                                       bool hasTopicsPlaceholder);
    static QString renderBlock(const LC_StructuredDocBlock& block,
                               const LC_HelpHtmlOptions& htmlOptions);
    static QString renderTableBlock(const LC_StructuredDocBlock& block,
                                    const LC_HelpHtmlOptions& htmlOptions);
    static QString renderMediaTextBlock(const LC_StructuredDocBlock& block,
                                        const LC_HelpHtmlOptions& htmlOptions);

    static void appendStepsToPlainParts(QStringList& parts, const QList<LC_NamedDescription>& steps);
    static void appendIconLinkItem(QList<LC_HelpIconListItem>& items,
                                   const QString& href,
                                   const QString& title,
                                   const QString& description,
                                   const QString& iconPath,
                                   int iconPx);
};

#endif
