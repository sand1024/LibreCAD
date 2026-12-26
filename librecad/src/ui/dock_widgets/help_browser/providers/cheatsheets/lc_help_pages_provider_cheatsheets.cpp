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

#include "lc_help_pages_provider_cheatsheets.h"

#include <QCollator>
#include <QFont>
#include <QIcon>
#include <QSet>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextTable>
#include <QUrl>
#include <QHash>
#include <algorithm>

#include "lc_action_descriptor.h"
#include "lc_action_descriptor_registry_base.h"
#include "lc_action_group_descriptor.h"
#include "lc_action_group_manager.h"
#include "lc_action_invocation_resolver.h"
#include "lc_category_browser_widget.h"
#include "lc_cheatsheet_options.h"
#include "lc_dlg_cheatsheet_options.h"
#include "lc_help_browser_widget.h"
#include "lc_help_export_options.h"
#include "lc_help_page.h"
#include "lc_help_pdf_generator.h"
#include "lc_settings_app_state.h"
#include "lc_settings_manager_customization.h"
#include "lc_shortcuts_manager.h"

namespace {
    enum class EntryDescriptionMode {
        BelowRow,
        AsTooltip,
        SeparateColumn
    };

    constexpr EntryDescriptionMode ENTRY_DESCRIPTION_MODE = EntryDescriptionMode::AsTooltip;
    constexpr bool SHORTCUT_FIRST_COLUMN = false;
    constexpr bool GROUP_BY_CATEGORY = true;

    const QString CUSTOMIZE_SHORTCUTS_URL = QStringLiteral("cheatsheet://customize/shortcut");
    const QString CUSTOMIZE_COMMANDS_URL = QStringLiteral("cheatsheet://customize/command");

    QStringList collectUniqueCommandTriggers(const LC_ActionInvocationDescriptor& invocation) {
        QStringList triggers;
        auto appendUnique = [&triggers](const QString& value) {
            const QString trimmed = value.trimmed();
            if (!trimmed.isEmpty() && !triggers.contains(trimmed, Qt::CaseInsensitive)) {
                triggers.append(trimmed);
            }
        };

        for (const QString& alias : invocation.commandAliases) {
            appendUnique(alias);
        }
        if (invocation.hasCommand()) {
            appendUnique(invocation.command);
        }
        if (invocation.hasKeycode()) {
            appendUnique(invocation.keycode);
        }
        return triggers;
    }

    QString cleanEntryDescription(const QString& rawDescription, const QString& title) {
        const QString trimmed = rawDescription.trimmed();
        if (trimmed.isEmpty() || trimmed.compare(title, Qt::CaseInsensitive) == 0) {
            return QString();
        }
        return trimmed;
    }


}

LC_HelpPagesProviderCheatsheets::LC_HelpPagesProviderCheatsheets(LC_ActionDescriptorRegistryBase& registry,
                                                                 std::unique_ptr<LC_ActionInvocationResolver> resolver,
                                                                 LC_ShortcutsManager* shortcutsManager,
                                                                 QString parentPageId,
                                                                 int sortWeight)
    : m_registry(registry)
    , m_resolver(std::move(resolver))
    , m_shortcutsManager(shortcutsManager)
    , m_parentPageId(std::move(parentPageId))
    , m_sortWeight(sortWeight) {
}

LC_HelpPagesProviderCheatsheets::~LC_HelpPagesProviderCheatsheets() = default;

QString LC_HelpPagesProviderCheatsheets::groupPageId() {
    return QStringLiteral("cheatsheets");
}

QString LC_HelpPagesProviderCheatsheets::shortcutsPageId() {
    return QStringLiteral("cheatsheet-shortcuts");
}

QString LC_HelpPagesProviderCheatsheets::commandsPageId() {
    return QStringLiteral("cheatsheet-commands");
}

QString LC_HelpPagesProviderCheatsheets::activeShortcutSchemeName() const {
    QString activeScheme = m_shortcutsManager->getActiveLoadedSchemeName();
    if (activeScheme.isEmpty() || activeScheme == CFG_AppState::DEFAULT_THEME_KEY) {
        activeScheme =  tr("Default Keymap");
    }
    return activeScheme;
}

QString LC_HelpPagesProviderCheatsheets::activeCommandSchemeName() const {
     const QString activeKey = CFG_AppState::o_ActiveCommandsScheme;
    return tr("Default");
}

QString LC_HelpPagesProviderCheatsheets::activeCommandsLanguageName() const {
    return QString();
}

void LC_HelpPagesProviderCheatsheets::populate(LC_HelpBrowserWidget* browser) {
    if (browser == nullptr) {
        return;
    }

    setBrowser(browser);
    m_searchFullContent = browser->docsOptions().m_searchFullContent;
    m_registry.populate();

    auto groupPage = std::make_unique<LC_HelpPage>(
        groupPageId(),
        m_parentPageId,
        tr("Cheatsheets"),
        browser->textBrowser());
    groupPage->setSortWeight(m_sortWeight);
    groupPage->setIcon(QIcon(":/icons/cheatsheets.lci"));
    groupPage->setToolTip(tr("Printable and searchable reference sheets for keyboard shortcuts and command line aliases."));
    updateGroupPageSearchMetadata(groupPage.get(), false);
    groupPage->setActivationCallback([this](LC_HelpPage* page) {
        renderGroupPage(page);
    });
    browser->registerPage(std::move(groupPage));

    const QList<SheetCategory> shortcutCategories = collectCategories(SheetKind::Shortcuts);
    auto shortcutsPage = std::make_unique<LC_HelpPage>(
        shortcutsPageId(),
        groupPageId(),
        tr("Keyboard Shortcuts"),
        browser->textBrowser());
    shortcutsPage->setSortWeight(100);
    shortcutsPage->setToolTip(tr("Keyboard shortcuts currently assigned to commands and tools."));
    shortcutsPage->setIcon(QIcon(":/icons/command_line.lci"));
    updateSheetPageSearchMetadata(shortcutsPage.get(), SheetKind::Shortcuts, shortcutCategories, false);
    shortcutsPage->setActivationCallback([this](LC_HelpPage* page) {
        renderSheetPage(page, SheetKind::Shortcuts, false);
    });
    browser->registerPage(std::move(shortcutsPage));

    const QList<SheetCategory> commandCategories = collectCategories(SheetKind::Commands);
    auto commandsPage = std::make_unique<LC_HelpPage>(
        commandsPageId(),
        groupPageId(),
        tr("Command Line Aliases"),
        browser->textBrowser());
    commandsPage->setSortWeight(200);
    commandsPage->setToolTip(tr("Typed commands, short keycodes, and aliases for invoking tools from the command line."));
    commandsPage->setIcon(QIcon(":/icons/shortcuts_settings.lci"));
    updateSheetPageSearchMetadata(commandsPage.get(), SheetKind::Commands, commandCategories, false);
    commandsPage->setActivationCallback([this](LC_HelpPage* page) {
        renderSheetPage(page, SheetKind::Commands, false);
    });
    browser->registerPage(std::move(commandsPage));
}

QList<LC_HelpHomePageSection> LC_HelpPagesProviderCheatsheets::homeSections() const {
    const int shortcutsCount = countTotalEntries(collectCategories(SheetKind::Shortcuts));
    const int commandsCount = countTotalEntries(collectCategories(SheetKind::Commands));

    LC_HelpHomePageSection section;
    section.m_sectionId = QStringLiteral("cheatsheets");
    section.m_title = tr("Cheatsheets");
    section.m_intro = tr("Quick reference sheets for keyboard shortcuts and command line aliases.");
    section.m_itemColumnLabel = tr("Sheet");
    section.m_metaColumnLabel = tr("Entries");
    section.m_sortWeight = 200;

    LC_HelpHomePageItem shortcutsItem;
    shortcutsItem.m_pageId = shortcutsPageId();
    shortcutsItem.m_href = QStringLiteral("page:") + shortcutsPageId();
    shortcutsItem.m_title = tr("Keyboard Shortcuts");
    shortcutsItem.m_description = tr("Assigned keyboard shortcuts grouped by category.");
    shortcutsItem.m_metaText = tr("%1 shortcuts").arg(shortcutsCount);
    shortcutsItem.m_sortWeight = 100;
    section.m_items.append(std::move(shortcutsItem));

    LC_HelpHomePageItem commandsItem;
    commandsItem.m_pageId = commandsPageId();
    commandsItem.m_href = QStringLiteral("page:") + commandsPageId();
    commandsItem.m_title = tr("Command Line Aliases");
    commandsItem.m_description = tr("Command keywords, short keycodes, and aliases grouped by category.");
    commandsItem.m_metaText = tr("%1 commands").arg(commandsCount);
    commandsItem.m_sortWeight = 200;
    section.m_items.append(std::move(commandsItem));

    return {section};
}

bool LC_HelpPagesProviderCheatsheets::handleAnchorClicked(const QUrl& url) {
    if (browser() == nullptr) {
        return false;
    }

    const QString raw = url.toString();
    if (raw == CUSTOMIZE_SHORTCUTS_URL) {
        if (LC_SettingsManagerCustomization::showCustomizationDialog(
                browser(), LC_SettingsPagesCustomization::PAGE_SHORTCUTS, QString())) {
            refreshAfterCustomization(shortcutsPageId(), SheetKind::Shortcuts);
        }
        return true;
    }

    if (raw == CUSTOMIZE_COMMANDS_URL) {
        if (LC_SettingsManagerCustomization::showCustomizationDialog(
                browser(), LC_SettingsPagesCustomization::PAGE_COMMANDS, QString())) {
            refreshAfterCustomization(commandsPageId(), SheetKind::Commands);
        }
        return true;
    }

    return false;
}

void LC_HelpPagesProviderCheatsheets::onOptionsChanged(const LC_HelpBrowserWidgetOptions& options) {
    if (browser() == nullptr || browser()->categoryBrowser() == nullptr) {
        return;
    }

    m_searchFullContent = options.m_searchFullContent;
    LC_CategoryBrowserWidget* categoryBrowser = browser()->categoryBrowser();

    if (auto* groupPage = dynamic_cast<LC_HelpPage*>(categoryBrowser->pageById(groupPageId())); groupPage != nullptr) {
        updateGroupPageSearchMetadata(groupPage, false);
    }
    if (auto* shortcutsPage = dynamic_cast<LC_HelpPage*>(categoryBrowser->pageById(shortcutsPageId())); shortcutsPage != nullptr) {
        updateSheetPageSearchMetadata(shortcutsPage, SheetKind::Shortcuts, collectCategories(SheetKind::Shortcuts), false);
    }
    if (auto* commandsPage = dynamic_cast<LC_HelpPage*>(categoryBrowser->pageById(commandsPageId())); commandsPage != nullptr) {
        updateSheetPageSearchMetadata(commandsPage, SheetKind::Commands, collectCategories(SheetKind::Commands), false);
    }
}

bool LC_HelpPagesProviderCheatsheets::supportsCustomExport(const QString& pageId) const {
    return (pageId == shortcutsPageId()) || (pageId == commandsPageId());
}

bool LC_HelpPagesProviderCheatsheets::exportCustomPage(QWidget* parent, const QString& pageId) const {
    if (!supportsCustomExport(pageId)) {
        return false;
    }

    const bool isKeymap = (pageId == shortcutsPageId());
    LC_CheatsheetOptions options;
    options.type = isKeymap ? CheatsheetType::Keymap : CheatsheetType::CommandAliases;
    options.onlyAssignedShortcuts = true;
    options.includeKeywords = false;
    options.isModelFiltered = false;
    options.schemeName = isKeymap ? activeShortcutSchemeName() : activeCommandSchemeName();
    options.commandsLanguageName = activeCommandsLanguageName();

    LC_DlgCheatsheetOptions dlg(parent, options);
    if (dlg.exec() != QDialog::Accepted) {
        return true;
    }

    options.includeKeywords = false;
    options.isModelFiltered = false;

    const SheetKind kind = isKeymap ? SheetKind::Shortcuts : SheetKind::Commands;
    const bool includeUnassigned = isKeymap && !options.onlyAssignedShortcuts;
    const QList<LC_CheatsheetCategory> categories = toCheatsheetCategories(collectCategories(kind, includeUnassigned));

    LC_CheatsheetGenerator::generate(parent, options, categories);
    return true;
}

int LC_HelpPagesProviderCheatsheets::pdfSortOrder() const {
    return 400;
}

bool LC_HelpPagesProviderCheatsheets::ownsPdfPage(const QString& pageId) const {
    return (pageId == groupPageId()) || (pageId == shortcutsPageId()) || (pageId == commandsPageId());
}

bool LC_HelpPagesProviderCheatsheets::isPdfGroupPage(const QString& pageId) const {
    return pageId == groupPageId();
}

bool LC_HelpPagesProviderCheatsheets::appendPdfSinglePageChunk(const QString& pageId,
                                                               const QString& parentPageId,
                                                               const QString& parentTitle,
                                                               const LC_HelpExportOptions& pdfOptions,
                                                               const LC_HelpBrowserWidgetOptions& docsOptions,
                                                               const LC_HelpHtmlOptions& htmlOptions,
                                                               bool breakBefore,
                                                               QList<LC_HelpPdfChunk>& outChunks) const {
    if (!ownsPdfPage(pageId)) {
        return false;
    }

    QString html = LC_HelpHtmlRenderer::renderPdfAnchorBlock(LC_HelpHtmlRenderer::pageAnchorId(pageId), breakBefore);
    const QString backLinksHtml = LC_HelpHtmlRenderer::renderPdfBackLinksHtml(
        htmlOptions.m_includePdfNavLinks, pdfOptions.m_includeToc, QString(), QString());

    QString upHref;
    QString resolvedParentTitle;
    if (htmlOptions.usesHierarchicalLinks()) {
        resolveHtmlExportParent(parentPageId, parentTitle, upHref, resolvedParentTitle);
    }

    if (pageId == groupPageId()) {
        html += buildGroupBodyFragment(htmlOptions, upHref, resolvedParentTitle, LC_HelpNavLinks{}, backLinksHtml);
        outChunks.append({tr("Cheatsheets"), html, breakBefore});
        return true;
    }

    const SheetKind kind = (pageId == shortcutsPageId()) ? SheetKind::Shortcuts : SheetKind::Commands;
    const QString title = (kind == SheetKind::Shortcuts) ? tr("Keyboard Shortcuts") : tr("Command Line Aliases");
    html += buildSheetBodyFragment(kind, collectCategories(kind), docsOptions, htmlOptions,
                                   upHref, resolvedParentTitle, LC_HelpNavLinks{}, backLinksHtml);
    outChunks.append({title, html, breakBefore});
    return true;
}

bool LC_HelpPagesProviderCheatsheets::appendPdfTreeNodeChunk(const QString& pageId,
                                                             int depth,
                                                             const QString& parentPageId,
                                                             const QString& parentTitle,
                                                             const LC_HelpExportOptions& pdfOptions,
                                                             const LC_HelpBrowserWidgetOptions& docsOptions,
                                                             const LC_HelpHtmlOptions& htmlOptions,
                                                             bool& hasEmittedContent,
                                                             QList<LC_HelpPdfChunk>& outChunks) const {
    if (!ownsPdfPage(pageId)) {
        return false;
    }

    if (pageId == groupPageId()) {
        const bool breakBefore = (depth == 0) && hasEmittedContent;
        QString html = LC_HelpHtmlRenderer::renderPdfAnchorBlock(LC_HelpHtmlRenderer::pageAnchorId(pageId), breakBefore);
        html += LC_HelpHtmlRenderer::renderPdfGroupHeader(
            QString(),
            LC_HelpHtmlRenderer::titleIconSizePx(htmlOptions),
            tr("Cheatsheets"),
            tr("Quick reference sheets for keyboard shortcuts and command line aliases."),
            depth == 0);
        outChunks.append({tr("Cheatsheets"), html, breakBefore});
        hasEmittedContent = true;
        return true;
    }

    const bool breakBefore = (depth == 0 || pdfOptions.m_oneTopicPerPage) && hasEmittedContent;
    const QString anchorId = LC_HelpHtmlRenderer::pageAnchorId(pageId);
    QString html = LC_HelpHtmlRenderer::renderPdfAnchorBlock(anchorId, breakBefore);

    QString upHref;
    const QString backLinksHtml = LC_HelpHtmlRenderer::renderPdfTreeBackLinks(
        htmlOptions, pdfOptions.m_includeToc, parentPageId, parentTitle, upHref);

    const SheetKind kind = (pageId == shortcutsPageId()) ? SheetKind::Shortcuts : SheetKind::Commands;
    const QString title = (kind == SheetKind::Shortcuts) ? tr("Keyboard Shortcuts") : tr("Command Line Aliases");
    html += buildSheetBodyFragment(kind, collectCategories(kind), docsOptions, htmlOptions,
                                   upHref, parentTitle, LC_HelpNavLinks{}, backLinksHtml);
    outChunks.append({title, html, breakBefore});
    hasEmittedContent = true;
    return true;
}

bool LC_HelpPagesProviderCheatsheets::collectPageAnchorIds(const QString& pageId, QSet<QString>& outAnchorIds) const {
    if (!ownsPdfPage(pageId)) {
        return false;
    }

    outAnchorIds.insert(LC_HelpHtmlRenderer::pageAnchorId(pageId));
    if (pageId == groupPageId()) {
        outAnchorIds.insert(QStringLiteral("cheatsheets-sec-sheets"));
        return true;
    }

    if (GROUP_BY_CATEGORY) {
        const SheetKind kind = (pageId == shortcutsPageId()) ? SheetKind::Shortcuts : SheetKind::Commands;
        for (const SheetCategory& cat : collectCategories(kind)) {
            outAnchorIds.insert(cat.m_anchorId);
        }
    }
    return true;
}

bool LC_HelpPagesProviderCheatsheets::collectPageLinkReferences(const QString& pageId,
                                                                QList<LC_HelpLinkReference>& outReferences) const {
    if (!ownsPdfPage(pageId)) {
        return false;
    }

    if (pageId == groupPageId()) {
        outReferences.append({LC_StringLinkKind::Page, shortcutsPageId(), QString(), QStringLiteral("cheatsheets")});
        outReferences.append({LC_StringLinkKind::Page, commandsPageId(), QString(), QStringLiteral("cheatsheets")});
        return true;
    }

    const SheetKind kind = (pageId == shortcutsPageId()) ? SheetKind::Shortcuts : SheetKind::Commands;
    for (const SheetCategory& cat : collectCategories(kind)) {
        for (const SheetEntry& entry : cat.m_entries) {
            if (!entry.m_visibleInHelp) {
                continue;
            }
            outReferences.append({LC_StringLinkKind::Action, entry.m_actionId, QString(), cat.m_title});
        }
    }
    return true;
}

QString LC_HelpPagesProviderCheatsheets::renderHtmlExportPageBody(const QString& pageId,
                                                                  const QString& parentPageId,
                                                                  const QString& parentTitle,
                                                                  const LC_HelpBrowserWidgetOptions& docsOptions,
                                                                  const LC_HelpHtmlOptions& htmlOptions,
                                                                  const LC_HelpNavLinks& navLinks) const {
    if (!ownsPdfPage(pageId)) {
        return QString();
    }

    QString upHref;
    QString resolvedParentTitle;
    resolveHtmlExportParent(parentPageId, parentTitle, upHref, resolvedParentTitle);

    if (pageId == groupPageId()) {
        return buildGroupBodyFragment(htmlOptions, upHref, resolvedParentTitle, navLinks);
    }

    const SheetKind kind = (pageId == shortcutsPageId()) ? SheetKind::Shortcuts : SheetKind::Commands;
    return buildSheetBodyFragment(kind, collectCategories(kind), docsOptions, htmlOptions,
                                  upHref, resolvedParentTitle, navLinks);
}

LC_ActionInvocationDescriptor LC_HelpPagesProviderCheatsheets::resolveInvocation(const LC_ActionDescriptor& descriptor) const {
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

QList<LC_HelpPagesProviderCheatsheets::SheetCategory> LC_HelpPagesProviderCheatsheets::collectCategories(
    SheetKind kind, bool includeUnassignedShortcuts) const {
    QList<SheetCategory> categories;
    const QString prefix = (kind == SheetKind::Shortcuts) ? shortcutsPageId() : commandsPageId();

    for (const LC_ActionGroupDescriptor* rootGroup : m_registry.rootGroups()) {
        collectGroupCategoriesRecursive(rootGroup, kind, includeUnassignedShortcuts, prefix, categories);
    }

    return categories;
}

void LC_HelpPagesProviderCheatsheets::collectGroupCategoriesRecursive(const LC_ActionGroupDescriptor* group,
                                                                      SheetKind kind,
                                                                      bool includeUnassignedShortcuts,
                                                                      const QString& pageIdPrefix,
                                                                      QList<SheetCategory>& outCategories) const {
    if (group == nullptr) {
        return;
    }

    QList<const LC_ActionDescriptor*> matchingDescriptors;
    for (const QString& actionId : m_registry.actionsOfGroup(group->id())) {
        const LC_ActionDescriptor* desc = m_registry.find(actionId);
        if (desc == nullptr) {
            continue;
        }
        matchingDescriptors.append(desc);
    }

    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(matchingDescriptors.begin(), matchingDescriptors.end(),
              [&collator](const LC_ActionDescriptor* a, const LC_ActionDescriptor* b) {
                  const QString nameA = a->ui().displayName.isEmpty() ? a->id() : a->ui().displayName;
                  const QString nameB = b->ui().displayName.isEmpty() ? b->id() : b->ui().displayName;
                  const int cmp = collator.compare(nameA, nameB);
                  if (cmp != 0) {
                      return cmp < 0;
                  }
                  return a->id() < b->id();
              });

    SheetCategory category;
    category.m_groupId = group->id();
    category.m_anchorId = QStringLiteral("%1-cat-%2").arg(pageIdPrefix, group->id());
    category.m_title = group->title();
    category.m_iconPath = group->icon();

    for (const LC_ActionDescriptor* desc : matchingDescriptors) {
        const LC_ActionInvocationDescriptor invocation = resolveInvocation(*desc);

        if (kind == SheetKind::Shortcuts) {
            if (!includeUnassignedShortcuts && !invocation.hasShortcut()) {
                continue;
            }
        }
        else {
            const bool invocable = desc->capabilities().testFlag(ActionInvocableViaCommandLine)
                                   && invocation.supportsCommand
                                   && (invocation.hasCommand() || invocation.hasKeycode() || !invocation.commandAliases.isEmpty());
            if (!invocable) {
                continue;
            }
        }

        const QString displayName = desc->ui().displayName.isEmpty() ? desc->id() : desc->ui().displayName;

        SheetEntry entry;
        entry.m_actionId = desc->id();
        entry.m_name = displayName;
        entry.m_description = cleanEntryDescription(desc->ui().description, displayName);
        entry.m_iconPath = desc->ui().icon;
        entry.m_shortcutText = invocation.shortcutText;
        entry.m_keycode = invocation.keycode;
        if (kind == SheetKind::Commands) {
            entry.m_triggers = collectUniqueCommandTriggers(invocation);
        }
        entry.m_visibleInHelp = !desc->capabilities().testFlag(ActionNotVisibleInHelp);
        category.m_entries.append(std::move(entry));
    }

    if (!category.m_entries.isEmpty()) {
        outCategories.append(std::move(category));
    }

    for (const LC_ActionGroupDescriptor* childGroup : m_registry.childGroups(group->id())) {
        collectGroupCategoriesRecursive(childGroup, kind, includeUnassignedShortcuts, pageIdPrefix, outCategories);
    }
}

QList<LC_CheatsheetCategory> LC_HelpPagesProviderCheatsheets::toCheatsheetCategories(const QList<SheetCategory>& categories) {
    QList<LC_CheatsheetCategory> result;
    result.reserve(categories.size());

    for (const SheetCategory& cat : categories) {
        LC_CheatsheetCategory outCat;
        outCat.m_title = cat.m_title;
        if (!cat.m_iconPath.isEmpty()) {
            outCat.m_icon = QIcon(cat.m_iconPath);
        }
        outCat.m_entries.reserve(cat.m_entries.size());

        for (const SheetEntry& entry : cat.m_entries) {
            LC_CheatsheetEntry outEntry;
            outEntry.m_name = entry.m_name;
            outEntry.m_description = entry.m_description;
            if (!entry.m_iconPath.isEmpty()) {
                outEntry.m_icon = QIcon(entry.m_iconPath);
            }
            outEntry.m_shortcutText = entry.m_shortcutText;
            outEntry.m_keycode = entry.m_keycode;
            outEntry.m_triggers = entry.m_triggers;
            outEntry.m_isKeyword = false;
            outCat.m_entries.append(std::move(outEntry));
        }

        if (!outCat.m_entries.isEmpty()) {
            result.append(std::move(outCat));
        }
    }
    return result;
}

LC_HelpPagesProviderCheatsheets::SheetCategory LC_HelpPagesProviderCheatsheets::buildFlatCategory(
    const QList<SheetCategory>& categories) {
    QHash<QString, int> nameCounts;
    struct TaggedEntry {
        SheetEntry m_entry;
        QString m_groupTitle;
    };
    QList<TaggedEntry> all;

    for (const SheetCategory& cat : categories) {
        for (const SheetEntry& entry : cat.m_entries) {
            nameCounts[entry.m_name]++;
            all.append({entry, cat.m_title});
        }
    }

    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(all.begin(), all.end(), [&collator](const TaggedEntry& a, const TaggedEntry& b) {
        const int nameCmp = collator.compare(a.m_entry.m_name, b.m_entry.m_name);
        if (nameCmp != 0) {
            return nameCmp < 0;
        }
        const int groupCmp = collator.compare(a.m_groupTitle, b.m_groupTitle);
        if (groupCmp != 0) {
            return groupCmp < 0;
        }
        return a.m_entry.m_actionId < b.m_entry.m_actionId;
    });

    SheetCategory flat;
    flat.m_groupId = QStringLiteral("all");
    flat.m_entries.reserve(all.size());
    for (TaggedEntry& item : all) {
        if (nameCounts.value(item.m_entry.m_name) > 1) {
            item.m_entry.m_groupSuffix = item.m_groupTitle;
        }
        flat.m_entries.append(std::move(item.m_entry));
    }
    return flat;
}

QStringList LC_HelpPagesProviderCheatsheets::buildGroupPrimaryKeywords() const {
    return {
        tr("Cheatsheets"),
        tr("Quick Reference"),
        tr("Keyboard Shortcuts"),
        tr("Command Line Aliases"),
    };
}

QStringList LC_HelpPagesProviderCheatsheets::buildGroupSearchKeywords(bool fullContent) const {
    QStringList keywords = buildGroupPrimaryKeywords();
    if (fullContent) {
        addIfNotEmpty(keywords, tr("Printable and searchable reference sheets for keyboard shortcuts and command line aliases."));
    }
    return keywords;
}

QStringList LC_HelpPagesProviderCheatsheets::buildSheetPrimaryKeywords(SheetKind kind,
                                                                       const QList<SheetCategory>& categories) const {
    QStringList keywords;
    if (kind == SheetKind::Shortcuts) {
        keywords << tr("Keyboard Shortcuts") << tr("Shortcuts") << tr("Keymap") << tr("Cheatsheets");
    }
    else {
        keywords << tr("Command Line Aliases") << tr("Commands") << tr("Aliases") << tr("Keycodes") << tr("Cheatsheets");
    }

    for (const SheetCategory& cat : categories) {
        if (GROUP_BY_CATEGORY) {
            addIfNotEmpty(keywords, cat.m_title);
        }
        for (const SheetEntry& entry : cat.m_entries) {
            addIfNotEmpty(keywords, entry.m_name);
            if (kind == SheetKind::Shortcuts) {
                addIfNotEmpty(keywords, entry.m_shortcutText);
            }
            else {
                addIfNotEmpty(keywords, entry.m_keycode);
                for (const QString& trigger : entry.m_triggers) {
                    addIfNotEmpty(keywords, trigger);
                }
            }
        }
    }

    return keywords;
}

QStringList LC_HelpPagesProviderCheatsheets::buildSheetSearchKeywords(SheetKind kind,
                                                                      const QList<SheetCategory>& categories,
                                                                      bool fullContent) const {
    QStringList keywords = buildSheetPrimaryKeywords(kind, categories);
    if (fullContent && ENTRY_DESCRIPTION_MODE != EntryDescriptionMode::AsTooltip) {
        for (const SheetCategory& cat : categories) {
            for (const SheetEntry& entry : cat.m_entries) {
                addIfNotEmpty(keywords, entry.m_description);
            }
        }
    }
    return keywords;
}

void LC_HelpPagesProviderCheatsheets::updateGroupPageSearchMetadata(LC_HelpPage* page, bool rebuildIndexIfChanged) {
    if (page == nullptr) {
        return;
    }

    const QStringList primaryKeywords = buildGroupPrimaryKeywords();
    const QStringList searchKeywords = buildGroupSearchKeywords(m_searchFullContent);
    page->setPrimarySearchKeywords(primaryKeywords);
    page->setSearchKeywords(searchKeywords);
    applyHighlightFilter(page, true);

    if (rebuildIndexIfChanged && browser() != nullptr && browser()->categoryBrowser() != nullptr) {
        browser()->categoryBrowser()->rebuildSearchIndex();
    }
}

bool LC_HelpPagesProviderCheatsheets::updateSheetPageSearchMetadata(LC_HelpPage* page,
                                                                    SheetKind kind,
                                                                    const QList<SheetCategory>& categories,
                                                                    bool rebuildIndexIfChanged) {
    if (page == nullptr) {
        return false;
    }

    const QStringList primaryKeywords = buildSheetPrimaryKeywords(kind, categories);
    const QStringList searchKeywords = buildSheetSearchKeywords(kind, categories, m_searchFullContent);
    QStringList& lastKeywords = (kind == SheetKind::Shortcuts) ? m_lastShortcutsSearchKeywords : m_lastCommandsSearchKeywords;
    const bool changed = (searchKeywords != lastKeywords);
    lastKeywords = searchKeywords;

    page->setPrimarySearchKeywords(primaryKeywords);
    page->setSearchKeywords(searchKeywords);
    applyHighlightFilter(page, false);

    if (changed && rebuildIndexIfChanged && browser() != nullptr && browser()->categoryBrowser() != nullptr) {
        browser()->categoryBrowser()->rebuildSearchIndex();
    }
    return changed;
}

void LC_HelpPagesProviderCheatsheets::applyHighlightFilter(LC_HelpPage* page, bool isGroupPage) const {
    LC_HelpPagesProvider::applyHighlightFilter(page, m_searchFullContent, [this, isGroupPage](const QTextCursor& match) {
        return isMatchInPrimaryFields(match, isGroupPage);
    });
}

bool LC_HelpPagesProviderCheatsheets::isMatchInPrimaryFields(const QTextCursor& match, bool isGroupPage) const {
    const QTextBlock block = match.block();
    if (!block.isValid()) {
        return false;
    }

    QTextCursor probe(match.document());
    probe.setPosition(qMin(match.selectionStart() + 1, match.selectionEnd()));
    const QTextCharFormat charFmt = probe.charFormat();

    const QString href = charFmt.anchorHref();
    if (href.startsWith(QLatin1Char('#'))
        || href.startsWith(QStringLiteral("cheatsheet://"))
        || href.startsWith(QStringLiteral("page:"))
        || href == QStringLiteral("home")) {
        return isGroupPage && href.startsWith(QStringLiteral("page:")) && charFmt.fontWeight() >= QFont::Bold;
        }

    if (QTextTable* table = match.currentTable(); table != nullptr) {
        const QTextTableCell cell = table->cellAt(match);
        if (!cell.isValid()) {
            return false;
        }
        const QString firstCellText = table->cellAt(0, 0).firstCursorPosition().block().text();
        const bool isInvocationBox = firstCellText.startsWith(tr("Shortcut scheme"))
                                     || firstCellText.startsWith(tr("Command scheme"))
                                     || firstCellText.startsWith(tr("Commands language"));
        if (isInvocationBox) {
            return false;
        }
    }

    return charFmt.fontWeight() >= QFont::Bold;
}

void LC_HelpPagesProviderCheatsheets::renderGroupPage(LC_HelpPage* page) {
    if (browser() == nullptr) {
        return;
    }

    QString upHref = QStringLiteral("home");
    QString upTitle = tr("Home");
    resolveParentLink(page, upHref, upTitle);

    const LC_HelpHtmlOptions htmlOptions = currentHtmlOptions();
    const LC_HelpNavLinks navLinks = browser()->navLinksForPage(groupPageId(), upHref, upTitle);
    const QString body = buildGroupBodyFragment(htmlOptions, upHref, upTitle, navLinks);

    browser()->setHtmlContent(LC_HelpHtmlRenderer::wrapStyledInAppDocument(
        tr("Cheatsheets"), body, currentPalette(), htmlOptions));
}

void LC_HelpPagesProviderCheatsheets::renderSheetPage(LC_HelpPage* page, SheetKind kind, bool preserveScroll) {
    if (browser() == nullptr) {
        return;
    }

    const QList<SheetCategory> categories = collectCategories(kind);
    updateSheetPageSearchMetadata(page, kind, categories, true);

    QString upHref = QStringLiteral("page:") + groupPageId();
    QString upTitle = tr("Cheatsheets");
    resolveParentLink(page, upHref, upTitle);

    const QString pageId = (kind == SheetKind::Shortcuts) ? shortcutsPageId() : commandsPageId();
    const QString title = (kind == SheetKind::Shortcuts) ? tr("Keyboard Shortcuts") : tr("Command Line Aliases");
    const LC_HelpHtmlOptions htmlOptions = currentHtmlOptions();
    const LC_HelpNavLinks navLinks = browser()->navLinksForPage(pageId, upHref, upTitle);
    const QString body = buildSheetBodyFragment(kind, categories, currentOptions(), htmlOptions,
                                                upHref, upTitle, navLinks);
    const QString fullHtml = LC_HelpHtmlRenderer::wrapStyledInAppDocument(title, body, currentPalette(), htmlOptions);

    if (preserveScroll) {
        browser()->setHtmlContentPreservingScroll(fullHtml);
    }
    else {
        browser()->setHtmlContent(fullHtml);
    }
}

void LC_HelpPagesProviderCheatsheets::refreshAfterCustomization(const QString& targetPageId, SheetKind kind) {
    if (browser() == nullptr || browser()->categoryBrowser() == nullptr) {
        return;
    }

    auto* page = dynamic_cast<LC_HelpPage*>(browser()->categoryBrowser()->pageById(targetPageId));
    if (page == nullptr) {
        return;
    }

    const LC_CategoryPageInterface* activePage = browser()->categoryBrowser()->activePage();
    const bool isActive = (activePage != nullptr) && (activePage->id() == targetPageId);
    if (isActive) {
        renderSheetPage(page, kind, true);
    }
    else {
        updateSheetPageSearchMetadata(page, kind, collectCategories(kind), true);
    }
}

QString LC_HelpPagesProviderCheatsheets::buildGroupBodyFragment(const LC_HelpHtmlOptions& htmlOptions,
                                                                const QString& upHref,
                                                                const QString& upTitle,
                                                                const LC_HelpNavLinks& navLinks,
                                                                const QString& pdfBackLinksHtml) const {
    const bool inApp = (htmlOptions.m_mode == LC_HelpRenderMode::InApp);
    const QString backlinkHtml = (inApp || htmlOptions.m_includePdfNavLinks)
                                     ? LC_HelpHtmlRenderer::renderBacklinkHtml(upHref, upTitle)
                                     : QString();

    const int shortcutsCount = countTotalEntries(collectCategories(SheetKind::Shortcuts));
    const int commandsCount = countTotalEntries(collectCategories(SheetKind::Commands));

    QString body;
    if (inApp || htmlOptions.m_multiPageHtml) {
        body += LC_HelpHtmlRenderer::renderPageAnchor(LC_HelpHtmlRenderer::pageAnchorId(groupPageId()));
    }

    body += LC_HelpHtmlRenderer::renderHeader(
        QString(),
        0,
        tr("Cheatsheets"),
        QStringLiteral("<div class=\"doc-action-id\">%1</div>").arg(tr("2 reference sheets").toHtmlEscaped()),
        QString(),
        backlinkHtml);

    body += QStringLiteral("<p class=\"doc-summary\">%1</p>")
                .arg(tr("Quick reference sheets dynamically built from the active shortcuts and command aliases.").toHtmlEscaped());

    body += LC_HelpHtmlRenderer::renderSectionStart(
        QStringLiteral("cheatsheets-sec-sheets"),
        tr("Available Sheets"),
        QString());

    const QString shortcutsHref = LC_HelpHtmlRenderer::formatLinkHref(
        LC_StringLinkKind::Page, shortcutsPageId(), QString(), htmlOptions.m_mode);
    const QString commandsHref = LC_HelpHtmlRenderer::formatLinkHref(
        LC_StringLinkKind::Page, commandsPageId(), QString(), htmlOptions.m_mode);

    const QList<LC_HelpTableColumn> columns = {
        {tr("Sheet").toHtmlEscaped(), true, 0},
        {tr("Entries").toHtmlEscaped(), true, 0},
        {tr("Description").toHtmlEscaped(), false, 0},
    };

    QList<LC_HelpTableRow> rows;
    {
        LC_HelpTableRow row;
        const QString linkHtml = QStringLiteral("<a href=\"%1\"><strong>%2</strong></a>")
                                     .arg(shortcutsHref.toHtmlEscaped(), tr("Keyboard Shortcuts").toHtmlEscaped());
        const QString countText = tr("%1 shortcuts").arg(shortcutsCount);
        const QString descText = tr("Assigned keyboard shortcuts grouped by category.");
        row.m_cellsHtml = {linkHtml, countText.toHtmlEscaped(), descText.toHtmlEscaped()};
        row.m_stackedTitleHtml = linkHtml;
        row.m_stackedTitleSuffixHtml = QStringLiteral(" <span class=\"doc-action-id\">(%1)</span>").arg(countText.toHtmlEscaped());
        row.m_stackedBodyHtml = QStringLiteral("<div class=\"doc-action-id\">%1</div>").arg(descText.toHtmlEscaped());
        rows.append(std::move(row));
    }
    {
        LC_HelpTableRow row;
        const QString linkHtml = QStringLiteral("<a href=\"%1\"><strong>%2</strong></a>")
                                     .arg(commandsHref.toHtmlEscaped(), tr("Command Line Aliases").toHtmlEscaped());
        const QString countText = tr("%1 commands").arg(commandsCount);
        const QString descText = tr("Command keywords, short keycodes, and aliases grouped by category.");
        row.m_cellsHtml = {linkHtml, countText.toHtmlEscaped(), descText.toHtmlEscaped()};
        row.m_stackedTitleHtml = linkHtml;
        row.m_stackedTitleSuffixHtml = QStringLiteral(" <span class=\"doc-action-id\">(%1)</span>").arg(countText.toHtmlEscaped());
        row.m_stackedBodyHtml = QStringLiteral("<div class=\"doc-action-id\">%1</div>").arg(descText.toHtmlEscaped());
        rows.append(std::move(row));
    }

    body += LC_HelpHtmlRenderer::renderDataTable(QStringLiteral("data-table"), columns, rows, htmlOptions.m_compactLayout);
    body += LC_HelpHtmlRenderer::renderFooterNav(pdfBackLinksHtml, htmlOptions, navLinks);
    return body;
}

QString LC_HelpPagesProviderCheatsheets::buildSheetBodyFragment(SheetKind kind,
                                                                const QList<SheetCategory>& categories,
                                                                const LC_HelpBrowserWidgetOptions& docsOptions,
                                                                const LC_HelpHtmlOptions& htmlOptions,
                                                                const QString& upHref,
                                                                const QString& upTitle,
                                                                const LC_HelpNavLinks& navLinks,
                                                                const QString& pdfBackLinksHtml) const {
    const bool inApp = (htmlOptions.m_mode == LC_HelpRenderMode::InApp);
    const QString pageId = (kind == SheetKind::Shortcuts) ? shortcutsPageId() : commandsPageId();
    const QString title = (kind == SheetKind::Shortcuts) ? tr("Keyboard Shortcuts") : tr("Command Line Aliases");
    const int totalItems = countTotalEntries(categories);
    const int categoryCount = static_cast<int>(categories.size());

    const QString backlinkHtml = (inApp || htmlOptions.m_includePdfNavLinks)
                                     ? LC_HelpHtmlRenderer::renderBacklinkHtml(upHref, upTitle)
                                     : QString();

    QString countMeta;
    if (GROUP_BY_CATEGORY) {
        countMeta = (kind == SheetKind::Shortcuts)
                        ? tr("%1 shortcuts across %2 categories").arg(totalItems).arg(categoryCount)
                        : tr("%1 commands across %2 categories").arg(totalItems).arg(categoryCount);
    }
    else {
        countMeta = (kind == SheetKind::Shortcuts)
                        ? tr("%1 shortcuts").arg(totalItems)
                        : tr("%1 commands").arg(totalItems);
    }

    QString body;
    if (inApp || htmlOptions.m_multiPageHtml) {
        body += LC_HelpHtmlRenderer::renderPageAnchor(LC_HelpHtmlRenderer::pageAnchorId(pageId));
    }

    body += LC_HelpHtmlRenderer::renderHeader(
        QString(),
        0,
        title,
        QStringLiteral("<div class=\"doc-action-id\">%1</div>").arg(countMeta.toHtmlEscaped()),
        QString(),
        backlinkHtml);

    body += buildInvocationBox(kind, htmlOptions);

    if (categories.isEmpty()) {
        const QString emptyNotice = (kind == SheetKind::Shortcuts)
                                        ? tr("No keyboard shortcuts are currently assigned.")
                                        : tr("No command line aliases are registered.");
        body += LC_HelpHtmlRenderer::renderNotice(emptyNotice);
        body += LC_HelpHtmlRenderer::renderFooterNav(pdfBackLinksHtml, htmlOptions, navLinks);
        return body;
    }

    if (GROUP_BY_CATEGORY) {
        if (docsOptions.m_includeToc) {
            QList<LC_HelpTocEntry> tocEntries;
            tocEntries.reserve(categories.size());
            for (const SheetCategory& cat : categories) {
                tocEntries.append({cat.m_anchorId, cat.m_title, 2});
            }
            body += LC_HelpHtmlRenderer::renderToc(tr("Categories"), tocEntries);
        }

        for (const SheetCategory& cat : categories) {
            body += renderCategoryHeading(cat.m_anchorId, cat.m_title, htmlOptions);
            body += renderCategoryEntries(kind, cat, htmlOptions);
        }
    }
    else {
        const SheetCategory flatCat = buildFlatCategory(categories);
        body += renderCategoryEntries(kind, flatCat, htmlOptions);
    }

    body += LC_HelpHtmlRenderer::renderFooterNav(pdfBackLinksHtml, htmlOptions, navLinks);
    return body;
}

QString LC_HelpPagesProviderCheatsheets::buildInvocationBox(SheetKind kind, const LC_HelpHtmlOptions& htmlOptions) const {
    const bool inApp = (htmlOptions.m_mode == LC_HelpRenderMode::InApp);
    QList<LC_HelpKeyValueRow> rows;

    if (kind == SheetKind::Shortcuts) {
        QString trailing;
        if (inApp) {
            trailing = QStringLiteral("<a href=\"%1\" title=\"%2\">%3</a>")
                           .arg(CUSTOMIZE_SHORTCUTS_URL.toHtmlEscaped(),
                                tr("Customize keymap").toHtmlEscaped(),
                                tr("Customize...").toHtmlEscaped());
        }
        rows.append({tr("Keymap").toHtmlEscaped(), activeShortcutSchemeName().toHtmlEscaped(), trailing});
    }
    else {
        QString trailing;
        if (inApp) {
            trailing = QStringLiteral("<a href=\"%1\" title=\"%2\">%3</a>")
                           .arg(CUSTOMIZE_COMMANDS_URL.toHtmlEscaped(),
                                tr("Customize command line aliases").toHtmlEscaped(),
                                tr("Customize...").toHtmlEscaped());
        }
        rows.append({tr("Command scheme").toHtmlEscaped(), activeCommandSchemeName().toHtmlEscaped(), trailing});

        const QString langName = activeCommandsLanguageName();
        if (!langName.isEmpty()) {
            rows.append({tr("Commands language").toHtmlEscaped(), langName.toHtmlEscaped(), QString()});
        }
    }

    return LC_HelpHtmlRenderer::renderKeyValueBox(QStringLiteral("doc-invocation"), rows, htmlOptions.m_compactLayout);
}



QString LC_HelpPagesProviderCheatsheets::formatCommandTriggersHtml(const SheetEntry& entry) {
    QStringList formatted;
    const QString keycode = entry.m_keycode.trimmed();
    const bool hasKeycode = !keycode.isEmpty();

    if (hasKeycode) {
        formatted.append(QStringLiteral("<kbd class=\"ph-key\"><strong>%1</strong></kbd>").arg(keycode.toHtmlEscaped()));
    }

    for (const QString& trigger : entry.m_triggers) {
        const QString trimmed = trigger.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        if (hasKeycode && trimmed.compare(keycode, Qt::CaseInsensitive) == 0) {
            continue;
        }
        formatted.append(QStringLiteral("<code class=\"ph-command\"><strong>%1</strong></code>").arg(trimmed.toHtmlEscaped()));
    }

    if (formatted.isEmpty()) {
        return QStringLiteral("<span class=\"ph-none\">%1</span>").arg(tr("None").toHtmlEscaped());
    }
    return formatted.join(QStringLiteral(", "));
}



int LC_HelpPagesProviderCheatsheets::countTotalEntries(const QList<SheetCategory>& categories) {
    int total = 0;
    for (const SheetCategory& cat : categories) {
        total += static_cast<int>(cat.m_entries.size());
    }
    return total;
}

QString LC_HelpPagesProviderCheatsheets::renderCategoryHeading(const QString& anchorId,
                                                               const QString& title,
                                                               const LC_HelpHtmlOptions& htmlOptions) const {
    const QString textColor = (htmlOptions.m_mode == LC_HelpRenderMode::InApp)
                                  ? currentPalette().color(QPalette::Text).name()
                                  : QStringLiteral("#1f2328");

    QString html;
    if (!anchorId.isEmpty()) {
        html += LC_HelpHtmlRenderer::renderPageAnchor(anchorId);
    }
    html += QStringLiteral("<div class=\"section-title\" style=\"color: %1;\">%2</div>")
                .arg(textColor, title.toHtmlEscaped());
    return html;
}

int LC_HelpPagesProviderCheatsheets::computeColumnCount(SheetKind kind, const LC_HelpHtmlOptions& htmlOptions) {
    if (htmlOptions.m_compactLayout) {
        return 1;
    }

    const int estWidth = (htmlOptions.m_maxImageWidthPx > 0) ? (htmlOptions.m_maxImageWidthPx + 48) : 760;
    if (ENTRY_DESCRIPTION_MODE == EntryDescriptionMode::SeparateColumn) {
        return (estWidth >= 1080) ? 2 : 1;
    }

    if (kind == SheetKind::Shortcuts) {
        if (estWidth >= 1020) {
            return 3;
        }
        return (estWidth >= 700) ? 2 : 1;
    }

    return (estWidth >= 780) ? 2 : 1;
}

QString LC_HelpPagesProviderCheatsheets::renderCategoryEntries(SheetKind kind,
                                                               const SheetCategory& category,
                                                               const LC_HelpHtmlOptions& htmlOptions) const {
    const int numCols = computeColumnCount(kind, htmlOptions);
    const int total = static_cast<int>(category.m_entries.size());
    if (numCols <= 1 || total == 0) {
        return renderColumnItemsTable(kind, category.m_entries, htmlOptions);
    }
    const QString colWidthPercent = (numCols == 3) ? QStringLiteral("32%") : QStringLiteral("48%");
    const QString gapWidthPercent = (numCols == 3) ? QStringLiteral("2%") : QStringLiteral("4%");
    const int baseCount = total / numCols;
    const int remainder = total % numCols;

    QString html = QStringLiteral(
        "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" "
        "style=\"border: none; margin-top: 2px; margin-bottom: 10px;\"><tr>");

    int offset = 0;
    for (int col = 0; col < numCols; ++col) {
        if (col > 0) {
            html += QStringLiteral("<td width=\"%1\"></td>").arg(gapWidthPercent);
        }
        const int count = baseCount + ((col < remainder) ? 1 : 0);
        if (count > 0) {
            const QList<SheetEntry> slice = category.m_entries.mid(offset, count);
            html += QStringLiteral("<td width=\"%1\" valign=\"top\">%2</td>")
                        .arg(colWidthPercent, renderColumnItemsTable(kind, slice, htmlOptions));
            offset += count;
        }
        else {
            html += QStringLiteral("<td width=\"%1\" valign=\"top\"></td>").arg(colWidthPercent);
        }
    }

    html += QStringLiteral("</tr></table>");
    return html;
}

QString LC_HelpPagesProviderCheatsheets::renderColumnItemsTable(SheetKind kind,
                                                                const QList<SheetEntry>& entries,
                                                                const LC_HelpHtmlOptions& htmlOptions) const {
    const int iconPx = LC_HelpHtmlRenderer::inlineIconSizePx(htmlOptions);
    const bool showTooltip = (ENTRY_DESCRIPTION_MODE == EntryDescriptionMode::AsTooltip);
    const bool separateCol = (ENTRY_DESCRIPTION_MODE == EntryDescriptionMode::SeparateColumn);
    const bool belowRow = (ENTRY_DESCRIPTION_MODE == EntryDescriptionMode::BelowRow);
    const bool isShortcuts = (kind == SheetKind::Shortcuts);

    QString html = QStringLiteral(
        "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" "
        "style=\"border: none; margin-top: 2px; margin-bottom: 6px;\">");

    for (const SheetEntry& entry : entries) {
        QString iconImgHtml;
        if (!entry.m_iconPath.isEmpty()) {
            const QString iconTitleAttr = (showTooltip && !entry.m_description.isEmpty())
                                              ? QStringLiteral(" title=\"%1\"").arg(entry.m_description.toHtmlEscaped())
                                              : QString();
            iconImgHtml = QStringLiteral("<img src=\"%1\" width=\"%2\" height=\"%2\"%3>")
                              .arg(entry.m_iconPath.toHtmlEscaped())
                              .arg(iconPx)
                              .arg(iconTitleAttr);
        }

        const QString iconCell = QStringLiteral(
                                     "<td class=\"col-compact\" width=\"1%\" align=\"left\" valign=\"middle\" "
                                     "style=\"padding: 2px %1px 2px 0px;\">%2</td>")
                                     .arg(LC_HelpHtmlRenderer::ICON_LIST_SPACING_PX)
                                     .arg(iconImgHtml);

        const QString nameHtml = formatEntryNameHtml(entry, htmlOptions.m_mode, showTooltip);
        const QString triggerHtml = isShortcuts
                                        ? LC_HelpHtmlRenderer::formatShortcutHtml(entry.m_shortcutText, QString())
                                        : formatCommandTriggersHtml(entry);

        QString nameWidthAttr;
        if (separateCol) {
            nameWidthAttr = isShortcuts ? QStringLiteral("width=\"36%\"") : QStringLiteral("width=\"35%\"");
        }
        else if (!isShortcuts) {
            nameWidthAttr = QStringLiteral("width=\"55%\"");
        }

        const QString nameCell = QStringLiteral(
                                     "<td %1 align=\"left\" valign=\"middle\" style=\"padding: 2px 6px 2px 0px;\">%2</td>")
                                     .arg(nameWidthAttr, nameHtml);

        const QString triggerAlign = SHORTCUT_FIRST_COLUMN ? QStringLiteral("left") : QStringLiteral("right");
        const QString triggerPad = SHORTCUT_FIRST_COLUMN
                                       ? QStringLiteral("padding: 2px 8px 2px 0px;")
                                       : QStringLiteral("padding: 2px 0px 2px 8px;");
        const QString triggerCell = isShortcuts
                                        ? QStringLiteral(
                                              "<td class=\"col-compact\" width=\"1%\" align=\"%1\" valign=\"middle\" style=\"%2\">%3</td>")
                                              .arg(triggerAlign, triggerPad, triggerHtml)
                                        : QStringLiteral(
                                              "<td width=\"%1\" align=\"%2\" valign=\"middle\" style=\"%3\">%4</td>")
                                              .arg(separateCol ? QStringLiteral("28%") : QStringLiteral("45%"),
                                                   triggerAlign, triggerPad, triggerHtml);

        html += QStringLiteral("<tr>");
        if (separateCol) {
            const QString descWidthAttr = isShortcuts ? QString() : QStringLiteral("width=\"37%\"");
            const QString descHtml = entry.m_description.isEmpty()
                                         ? QString()
                                         : QStringLiteral("<div class=\"doc-action-id\">%1</div>").arg(entry.m_description.toHtmlEscaped());
            const QString descCell = QStringLiteral(
                                         "<td %1 align=\"left\" valign=\"middle\" style=\"padding: 2px 6px 2px 0px;\">%2</td>")
                                         .arg(descWidthAttr, descHtml);
            if (SHORTCUT_FIRST_COLUMN) {
                html += triggerCell + iconCell + nameCell + descCell;
            }
            else {
                html += iconCell + nameCell + descCell + triggerCell;
            }
        }
        else {
            if (SHORTCUT_FIRST_COLUMN) {
                html += triggerCell + iconCell + nameCell;
            }
            else {
                html += iconCell + nameCell + triggerCell;
            }
        }
        html += QStringLiteral("</tr>");

        if (belowRow && !entry.m_description.isEmpty()) {
            const QString descDiv = QStringLiteral("<div class=\"doc-action-id\">%1</div>")
                                        .arg(entry.m_description.toHtmlEscaped());
            if (SHORTCUT_FIRST_COLUMN) {
                html += QStringLiteral(
                            "<tr><td></td><td></td>"
                            "<td align=\"left\" valign=\"top\" style=\"padding: 0px 0px 4px 0px;\">%1</td></tr>")
                            .arg(descDiv);
            }
            else {
                html += QStringLiteral(
                            "<tr><td></td>"
                            "<td colspan=\"2\" align=\"left\" valign=\"top\" style=\"padding: 0px 0px 4px 0px;\">%1</td></tr>")
                            .arg(descDiv);
            }
        }
    }

    html += QStringLiteral("</table>");
    return html;
}

QString LC_HelpPagesProviderCheatsheets::formatEntryNameHtml(const SheetEntry& entry,
                                                             LC_HelpRenderMode mode,
                                                             bool includeTooltip) {
    const QString escapedName = entry.m_name.toHtmlEscaped();
    const QString titleAttr = (includeTooltip && !entry.m_description.isEmpty())
                                  ? QStringLiteral(" title=\"%1\"").arg(entry.m_description.toHtmlEscaped())
                                  : QString();
    const QString suffixHtml = entry.m_groupSuffix.isEmpty()
                                   ? QString()
                                   : QStringLiteral(" <span class=\"doc-action-id\">(%1)</span>")
                                         .arg(entry.m_groupSuffix.toHtmlEscaped());

    QString mainHtml;
    if (!entry.m_visibleInHelp) {
        if (!titleAttr.isEmpty()) {
            mainHtml = QStringLiteral("<span%1><strong>%2</strong></span>").arg(titleAttr, escapedName);
        }
        else {
            mainHtml = QStringLiteral("<strong>%1</strong>").arg(escapedName);
        }
        return mainHtml + suffixHtml;
    }

    const QString href = LC_HelpHtmlRenderer::formatLinkHref(
        LC_StringLinkKind::Action, entry.m_actionId, QString(), mode);
    if (href.isEmpty()) {
        if (!titleAttr.isEmpty()) {
            mainHtml = QStringLiteral("<span%1><strong>%2</strong></span>").arg(titleAttr, escapedName);
        }
        else {
            mainHtml = QStringLiteral("<strong>%1</strong>").arg(escapedName);
        }
        return mainHtml + suffixHtml;
    }

    return QStringLiteral("<a href=\"%1\"%2><strong>%3</strong></a>%4")
        .arg(href.toHtmlEscaped(), titleAttr, escapedName, suffixHtml);
}
