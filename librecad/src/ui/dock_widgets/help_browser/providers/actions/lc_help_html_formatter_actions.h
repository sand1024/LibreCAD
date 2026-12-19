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

#ifndef LC_ACTION_DOCS_HTML_H
#define LC_ACTION_DOCS_HTML_H

#include <QList>
#include <QString>
#include <functional>

#include "lc_action_descriptor.h"
#include "lc_action_invocation_descriptor.h"
#include "lc_help_html_renderer.h"
#include "lc_help_browser_widget_options.h"
#include "lc_help_export_options.h"
#include "lc_help_pdf_generator.h"

class LC_ActionDescriptor;
class LC_ActionDescriptorRegistryBase;
class LC_ActionGroupDescriptor;

class LC_HelpHtmlFormatterActions {
    Q_DECLARE_TR_FUNCTIONS(LC_HelpHtmlFormatterActions)
public:
    using InvocationResolverFn = std::function<LC_ActionInvocationDescriptor(const LC_ActionDescriptor&)>;

    static QString formatText(const LC_CompoundString& text);
    static QString optionTypeLabel(LC_ActionDescriptorOptionType type);

    static bool isActionVisibleInHelp(const LC_ActionDescriptor& descriptor);
    static int visibleActionsInGroupTreeCount(const LC_ActionDescriptorRegistryBase& registry, const QString& groupId);
    static bool hasVisibleActionsInGroupTree(const LC_ActionDescriptorRegistryBase& registry, const QString& groupId);
    static bool isGroupVisible(const LC_ActionDescriptorRegistryBase& registry, const LC_ActionGroupDescriptor* group,
                               bool showEmptyGroups);
    static QList<const LC_ActionGroupDescriptor*> visibleChildGroups(const LC_ActionDescriptorRegistryBase& registry,
                                                                     const QString& groupId, bool showEmptyGroups);
    static QList<const LC_ActionDescriptor*> sortedActionsInGroup(const LC_ActionDescriptorRegistryBase& registry, const QString& groupId);

    static QString renderGroupDocument(const LC_ActionDescriptorRegistryBase& registry, const LC_ActionGroupDescriptor& group,
                                       const QPalette& palette, const LC_HelpHtmlOptions& htmlOptions,
                                       const LC_HelpBrowserWidgetOptions& actionOptions,
                                       const InvocationResolverFn& invocationResolver = nullptr,
                                       const LC_HelpNavLinks& navLinks = LC_HelpNavLinks{});

    /*
     * Group page without the surrounding document, mirroring
     * renderActionBodyFragment(): the docked browser and the PDF chunks embed the
     * same body instead of duplicating the section order.
     */
    static QString renderGroupBodyFragment(const LC_ActionDescriptorRegistryBase& registry, const LC_ActionGroupDescriptor& group,
                                           const LC_HelpHtmlOptions& htmlOptions, const InvocationResolverFn& invocationResolver = nullptr,
                                           const LC_HelpNavLinks& navLinks = LC_HelpNavLinks{});

    static QString renderActionDocument(const LC_ActionDescriptor& descriptor, const LC_ActionInvocationDescriptor& invocation,
                                        const LC_ActionDescriptorRegistryBase& registry, const QSet<int>& collapsedStatusIndices,
                                        const QPalette& palette, const LC_HelpHtmlOptions& htmlOptions,
                                        const LC_HelpBrowserWidgetOptions& actionOptions, bool canTriggerAction = true,
                                        const LC_HelpNavLinks& navLinks = LC_HelpNavLinks{});

    static QString renderActionBodyFragment(const LC_ActionDescriptor& descriptor, const LC_ActionInvocationDescriptor& invocation,
                                            const LC_ActionDescriptorRegistryBase& registry, const QSet<int>& collapsedStatusIndices,
                                            const LC_HelpHtmlOptions& htmlOptions, const LC_HelpBrowserWidgetOptions& actionOptions,
                                            const QString& pdfBackLinksHtml = QString(), bool canTriggerAction = true,
                                            const LC_HelpNavLinks& navLinks = LC_HelpNavLinks{});

    static QString renderUndocumentedActionDocument(RS2::ActionType actionType, const QString& displayName, const QString& iconPath,
                                                    const LC_ActionInvocationDescriptor& invocation, const QPalette& palette,
                                                    const LC_HelpHtmlOptions& htmlOptions,
                                                    const LC_HelpNavLinks& navLinks = LC_HelpNavLinks{});

    static LC_HelpPdfChunk buildGroupHeaderPdfChunk(const LC_ActionGroupDescriptor& group, int depth, const LC_HelpHtmlOptions& htmlOptions,
                                                    bool breakBefore);

    static LC_HelpPdfChunk buildGroupOverviewPdfChunk(const LC_ActionDescriptorRegistryBase& registry,
                                                      const LC_ActionGroupDescriptor& group, const LC_HelpExportOptions& pdfOptions,
                                                      const LC_HelpHtmlOptions& htmlOptions, const InvocationResolverFn& invocationResolver,
                                                      bool breakBefore);

    static LC_HelpPdfChunk buildActionPdfChunk(const LC_ActionDescriptorRegistryBase& registry, const LC_ActionDescriptor& descriptor,
                                               const LC_ActionInvocationDescriptor& invocation, const LC_HelpExportOptions& pdfOptions,
                                               const LC_HelpBrowserWidgetOptions& actionOptions, const LC_HelpHtmlOptions& htmlOptions,
                                               const QString& parentPageId, const QString& parentTitle, bool breakBefore);

    static LC_HelpPdfChunk buildUndocumentedActionPdfChunk(RS2::ActionType actionType, const LC_HelpExportOptions& pdfOptions,
                                                           const LC_HelpBrowserWidgetOptions& actionOptions,
                                                           const LC_HelpHtmlOptions& htmlOptions, bool breakBefore);

    static QString formatShortcutsHtml(const LC_ActionInvocationDescriptor& invocation);
    static QString formatCommandsHtml(const LC_ActionInvocationDescriptor& invocation);

private:
    static QString formatInvocationBox(const QString& actionId, const LC_ActionInvocationDescriptor& invocation,
                                       const LC_HelpHtmlOptions& htmlOptions);

    static QString formatStatusesSection(const LC_ActionDescriptor& descriptor, const QSet<int>& collapsedStatusIndices,
                                         const LC_HelpHtmlOptions& htmlOptions);
    static QString formatCommandsSection(const LC_ActionDescriptor& descriptor, const LC_HelpHtmlOptions& htmlOptions);
    static QString formatOptionsSection(const LC_ActionDescriptor& descriptor, const LC_HelpHtmlOptions& htmlOptions);

    static QString formatAboutSection(const QString& actionId, const QString& aboutGoal, const QString& aboutUsedFor,
                                      const QString& aboutResults);
    static QString formatHowToSection(const LC_ActionDescriptor& descriptor);
    static QString formatResultsSection(const QString& actionId, const QString& resultsDesc, const QString& resultsFeedback);
    static QString formatTipsSection(const LC_ActionDescriptor& descriptor);
    static QString formatRelatedSection(const QString& actionId, const QList<const LC_ActionDescriptor*>& relatedDescriptors,
                                        const LC_HelpHtmlOptions& htmlOptions);
};

#endif
