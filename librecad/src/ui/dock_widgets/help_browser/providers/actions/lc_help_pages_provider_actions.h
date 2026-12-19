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

#ifndef LC_HELP_PAGES_PROVIDER_ACTIONS_H
#define LC_HELP_PAGES_PROVIDER_ACTIONS_H

#include <QString>
#include <QSet>
#include <memory>

#include "lc_help_html_formatter_actions.h"
#include "lc_action_invocation_descriptor.h"
#include "lc_help_browser_widget_options.h"
#include "lc_help_pages_provider.h"
#include "rs.h"

class LC_ActionContext;
class LC_ActionDescriptorHelpLoader;
class QTextCursor;
class LC_HelpPage;

class LC_ActionDescriptor;
class LC_ActionDescriptorRegistryBase;
class LC_ActionGroupDescriptor;
class LC_ActionInvocationResolver;
class LC_HelpBrowserWidget;

class LC_HelpPagesProviderActions : public LC_HelpPagesProvider {
    Q_DECLARE_TR_FUNCTIONS(LC_HelpPagesProviderActions)
public:
    static constexpr bool SHOW_EMPTY_GROUPS = false;

    /*
     * rootParentPageId makes the group pages children of a page another provider owns - the
     * "Tools Reference" book of the structured manual. Derived by the factory from the content
     * constant, never spelled out here. Empty keeps every group a root, which is what the help
     * browser of a build without that book needs.
     */
    explicit LC_HelpPagesProviderActions(LC_ActionDescriptorRegistryBase& registry, std::unique_ptr<LC_ActionInvocationResolver> resolver,
                                         LC_ActionContext* actionContext, const QString& rootParentPageId = QString());
    ~LC_HelpPagesProviderActions() override;

    void populate(LC_HelpBrowserWidget* browser) override;
    bool handleAnchorClicked(const QUrl& url) override;
    QList<LC_HelpHomePageSection> homeSections() const override;
    void onOptionsChanged(const LC_HelpBrowserWidgetOptions& options) override;

    int pdfSortOrder() const override;
    bool ownsPdfPage(const QString& pageId) const override;
    bool isPdfGroupPage(const QString& pageId) const override;
    bool appendPdfSinglePageChunk(const QString& pageId, const QString& parentPageId, const QString& parentTitle,
                                  const LC_HelpExportOptions& pdfOptions, const LC_HelpBrowserWidgetOptions& docsOptions,
                                  const LC_HelpHtmlOptions& htmlOptions, bool breakBefore,
                                  QList<LC_HelpPdfChunk>& outChunks) const override;
    bool appendPdfTreeNodeChunk(const QString& pageId, int depth, const QString& parentPageId, const QString& parentTitle,
                                const LC_HelpExportOptions& pdfOptions, const LC_HelpBrowserWidgetOptions& docsOptions,
                                const LC_HelpHtmlOptions& htmlOptions, bool& hasEmittedContent,
                                QList<LC_HelpPdfChunk>& outChunks) const override;
    bool hasTransientPdfPage() const override;
    QString transientPdfPageLabel() const override;

    static QString groupPageId(const QString& groupId);
    static QString actionPageId(const QString& actionId);
    static QString extractPlainText(const LC_CompoundString& text);

    bool appendTransientPdfChunk(const LC_HelpExportOptions& pdfOptions, const LC_HelpBrowserWidgetOptions& docsOptions,
                                 const LC_HelpHtmlOptions& htmlOptions, bool breakBefore, QList<LC_HelpPdfChunk>& outChunks) const override;

    QString renderHtmlExportPageBody(const QString& pageId, const QString& parentPageId, const QString& parentTitle,
                                     const LC_HelpBrowserWidgetOptions& docsOptions, const LC_HelpHtmlOptions& htmlOptions,
                                     const LC_HelpNavLinks& navLinks) const override;
    QString renderTransientHtmlExportPageBody(const LC_HelpBrowserWidgetOptions& docsOptions, const LC_HelpHtmlOptions& htmlOptions,
                                              const LC_HelpNavLinks& navLinks) const override;

protected:
    virtual LC_ActionInvocationDescriptor resolveInvocation(const LC_ActionDescriptor& descriptor) const;
    virtual bool canTriggerAction(const QString& actionId) const;
    virtual void handleTriggerAction(const QString& actionId);
    virtual void handleCustomizeShortcut(const QString& actionId);
    virtual void handleCustomizeCommand(const QString& actionId);

private:
    void addGroupSubtree(const LC_ActionGroupDescriptor* group, const QString& parentPageId, int& siblingWeight,
                        QSet<QString>& visitedActionIds, const LC_ActionDescriptorHelpLoader& helpLoader);
    void ensureActionHelpLoaded(const QString& actionId, const LC_ActionDescriptorHelpLoader& helpLoader);
    void addActionPage(const LC_ActionDescriptor& descriptor, const QString& parentPageId, int sortWeight);

    void applyHighlightFilterToPage(LC_HelpPage* page, const QString& pageId) const;

    bool isMatchInPrimaryFields(const QString& pageId, const QTextCursor& match) const;
    void refreshSearchIndex();

    QStringList buildActionPrimaryKeywords(const LC_ActionDescriptor& descriptor) const;
    QStringList buildActionSearchKeywords(const LC_ActionDescriptor& descriptor, bool fullContent) const;

    QSet<int> buildInitialCollapsedStatuses(int statusCount) const;
    QStringList buildGroupPrimaryKeywords(const LC_ActionGroupDescriptor& group) const;
    QStringList buildGroupSearchKeywords(const LC_ActionGroupDescriptor& group, bool fullContent) const;
    void renderGroupHtml(const QString& groupId);
    void renderActionHtml(const QString& actionId, bool preserveScroll, const QString& scrollAnchor = QString());
    void renderUndocumentedActionHtml(RS2::ActionType actionType);
    bool showActionByType(RS2::ActionType actionType);

    void handleToggleLink(const QString& toggleCommand);
    bool handleInPageAnchor(const QString& anchor);
    LC_ActionDescriptorRegistryBase& m_registry;
    std::unique_ptr<LC_ActionInvocationResolver> m_resolver;

    QString m_activeActionId;
    RS2::ActionType m_activeUndocumentedType{RS2::ActionNone};
    QSet<int> m_activeCollapsedStatuses;
    QSet<QString> m_attemptedHelpLoadIds;
    bool m_lastSearchFullContent{false};

    LC_ActionContext* m_actionContext{nullptr};
    QString m_rootParentPageId;
};

#endif
