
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

#ifndef LC_HELP_PAGES_PROVIDER_CHEATSHEETS_H
#define LC_HELP_PAGES_PROVIDER_CHEATSHEETS_H

#include <QList>
#include <QString>
#include <QStringList>
#include <memory>

#include "lc_action_invocation_descriptor.h"
#include "lc_cheatsheet_generator.h"
#include "lc_help_browser_widget_options.h"
#include "lc_help_html_renderer.h"
#include "lc_help_pages_provider.h"

class LC_ShortcutsManager;
class LC_ActionGroupManager;
class QTextCursor;
class QWidget;
class LC_ActionDescriptor;
class LC_ActionDescriptorRegistryBase;
class LC_ActionGroupDescriptor;
class LC_ActionInvocationResolver;
class LC_HelpPage;

class LC_HelpPagesProviderCheatsheets : public LC_HelpPagesProvider {
    Q_DECLARE_TR_FUNCTIONS(LC_HelpPagesProviderCheatsheets)
public:
    struct SheetEntry {
        QString m_actionId;
        QString m_name;
        QString m_groupSuffix;
        QString m_description;
        QString m_iconPath;
        QString m_shortcutText;
        QString m_keycode;
        QStringList m_triggers;
        bool m_visibleInHelp{true};
    };

    struct SheetCategory {
        QString m_groupId;
        QString m_anchorId;
        QString m_title;
        QString m_iconPath;
        QList<SheetEntry> m_entries;
    };

    LC_HelpPagesProviderCheatsheets(LC_ActionDescriptorRegistryBase& registry,
                                    std::unique_ptr<LC_ActionInvocationResolver> resolver,
                                    LC_ShortcutsManager* shortcutsManager,
                                    QString parentPageId = QString(),
                                    int sortWeight = 1500);
    ~LC_HelpPagesProviderCheatsheets() override;

    static QString groupPageId();
    static QString shortcutsPageId();
    static QString commandsPageId();

    void populate(LC_HelpBrowserWidget* browser) override;
    bool handleAnchorClicked(const QUrl& url) override;
    void onOptionsChanged(const LC_HelpBrowserWidgetOptions& options) override;
    QList<LC_HelpHomePageSection> homeSections() const override;

    bool supportsCustomExport(const QString& pageId) const override;
    bool exportCustomPage(QWidget* parent, const QString& pageId) const override;

    int pdfSortOrder() const override;
    bool ownsPdfPage(const QString& pageId) const override;
    bool isPdfGroupPage(const QString& pageId) const override;
    bool appendPdfSinglePageChunk(const QString& pageId,
                                  const QString& parentPageId,
                                  const QString& parentTitle,
                                  const LC_HelpExportOptions& pdfOptions,
                                  const LC_HelpBrowserWidgetOptions& docsOptions,
                                  const LC_HelpHtmlOptions& htmlOptions,
                                  bool breakBefore,
                                  QList<LC_HelpPdfChunk>& outChunks) const override;
    bool appendPdfTreeNodeChunk(const QString& pageId,
                                int depth,
                                const QString& parentPageId,
                                const QString& parentTitle,
                                const LC_HelpExportOptions& pdfOptions,
                                const LC_HelpBrowserWidgetOptions& docsOptions,
                                const LC_HelpHtmlOptions& htmlOptions,
                                bool& hasEmittedContent,
                                QList<LC_HelpPdfChunk>& outChunks) const override;

    bool collectPageAnchorIds(const QString& pageId, QSet<QString>& outAnchorIds) const override;
    bool collectPageLinkReferences(const QString& pageId, QList<LC_HelpLinkReference>& outReferences) const override;

    QString renderHtmlExportPageBody(const QString& pageId,
                                     const QString& parentPageId,
                                     const QString& parentTitle,
                                     const LC_HelpBrowserWidgetOptions& docsOptions,
                                     const LC_HelpHtmlOptions& htmlOptions,
                                     const LC_HelpNavLinks& navLinks) const override;

protected:
    virtual QString activeShortcutSchemeName() const;
    virtual QString activeCommandSchemeName() const;
    virtual QString activeCommandsLanguageName() const;

private:
    enum class SheetKind {
        Shortcuts,
        Commands
    };

        LC_ActionInvocationDescriptor resolveInvocation(const LC_ActionDescriptor& descriptor) const;
    QList<SheetCategory> collectCategories(SheetKind kind, bool includeUnassignedShortcuts = false) const;
    void collectGroupCategoriesRecursive(const LC_ActionGroupDescriptor* group,
                                         SheetKind kind,
                                         bool includeUnassignedShortcuts,
                                         const QString& pageIdPrefix,
                                         QList<SheetCategory>& outCategories) const;
    static QList<LC_CheatsheetCategory> toCheatsheetCategories(const QList<SheetCategory>& categories);
    static SheetCategory buildFlatCategory(const QList<SheetCategory>& categories);

    QStringList buildGroupPrimaryKeywords() const;
    QStringList buildGroupSearchKeywords(bool fullContent) const;
    QStringList buildSheetPrimaryKeywords(SheetKind kind, const QList<SheetCategory>& categories) const;
    QStringList buildSheetSearchKeywords(SheetKind kind, const QList<SheetCategory>& categories, bool fullContent) const;

    void updateGroupPageSearchMetadata(LC_HelpPage* page, bool rebuildIndexIfChanged);
    bool updateSheetPageSearchMetadata(LC_HelpPage* page,
                                       SheetKind kind,
                                       const QList<SheetCategory>& categories,
                                       bool rebuildIndexIfChanged);
    void applyHighlightFilter(LC_HelpPage* page, bool isGroupPage) const;
    bool isMatchInPrimaryFields(const QTextCursor& match, bool isGroupPage) const;

    void renderGroupPage(LC_HelpPage* page);
    void renderSheetPage(LC_HelpPage* page, SheetKind kind, bool preserveScroll);
    void refreshAfterCustomization(const QString& targetPageId, SheetKind kind);

    QString buildGroupBodyFragment(const LC_HelpHtmlOptions& htmlOptions,
                                   const QString& upHref,
                                   const QString& upTitle,
                                   const LC_HelpNavLinks& navLinks,
                                   const QString& pdfBackLinksHtml = QString()) const;
    QString buildSheetBodyFragment(SheetKind kind,
                                   const QList<SheetCategory>& categories,
                                   const LC_HelpBrowserWidgetOptions& docsOptions,
                                   const LC_HelpHtmlOptions& htmlOptions,
                                   const QString& upHref,
                                   const QString& upTitle,
                                   const LC_HelpNavLinks& navLinks,
                                   const QString& pdfBackLinksHtml = QString()) const;
    QString buildInvocationBox(SheetKind kind, const LC_HelpHtmlOptions& htmlOptions) const;
    QString renderCategoryHeading(const QString& anchorId,
                                  const QString& title,
                                  const LC_HelpHtmlOptions& htmlOptions) const;

    QString renderCategoryEntries(SheetKind kind,
                                  const SheetCategory& category,
                                  const LC_HelpHtmlOptions& htmlOptions) const;
    QString renderColumnItemsTable(SheetKind kind,
                                   const QList<SheetEntry>& entries,
                                   const LC_HelpHtmlOptions& htmlOptions) const;
    static int computeColumnCount(SheetKind kind, const LC_HelpHtmlOptions& htmlOptions);
    static QString formatCommandTriggersHtml(const SheetEntry& entry);
    static QString formatEntryNameHtml(const SheetEntry& entry, LC_HelpRenderMode mode, bool includeTooltip);
    static int countTotalEntries(const QList<SheetCategory>& categories);

    LC_ActionDescriptorRegistryBase& m_registry;
    std::unique_ptr<LC_ActionInvocationResolver> m_resolver;
    QString m_parentPageId;
    int m_sortWeight{300};
    bool m_searchFullContent{false};
    QStringList m_lastShortcutsSearchKeywords;
    QStringList m_lastCommandsSearchKeywords;

    LC_ShortcutsManager* m_shortcutsManager = nullptr;
};

#endif
