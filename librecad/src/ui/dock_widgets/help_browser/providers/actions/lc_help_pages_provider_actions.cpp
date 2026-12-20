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

#include "lc_help_pages_provider_actions.h"
#include <memory>
#include <QApplication>
#include <QDate>
#include <QIcon>
#include <QList>
#include <QLocale>
#include <qtexttable.h>
#include <QUrl>

#include "lc_actioncontext.h"
#include "lc_category_browser_widget.h"
#include "lc_category_page_interface.h"
#include "lc_action_descriptor.h"
#include "lc_action_descriptor_help_loader.h"
#include "lc_action_descriptor_registry_base.h"
#include "lc_action_group_descriptor.h"
#include "lc_action_invocation_resolver.h"
#include "lc_help_browser_widget.h"
#include "lc_help_page.h"
#include "lc_help_pdf_generator.h"
#include "lc_help_export_options.h"
#include "lc_settings_manager_customization.h"
#include "rs_debug.h"
#include "rs_graphicview.h"
#include "rs_system.h"

LC_HelpPagesProviderActions::~LC_HelpPagesProviderActions() = default;

LC_HelpPagesProviderActions::LC_HelpPagesProviderActions(LC_ActionDescriptorRegistryBase& registry,
                                                         std::unique_ptr<LC_ActionInvocationResolver> resolver,
                                                         LC_ActionContext* actionContext,
                                                         const QString& rootParentPageId)
    : m_registry(registry), m_resolver(std::move(resolver)), m_actionContext(actionContext),
      m_rootParentPageId(rootParentPageId) {}

QString LC_HelpPagesProviderActions::groupPageId(const QString& groupId) {
    return QStringLiteral("group:") + groupId;
}

QString LC_HelpPagesProviderActions::actionPageId(const QString& actionId) {
    return QStringLiteral("action:") + actionId;
}

QString LC_HelpPagesProviderActions::extractPlainText(const LC_CompoundString& text) {
    return text.toPlainText();
}

void LC_HelpPagesProviderActions::populate(LC_HelpBrowserWidget* browser) {
    if (browser == nullptr) {
        return;
    }

    setBrowser(browser);
    m_activeActionId.clear();
    m_activeUndocumentedType = RS2::ActionNone;
    m_activeCollapsedStatuses.clear();

    m_lastSearchFullContent = currentOptions().m_searchFullContent;

    browser->setCompactWidthThreshold(currentOptions().m_compactWidthThreshold);
    browser->setActionTypeHandler([this](RS2::ActionType actionType) {
        return showActionByType(actionType);
    });

    if (browser->categoryBrowser() != nullptr) {
        QObject::connect(browser->categoryBrowser(), &LC_CategoryBrowserWidget::categoryChanged, browser, [this](const QString& pageId) {
            m_activeUndocumentedType = RS2::ActionNone;
            if (m_activeActionId.isEmpty() || pageId != actionPageId(m_activeActionId)) {
                m_activeActionId.clear();
                m_activeCollapsedStatuses.clear();
            }
        });
    }

    m_registry.populate();

    m_attemptedHelpLoadIds.clear();

    RS_SYSTEM->ensureHelpResourcesLoaded();
    const LC_ActionDescriptorHelpLoader helpLoader(RS_SYSTEM->helpResourcePrefixes(QStringLiteral("reference/actions")));

    QSet<QString> visitedActionIds;
    int nextRootWeight = 100;
    for (const LC_ActionGroupDescriptor* rootGroup : m_registry.rootGroups()) {
        /*
         * The parent is passed in rather than patched afterwards: the page is created with it,
         * so the category tree never sees the eight containers at the root, not even for the
         * duration of populate(). Weights stay 100, 200, ... so the book keeps their order.
         */
        addGroupSubtree(rootGroup, m_rootParentPageId, nextRootWeight, visitedActionIds, helpLoader);
    }

    for (const QString& key : m_registry.keys()) {
        const LC_ActionDescriptor* desc = m_registry.find(key);
        if (desc != nullptr && !LC_HelpHtmlFormatterActions::isActionVisibleInHelp(*desc)) {
            continue;
        }
        if (!visitedActionIds.contains(key)) {
            const QString groupName = (desc != nullptr) ? desc->getGroup() : QString();
            LC_ERR << "LC_ActionDocsProvider::populate(): Action descriptor not placed under any group:" << key << "group:" << groupName;
        }
    }
}

QList<LC_HelpHomePageSection> LC_HelpPagesProviderActions::homeSections() const {
    LC_HelpHomePageSection section;
    section.m_sectionId = QStringLiteral("action-categories");
    section.m_title = tr("Categories");
    section.m_intro = tr("Top-level tool and command categories.");
    section.m_itemColumnLabel = tr("Category");
    section.m_metaColumnLabel = tr("Tools");
    section.m_sortWeight = 100;

    int weight = 100;
    for (const LC_ActionGroupDescriptor* rootGroup : m_registry.rootGroups()) {
        if (!LC_HelpHtmlFormatterActions::isGroupVisible(m_registry, rootGroup, SHOW_EMPTY_GROUPS)) {
            continue;
        }

        const QString pageId = groupPageId(rootGroup->id());

        /*
         * A container another book adopted is no longer a root of the tree, and this section
         * exists to list the roots - without this check the book's eight children are listed
         * twice: once under "User Guides", once here.
         *
         * The registered page is asked, not the group descriptor, so the two providers stay
         * independent: if the adopting book ever goes missing, finalizePages() has already put
         * the page back at the root, and its item is kept. The failure mode of the whole
         * arrangement is therefore the home page as it was before, never a home page without
         * the tool categories.
         */
        const LC_CategoryBrowserWidget* categoryBrowser =
            (browser() != nullptr) ? browser()->categoryBrowser() : nullptr;
        if (categoryBrowser != nullptr) {
            const LC_CategoryPageInterface* page = categoryBrowser->pageById(pageId);
            if (page != nullptr && !page->parentId().isEmpty()) {
                continue;
            }
        }

        const int count = LC_HelpHtmlFormatterActions::visibleActionsInGroupTreeCount(m_registry, rootGroup->id());
        LC_HelpHomePageItem item;
        item.m_pageId = pageId;
        item.m_href = item.m_pageId;
        item.m_title = rootGroup->title();
        item.m_description = rootGroup->description();
        item.m_iconPath = rootGroup->icon();
        item.m_metaText = tr("%1 tools").arg(count);
        item.m_sortWeight = weight;
        weight += 100;
        section.m_items.append(std::move(item));
    }

    if (section.m_items.isEmpty()) {
        return {};
    }
    return {section};
}

void LC_HelpPagesProviderActions::onOptionsChanged(const LC_HelpBrowserWidgetOptions& options) {
    if (options.m_searchFullContent != m_lastSearchFullContent) {
        m_lastSearchFullContent = options.m_searchFullContent;
        refreshSearchIndex();
    }
}

void LC_HelpPagesProviderActions::ensureActionHelpLoaded(const QString& actionId,
                                                          const LC_ActionDescriptorHelpLoader& helpLoader) {
    if (actionId.isEmpty() || m_attemptedHelpLoadIds.contains(actionId)) {
        return;
    }

    LC_ActionDescriptor* desc = m_registry.find(actionId);
    if (desc == nullptr) {
        return;
    }
    if (desc->capabilities().testFlag(ActionNotVisibleInHelp)) {
        return;
    }
    if (desc->isHelpInitialized()) {
        return;
    }

    m_attemptedHelpLoadIds.insert(actionId);
    helpLoader.fillHelp(*desc);
}

void LC_HelpPagesProviderActions::addGroupSubtree(const LC_ActionGroupDescriptor* group, const QString& parentPageId, int& siblingWeight,
                                                  QSet<QString>& visitedActionIds, const LC_ActionDescriptorHelpLoader& helpLoader) {
    if (group == nullptr) {
        return;
    }

    const bool isEmpty = !LC_HelpHtmlFormatterActions::hasVisibleActionsInGroupTree(m_registry, group->id());
    if (!SHOW_EMPTY_GROUPS && isEmpty) {
        return;
    }

    const QString pageId = groupPageId(group->id());

    // const QIcon resolvedIcon(group->icon());
    // LC_ERR << "[GROUP_ICON]" << group->id()
    //        << "| iconPath:" << group->icon()
    //        << "| iconIsNull:" << resolvedIcon.isNull();

    auto page = std::make_unique<LC_HelpPage>(pageId, parentPageId, group->title(), browser()->textBrowser());
    page->setSortWeight(siblingWeight);
    siblingWeight += 100;

    if (!group->icon().isEmpty()) {
        page->setIcon(QIcon(group->icon()));
    }
    page->setMuted(isEmpty);
    page->setToolTip(isEmpty ? tr("No actions documented yet") : group->description());

    page->setPrimarySearchKeywords(buildGroupPrimaryKeywords(*group));
    page->setSearchKeywords(buildGroupSearchKeywords(*group, m_lastSearchFullContent));

    const QString groupId = group->id();
    page->setActivationCallback([this, groupId](LC_HelpPage*) {
        renderGroupHtml(groupId);
    });

    applyHighlightFilterToPage(page.get(), page->id());
    browser()->registerPage(std::move(page));

    int childWeight = 100;

    // Subgroups appear before direct actions in mixed groups, preserving declaration order.
    for (const LC_ActionGroupDescriptor* childGroup : m_registry.childGroups(group->id())) {
        addGroupSubtree(childGroup, pageId, childWeight, visitedActionIds, helpLoader);
    }

    const QList<const LC_ActionDescriptor*> directActions = LC_HelpHtmlFormatterActions::sortedActionsInGroup(m_registry, group->id());

    for (const LC_ActionDescriptor* desc : directActions) {
        if (desc != nullptr) {
            visitedActionIds.insert(desc->id());
            ensureActionHelpLoaded(desc->id(), helpLoader);
            addActionPage(*desc, pageId, childWeight);
            childWeight += 100;
        }
    }
}

void LC_HelpPagesProviderActions::addActionPage(const LC_ActionDescriptor& descriptor, const QString& parentPageId, int sortWeight) {
    const QString title = descriptor.ui().displayName.isEmpty() ? descriptor.id() : descriptor.ui().displayName;
    const QString pageId = actionPageId(descriptor.id());

    auto page = std::make_unique<LC_HelpPage>(pageId, parentPageId, title, browser()->textBrowser());
    page->setSortWeight(sortWeight);

    if (!descriptor.ui().icon.isEmpty()) {
        page->setIcon(QIcon(descriptor.ui().icon));
    }
    page->setToolTip(descriptor.ui().description);

    page->setPrimarySearchKeywords(buildActionPrimaryKeywords(descriptor));
    page->setSearchKeywords(buildActionSearchKeywords(descriptor, m_lastSearchFullContent));

    const QString actionId = descriptor.id();
    page->setActivationCallback([this, actionId](LC_HelpPage*) {
        renderActionHtml(actionId, false);
    });

    applyHighlightFilterToPage(page.get(), page->id());
    browser()->registerPage(std::move(page));
}

QStringList LC_HelpPagesProviderActions::buildActionSearchKeywords(const LC_ActionDescriptor& descriptor, bool fullContent) const {
    QStringList keywords = buildActionPrimaryKeywords(descriptor);

    addIfNotEmpty(keywords, descriptor.id());
    addIfNotEmpty(keywords, descriptor.ui().description);

    addIfNotEmpty(keywords, descriptor.about().goal);
    addIfNotEmpty(keywords, descriptor.about().usedFor);
    addIfNotEmpty(keywords, descriptor.about().results);

    for (const LC_ActionDescriptorCommand& cmd : descriptor.commands()) {
        addIfNotEmpty(keywords, cmd.command);
        if (fullContent) {
            addIfNotEmpty(keywords, cmd.state);
            addIfNotEmpty(keywords, cmd.availableWhen);
            addIfNotEmpty(keywords, cmd.description);
        }
    }

    for (const LC_ActionDescriptorOption& opt : descriptor.options()) {
        addIfNotEmpty(keywords, opt.label);
        if (fullContent) {
            for (const QString& choice : opt.choices) {
                addIfNotEmpty(keywords, choice);
            }
            addIfNotEmpty(keywords, opt.description);
        }
    }

    if (fullContent) {
        for (const LC_NamedDescription& step : descriptor.howTo()) {
            addIfNotEmpty(keywords, step.name);
            addIfNotEmpty(keywords, step.description);
        }

        for (const LC_ActionDescriptorStatus& status : descriptor.statuses()) {
            addIfNotEmpty(keywords, status.status);
            addIfNotEmpty(keywords, status.statusDescription);
            addIfNotEmpty(keywords, status.programWaitsFor);
            addIfNotEmpty(keywords, status.whatYouSee);
            for (const LC_CompoundString& item : status.whatYouCanDo) {
                addIfNotEmpty(keywords, item);
            }
        }

        addIfNotEmpty(keywords, descriptor.results().description);
        addIfNotEmpty(keywords, descriptor.results().feedback);

        for (const LC_CompoundString& tip : descriptor.tips()) {
            addIfNotEmpty(keywords, tip);
        }
    }

    return keywords;
}

LC_ActionInvocationDescriptor LC_HelpPagesProviderActions::resolveInvocation(const LC_ActionDescriptor& descriptor) const {
    LC_ActionInvocationDescriptor result;
    if (m_resolver != nullptr) {
        result = m_resolver->resolve(descriptor);
    }
    else {
        result.actionType = descriptor.actionType();
        result.actionId = descriptor.id();
        result.title = descriptor.ui().displayName;
        result.supportsCommand = false;
    }
    return result;
}

bool LC_HelpPagesProviderActions::canTriggerAction([[maybe_unused]] const QString& actionId) const {
    if (browser() != nullptr) {
        auto gv = browser()->getGraphicView();
        if (gv != nullptr && !gv->isClosing()) {
            auto descriptor = m_registry.find(actionId);
            if (descriptor != nullptr) {
                if (descriptor->isToolDescriptor()) {
                    auto actionType = descriptor->actionType();
                    if (actionType != RS2::ActionType::ActionNone) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}


void LC_HelpPagesProviderActions::handleTriggerAction([[maybe_unused]] const QString& actionId) {
    auto gv = browser()->getGraphicView();
    if (gv != nullptr && !gv->isClosing()) {
        auto descriptor = m_registry.find(actionId);
        if (descriptor != nullptr) {
            auto actionType = descriptor->actionType();
            m_actionContext->setCurrentAction(actionType, nullptr);
        }
    }
}

void LC_HelpPagesProviderActions::handleCustomizeShortcut([[maybe_unused]] const QString& actionId) {
    const bool accepted = LC_SettingsManagerCustomization::showCustomizationDialog(browser(), LC_SettingsPagesCustomization::PAGE_SHORTCUTS,
                                                                                   actionId);
}

void LC_HelpPagesProviderActions::handleCustomizeCommand([[maybe_unused]] const QString& actionId) {
    const bool accepted = LC_SettingsManagerCustomization::showCustomizationDialog(browser(), LC_SettingsPagesCustomization::PAGE_COMMANDS,
                                                                                   actionId);
}

QSet<int> LC_HelpPagesProviderActions::buildInitialCollapsedStatuses(int statusCount) const {
    QSet<int> collapsed;
    if (statusCount <= 0) {
        return collapsed;
    }

    switch (currentOptions().m_initialStatusCollapseMode) {
        case LC_DocsStatusCollapseMode::AllCollapsed: {
            for (int i = 0; i < statusCount; ++i) {
                collapsed.insert(i);
            }
            break;
        }
        case LC_DocsStatusCollapseMode::FirstExpanded: {
            for (int i = 1; i < statusCount; ++i) {
                collapsed.insert(i);
            }
            break;
        }
        case LC_DocsStatusCollapseMode::AllExpanded: {
            break;
        }
    }
    return collapsed;
}

void LC_HelpPagesProviderActions::renderActionHtml(const QString& actionId, bool preserveScroll, const QString& scrollAnchor) {
    if (browser() == nullptr) {
        return;
    }

    const LC_ActionDescriptor* desc = m_registry.find(actionId);
    if (desc == nullptr || !LC_HelpHtmlFormatterActions::isActionVisibleInHelp(*desc)) {
        return;
    }

    if (!desc->isHelpInitialized() && !m_attemptedHelpLoadIds.contains(actionId)) {
        RS_SYSTEM->ensureHelpResourcesLoaded();
        const LC_ActionDescriptorHelpLoader helpLoader(RS_SYSTEM->helpResourcePrefixes(QStringLiteral("reference/actions")));
        ensureActionHelpLoaded(actionId, helpLoader);
    }


    m_activeUndocumentedType = RS2::ActionNone;
    const bool switchedAction = (m_activeActionId != actionId);
    m_activeActionId = actionId;

    if (switchedAction) {
        m_activeCollapsedStatuses = buildInitialCollapsedStatuses(static_cast<int>(desc->statuses().size()));
    }

    QString upHref = QStringLiteral("home");
    QString upTitle = tr("Home");
    if (const LC_ActionGroupDescriptor* parentGroup = m_registry.findGroup(desc->getGroup()); parentGroup != nullptr) {
        upHref = groupPageId(parentGroup->id());
        upTitle = parentGroup->title();
    }

    const LC_ActionInvocationDescriptor invocation = resolveInvocation(*desc);
    const QString html = LC_HelpHtmlFormatterActions::renderActionDocument(*desc, invocation, m_registry, m_activeCollapsedStatuses,
                                                                           currentPalette(), currentHtmlOptions(), currentOptions(),
                                                                           canTriggerAction(actionId),
                                                                           browser()->navLinksForPage(
                                                                               actionPageId(actionId), upHref, upTitle));

    if (preserveScroll) {
        browser()->setHtmlContentPreservingScroll(html);
    }
    else {
        browser()->setHtmlContent(html, scrollAnchor);
    }
}

void LC_HelpPagesProviderActions::renderGroupHtml(const QString& groupId) {
    if (browser() == nullptr) {
        return;
    }

    const LC_ActionGroupDescriptor* group = m_registry.findGroup(groupId);
    if (group == nullptr) {
        return;
    }

    m_activeActionId.clear();
    m_activeUndocumentedType = RS2::ActionNone;
    m_activeCollapsedStatuses.clear();

    const QString pageId = groupPageId(groupId);
    const LC_CategoryPageInterface* page = (browser()->categoryBrowser() != nullptr)
                                               ? browser()->categoryBrowser()->pageById(pageId)
                                               : nullptr;
    QString upHref;
    QString upTitle;
    resolveParentLink(page, upHref, upTitle, false);

    const QString html = LC_HelpHtmlFormatterActions::renderGroupDocument(m_registry, *group, currentPalette(), currentHtmlOptions(),
                                                                          currentOptions(), [this](const LC_ActionDescriptor& desc) {
                                                                              return resolveInvocation(desc);
                                                                          }, browser()->navLinksForPage(pageId, upHref, upTitle));

    browser()->setHtmlContent(html);
}

void LC_HelpPagesProviderActions::renderUndocumentedActionHtml(RS2::ActionType actionType) {
    if (browser() == nullptr || actionType == RS2::ActionNone) {
        return;
    }

    m_activeActionId.clear();
    m_activeCollapsedStatuses.clear();
    m_activeUndocumentedType = actionType;

    browser()->setTransientPageRefresh([this, actionType]() {
        renderUndocumentedActionHtml(actionType);
    });

    LC_ActionInvocationDescriptor invocation;
    invocation.actionType = actionType;

    const QString html = LC_HelpHtmlFormatterActions::renderUndocumentedActionDocument(
        actionType, QString(), QString(), invocation, currentPalette(), currentHtmlOptions(),
        browser()->navLinksForPage(QString(), QStringLiteral("home"), tr("Home")));

    browser()->setHtmlContent(html);
}

bool LC_HelpPagesProviderActions::showActionByType(RS2::ActionType actionType) {
    if (browser() == nullptr || actionType == RS2::ActionNone) {
        return false;
    }

    const LC_ActionDescriptor* desc = m_registry.findByType(actionType);
    if (desc != nullptr) {
        if (!LC_HelpHtmlFormatterActions::isActionVisibleInHelp(*desc)) {
            return false;
        }
        if (browser()->showAction(desc->id())) {
            return true;
        }
        renderActionHtml(desc->id(), false);
        return true;
    }

    renderUndocumentedActionHtml(actionType);
    return true;
}

bool LC_HelpPagesProviderActions::handleAnchorClicked(const QUrl& url) {
    if (browser() == nullptr) {
        return false;
    }

    const QString raw = url.toString();
    if (raw.startsWith(QLatin1Char('#'))) {
        return handleInPageAnchor(raw.mid(1));
    }

    if (raw.startsWith(QStringLiteral("group:"))) {
        const QString target = raw.mid(QStringLiteral("group:").size());
        const qsizetype hashIdx = target.indexOf(QLatin1Char('#'));
        if (hashIdx >= 0) {
            return browser()->selectTopic(groupPageId(target.left(hashIdx)), target.mid(hashIdx + 1));
        }
        return browser()->selectTopic(raw);
    }

    if (raw.startsWith(QStringLiteral("action-help:"))) {
        const QString target = raw.mid(QStringLiteral("action-help:").size());
        const qsizetype hashIdx = target.indexOf(QLatin1Char('#'));
        if (hashIdx >= 0) {
            return browser()->selectTopic(actionPageId(target.left(hashIdx)), target.mid(hashIdx + 1));
        }
        return browser()->showAction(target);
    }

    if (raw.startsWith(QStringLiteral("toggle://"))) {
        handleToggleLink(raw.mid(QStringLiteral("toggle://").size()));
        return true;
    }

    if (raw.startsWith(QStringLiteral("run-action://action/"))) {
        handleTriggerAction(raw.mid(QStringLiteral("run-action://action/").size()));
        return true;
    }

    if (raw.startsWith(QStringLiteral("customize://shortcut/"))) {
        handleCustomizeShortcut(raw.mid(QStringLiteral("customize://shortcut/").size()));
        return true;
    }

    if (raw.startsWith(QStringLiteral("customize://command/"))) {
        handleCustomizeCommand(raw.mid(QStringLiteral("customize://command/").size()));
        return true;
    }

    return false;
}

void LC_HelpPagesProviderActions::handleToggleLink(const QString& toggleCommand) {
    if (m_activeActionId.isEmpty()) {
        return;
    }

    const LC_ActionDescriptor* desc = m_registry.find(m_activeActionId);
    if (desc == nullptr) {
        return;
    }

    const int statusCount = static_cast<int>(desc->statuses().size());
    if (toggleCommand == QStringLiteral("statuses-expand-all")) {
        m_activeCollapsedStatuses.clear();
    }
    else if (toggleCommand == QStringLiteral("statuses-collapse-all")) {
        m_activeCollapsedStatuses.clear();
        for (int i = 0; i < statusCount; ++i) {
            m_activeCollapsedStatuses.insert(i);
        }
    }
    else if (toggleCommand.startsWith(QStringLiteral("status-"))) {
        bool ok = false;
        const int idx = toggleCommand.mid(QStringLiteral("status-").size()).toInt(&ok);
        if (!ok || idx < 0 || idx >= statusCount) {
            return;
        }
        if (m_activeCollapsedStatuses.contains(idx)) {
            m_activeCollapsedStatuses.remove(idx);
        }
        else {
            m_activeCollapsedStatuses.insert(idx);
        }
    }
    else {
        return;
    }

    renderActionHtml(m_activeActionId, true);
}

bool LC_HelpPagesProviderActions::handleInPageAnchor(const QString& anchor) {
    if (browser() == nullptr || browser()->textBrowser() == nullptr) {
        return false;
    }

    if (!m_activeActionId.isEmpty()) {
        const QString prefix = m_activeActionId + QStringLiteral("-sec-status-");
        if (anchor.startsWith(prefix)) {
            bool ok = false;
            const int idx = anchor.mid(prefix.size()).toInt(&ok);
            if (ok && m_activeCollapsedStatuses.contains(idx)) {
                m_activeCollapsedStatuses.remove(idx);
                renderActionHtml(m_activeActionId, false, anchor);
                return true;
            }
        }
    }

    return false;
}

QStringList LC_HelpPagesProviderActions::buildGroupPrimaryKeywords(const LC_ActionGroupDescriptor& group) const {
    QStringList keywords;
    addIfNotEmpty(keywords, group.title());
    addIfNotEmpty(keywords, group.token());
    return keywords;
}

QStringList LC_HelpPagesProviderActions::buildGroupSearchKeywords(const LC_ActionGroupDescriptor& group, bool fullContent) const {
    QStringList keywords = buildGroupPrimaryKeywords(group);
    addIfNotEmpty(keywords, group.id());
    if (fullContent) {
        addIfNotEmpty(keywords, group.description());
    }
    return keywords;
}

QStringList LC_HelpPagesProviderActions::buildActionPrimaryKeywords(const LC_ActionDescriptor& descriptor) const {
    QStringList keywords;
    addIfNotEmpty(keywords, descriptor.ui().displayName);

    const LC_ActionInvocationDescriptor inv = resolveInvocation(descriptor);
    addIfNotEmpty(keywords, inv.command);
    addIfNotEmpty(keywords, inv.keycode);
    for (const QString& alias : inv.commandAliases) {
        addIfNotEmpty(keywords, alias);
    }
    return keywords;
}

void LC_HelpPagesProviderActions::refreshSearchIndex() {
    if (browser() == nullptr || browser()->categoryBrowser() == nullptr) {
        return;
    }

    const bool fullContent = currentOptions().m_searchFullContent;
    LC_CategoryBrowserWidget* categoryBrowser = browser()->categoryBrowser();

    categoryBrowser->forEachPage([this, fullContent](LC_CategoryPageInterface* page) {
        auto* docsPage = dynamic_cast<LC_HelpPage*>(page);
        if (docsPage == nullptr) {
            return;
        }

        const QString pageId = docsPage->id();
        if (pageId.startsWith(QStringLiteral("group:"))) {
            applyHighlightFilterToPage(docsPage, pageId);
            const QString groupId = pageId.mid(QStringLiteral("group:").size());
            const LC_ActionGroupDescriptor* group = m_registry.findGroup(groupId);
            if (group != nullptr) {
                docsPage->setPrimarySearchKeywords(buildGroupPrimaryKeywords(*group));
                docsPage->setSearchKeywords(buildGroupSearchKeywords(*group, fullContent));
            }
        }
        else if (pageId.startsWith(QStringLiteral("action:"))) {
            applyHighlightFilterToPage(docsPage, pageId);
            const QString actionId = pageId.mid(QStringLiteral("action:").size());
            const LC_ActionDescriptor* desc = m_registry.find(actionId);
            if (desc != nullptr) {
                docsPage->setPrimarySearchKeywords(buildActionPrimaryKeywords(*desc));
                docsPage->setSearchKeywords(buildActionSearchKeywords(*desc, fullContent));
            }
        }
    });
}

void LC_HelpPagesProviderActions::applyHighlightFilterToPage(LC_HelpPage* page, const QString& pageId) const {
    LC_HelpPagesProvider::applyHighlightFilter(page, currentOptions().m_searchFullContent, [this, pageId](const QTextCursor& match) {
        return isMatchInPrimaryFields(pageId, match);
    });
}

bool LC_HelpPagesProviderActions::isMatchInPrimaryFields(const QString& pageId, const QTextCursor& match) const {
    bool handledResult = false;
    if (checkHeadingOrAnchorMatch(match, 2, handledResult)) {
        return handledResult;
    }
    if (pageId.startsWith(QStringLiteral("group:"))) {
        return false;
    }

    const QTextBlock block = match.block();
    const QString sectionAnchor = findEnclosingSectionAnchor(block, 2);

    if (pageId == QStringLiteral("builtin-shortcuts")) {
        return sectionAnchor.isEmpty();
    }

    if (sectionAnchor.isEmpty()) {
        QTextTable* table = match.currentTable();
        if (table == nullptr) {
            return true;
        }

        const QTextTableCell cell = table->cellAt(match);
        if (!cell.isValid()) {
            return false;
        }

        // Header inner table: row 0 contains title (col 0) and ID (col 1).
        if (table->cellAt(0, 0).firstCursorPosition().block().blockFormat().headingLevel() == 1) {
            if (cell.row() != 0 || cell.column() != 1) {
                return false;
            }
            const int colonIdx = block.text().indexOf(QLatin1Char(':'));
            return (colonIdx < 0) || (match.selectionStart() - block.position() > colonIdx);
        }

        // TOC single-cell table.
        if (table->rows() == 1 && table->columns() == 1) {
            return false;
        }

        // Invocation table: row 1 holds command line triggers.
        if (table->rows() == 2 && cell.row() == 1) {
            if (table->columns() >= 2 && cell.column() == 1 && !currentHtmlOptions().m_compactLayout) {
                return true;
            }
            if (currentHtmlOptions().m_compactLayout && cell.column() == 0) {
                const int colonIdx = block.text().indexOf(QLatin1Char(':'));
                return (colonIdx >= 0) && (match.selectionStart() - block.position() > colonIdx);
            }
        }
        return false;
    }

    if (sectionAnchor.endsWith(QStringLiteral("-sec-about"))) {
        const int colonIdx = block.text().indexOf(QLatin1Char(':'));
        return (colonIdx < 0) || (match.selectionStart() - block.position() > colonIdx);
    }

    if (sectionAnchor.endsWith(QStringLiteral("-sec-commands")) || sectionAnchor.endsWith(QStringLiteral("-sec-options"))) {
        QTextTable* table = match.currentTable();
        if (table != nullptr) {
            const QTextTableCell cell = table->cellAt(match);
            return cell.isValid() && cell.row() >= 1 && cell.column() == 0;
        }
        return isMatchInFirstBlockFragment(block, match, false);
    }

    return false;
}

int LC_HelpPagesProviderActions::pdfSortOrder() const {
    return 200;
}

bool LC_HelpPagesProviderActions::ownsPdfPage(const QString& pageId) const {
    if (pageId.startsWith(QStringLiteral("action:"))) {
        const QString actionId = pageId.mid(QStringLiteral("action:").size());
        const LC_ActionDescriptor* desc = m_registry.find(actionId);
        return desc != nullptr && LC_HelpHtmlFormatterActions::isActionVisibleInHelp(*desc);
    }
    if (pageId.startsWith(QStringLiteral("group:"))) {
        const QString groupId = pageId.mid(QStringLiteral("group:").size());
        return m_registry.findGroup(groupId) != nullptr;
    }
    return false;
}

bool LC_HelpPagesProviderActions::isPdfGroupPage(const QString& pageId) const {
    return pageId.startsWith(QStringLiteral("group:"));
}

bool LC_HelpPagesProviderActions::appendPdfSinglePageChunk(const QString& pageId, [[maybe_unused]] const QString& parentPageId,
                                                           [[maybe_unused]] const QString& parentTitle,
                                                           const LC_HelpExportOptions& pdfOptions,
                                                           const LC_HelpBrowserWidgetOptions& docsOptions,
                                                           const LC_HelpHtmlOptions& htmlOptions, bool breakBefore,
                                                           QList<LC_HelpPdfChunk>& outChunks) const {
    if (pageId.startsWith(QStringLiteral("action:"))) {
        const QString actionId = pageId.mid(QStringLiteral("action:").size());
        const LC_ActionDescriptor* desc = m_registry.find(actionId);
        if (desc == nullptr || !LC_HelpHtmlFormatterActions::isActionVisibleInHelp(*desc)) {
            return false;
        }
        outChunks.append(LC_HelpHtmlFormatterActions::buildActionPdfChunk(m_registry, *desc, resolveInvocation(*desc), pdfOptions,
                                                                          docsOptions, htmlOptions, QString(), QString(), breakBefore));
        return true;
    }

    if (pageId.startsWith(QStringLiteral("group:"))) {
        const QString groupId = pageId.mid(QStringLiteral("group:").size());
        const LC_ActionGroupDescriptor* group = m_registry.findGroup(groupId);
        if (group == nullptr) {
            return false;
        }
        outChunks.append(LC_HelpHtmlFormatterActions::buildGroupOverviewPdfChunk(m_registry, *group, pdfOptions, htmlOptions,
                                                                                 [this](const LC_ActionDescriptor& desc) {
                                                                                     return resolveInvocation(desc);
                                                                                 }, breakBefore));
        return true;
    }

    return false;
}

bool LC_HelpPagesProviderActions::appendPdfTreeNodeChunk(const QString& pageId, int depth, const QString& parentPageId,
                                                         const QString& parentTitle, const LC_HelpExportOptions& pdfOptions,
                                                         const LC_HelpBrowserWidgetOptions& docsOptions,
                                                         const LC_HelpHtmlOptions& htmlOptions, bool& hasEmittedContent,
                                                         QList<LC_HelpPdfChunk>& outChunks) const {
    if (pageId.startsWith(QStringLiteral("group:"))) {
        const QString groupId = pageId.mid(QStringLiteral("group:").size());
        const LC_ActionGroupDescriptor* group = m_registry.findGroup(groupId);
        if (group == nullptr) {
            return false;
        }
        const bool breakBefore = (depth == 0) && hasEmittedContent;
        outChunks.append(LC_HelpHtmlFormatterActions::buildGroupHeaderPdfChunk(*group, depth, htmlOptions, breakBefore));
        hasEmittedContent = true;
        return true;
    }

    if (pageId.startsWith(QStringLiteral("action:"))) {
        const QString actionId = pageId.mid(QStringLiteral("action:").size());
        const LC_ActionDescriptor* desc = m_registry.find(actionId);
        if (desc == nullptr || !LC_HelpHtmlFormatterActions::isActionVisibleInHelp(*desc)) {
            return false;
        }
        const bool breakBefore = (depth == 0 || pdfOptions.m_oneTopicPerPage) && hasEmittedContent;
        outChunks.append(LC_HelpHtmlFormatterActions::buildActionPdfChunk(m_registry, *desc, resolveInvocation(*desc), pdfOptions,
                                                                          docsOptions, htmlOptions, parentPageId, parentTitle,
                                                                          breakBefore));
        hasEmittedContent = true;
        return true;
    }

    return false;
}

bool LC_HelpPagesProviderActions::hasTransientPdfPage() const {
    return (browser() != nullptr) && browser()->hasTransientPage() && (m_activeUndocumentedType != RS2::ActionNone);
}

QString LC_HelpPagesProviderActions::transientPdfPageLabel() const {
    if (m_activeUndocumentedType == RS2::ActionNone) {
        return QString();
    }
    return tr("Tool (%1)").arg(static_cast<int>(m_activeUndocumentedType));
}

bool LC_HelpPagesProviderActions::appendTransientPdfChunk(const LC_HelpExportOptions& pdfOptions,
                                                          const LC_HelpBrowserWidgetOptions& docsOptions,
                                                          const LC_HelpHtmlOptions& htmlOptions, bool breakBefore,
                                                          QList<LC_HelpPdfChunk>& outChunks) const {
    if (!hasTransientPdfPage()) {
        return false;
    }
    outChunks.append(LC_HelpHtmlFormatterActions::buildUndocumentedActionPdfChunk(
        m_activeUndocumentedType, pdfOptions, docsOptions, htmlOptions, breakBefore));
    return true;
}

QString LC_HelpPagesProviderActions::renderHtmlExportPageBody(const QString& pageId, const QString& parentPageId,
                                                              const QString& parentTitle, const LC_HelpBrowserWidgetOptions& docsOptions,
                                                              const LC_HelpHtmlOptions& htmlOptions,
                                                              const LC_HelpNavLinks& navLinks) const {
    Q_UNUSED(parentPageId);
    Q_UNUSED(parentTitle);

    if (pageId.startsWith(QStringLiteral("action:"))) {
        const QString actionId = pageId.mid(QStringLiteral("action:").size());
        const LC_ActionDescriptor* desc = m_registry.find(actionId);
        if (desc == nullptr || !LC_HelpHtmlFormatterActions::isActionVisibleInHelp(*desc)) {
            return QString();
        }
        const QSet<int> noCollapsedStatuses;
        return LC_HelpHtmlFormatterActions::renderActionBodyFragment(*desc, resolveInvocation(*desc), m_registry, noCollapsedStatuses,
                                                                     htmlOptions, docsOptions, QString(), false, navLinks);
    }

    if (pageId.startsWith(QStringLiteral("group:"))) {
        const QString groupId = pageId.mid(QStringLiteral("group:").size());
        const LC_ActionGroupDescriptor* group = m_registry.findGroup(groupId);
        if (group == nullptr) {
            return QString();
        }
        return LC_HelpHtmlFormatterActions::renderGroupBodyFragment(m_registry, *group, htmlOptions,
                                                                    [this](const LC_ActionDescriptor& desc) {
                                                                        return resolveInvocation(desc);
                                                                    }, navLinks);
    }

    return QString();
}

QString LC_HelpPagesProviderActions::renderTransientHtmlExportPageBody(const LC_HelpBrowserWidgetOptions& docsOptions,
                                                                       const LC_HelpHtmlOptions& htmlOptions,
                                                                       const LC_HelpNavLinks& navLinks) const {
    if (!hasTransientPdfPage()) {
        return QString();
    }
    LC_HelpExportOptions dummyPdfOpts;
    dummyPdfOpts.m_includeInvocation = docsOptions.m_includeInvocation;
    QString body = LC_HelpHtmlFormatterActions::buildUndocumentedActionPdfChunk(m_activeUndocumentedType, dummyPdfOpts, docsOptions,
                                                                                htmlOptions, false).m_html;
    if (htmlOptions.usesHierarchicalLinks() && htmlOptions.m_includePdfNavLinks) {
        body += LC_HelpHtmlRenderer::renderBottomNav(navLinks);
    }
    return body;
}
