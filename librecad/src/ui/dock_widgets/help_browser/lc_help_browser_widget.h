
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

#ifndef LC_DOCS_BROWSER_WIDGET_H
#define LC_DOCS_BROWSER_WIDGET_H

#include <functional>
#include <memory>
#include <QString>
#include <QUrl>
#include <QIcon>
#include <QList>
#include <vector>
#include <QTextEdit>
#include "lc_graphicviewawarewidget.h"
#include "lc_help_browser_widget_options.h"
#include "lc_help_html_renderer.h"
#include "rs.h"

class LC_HelpInspector;
struct LC_HelpBrowserWidgetOptions;
class QHelpEvent;
class QEvent;
class QFrame;
class QKeyEvent;
class QLayout;
class QLineEdit;
class QListView;
class QMoveEvent;
class QResizeEvent;
class QShowEvent;
class QStandardItemModel;
class QTextBrowser;
class LC_CategoryBrowserWidget;
class LC_HelpPage;
class LC_HelpPagesProvider;
class LC_StructuredDocRegistryBase;
struct LC_HelpHomePageSection;

class LC_PrintableIconDocument;
class LC_SettingsGroupBase;
class RS_GraphicView;

namespace Ui {
    class LC_HelpBrowserWidget;
}

class LC_HelpBrowserWidget : public LC_GraphicViewAwareWidget {
    Q_OBJECT
public:
    using ActionTypeHandler = std::function<bool(RS2::ActionType)>;
    using AnchorHandler = std::function<void(const QUrl&)>;
    using ExportPdfHandler = std::function<void()>;
    using TransientRefreshHandler = std::function<void()>;

    explicit LC_HelpBrowserWidget(QWidget* parent = nullptr,
                                  const char* name = nullptr,
                                  QAction* uiInspectorAction = nullptr,
                                  Qt::WindowFlags f = {});
    ~LC_HelpBrowserWidget() override;

    void setGraphicView(RS_GraphicView* gview) override;
    RS_GraphicView* getGraphicView() {return m_graphicView;}
    bool hasGraphicView() const;

    void addProvider(std::unique_ptr<LC_HelpPagesProvider> provider);
    /*
     * Hands the widget the structured manual. Call it before adding the provider that reads it:
     * the provider only holds a reference, so the registry has to be in place already and has to
     * live as long as the page set does - which is why the widget, not the factory, owns it.
     */
    void setStructuredDocRegistry(std::unique_ptr<LC_StructuredDocRegistryBase> registry);
    void registerPage(std::unique_ptr<LC_HelpPage> page);
    void finalizePages();

    bool selectTopic(const QString& pageId, const QString& anchor = QString());
    bool hasTopic(const QString& pageId) const;
    bool hasPage(const QString& pageId) const;
    // fixme - sand - probably need to remove these method...
    bool showAction(const QString& actionId);
    bool showAction(RS2::ActionType actionType);
    bool hasAction(const QString& actionId) const;

    bool showGroup(const QString& groupId);

    void showHome();
    void showWhatsThis(const QString& title, const QString& whatsThisText);

    void setHtmlContent(const QString& html, const QString& anchor = QString());
    void setHtmlContentPreservingScroll(const QString& html);

    void setTransientPageRefresh(TransientRefreshHandler handler);
    bool hasTransientPage() const;
    void refreshActivePagePreservingScroll();

    LC_HelpNavLinks navLinksForPage(const QString& pageId,
                                    const QString& upHref = QString(),
                                    const QString& upTargetTitle = QString(),
                                    bool ignoreSearchFilter = false) const;
    LC_HelpHtmlOptions htmlOptions() const;
    int maxImageWidthPx() const;

    bool isCompactLayout() const;
    void setCompactWidthThreshold(int widthPx);
    int compactWidthThreshold() const;

    void setTreeVisible(bool visible);
    bool isTreeVisible() const;

    void setExportPdfEnabled(bool enabled);
    void setExportPdfHandler(ExportPdfHandler handler);
    void setAnchorHandler(AnchorHandler handler);
    void setActionTypeHandler(ActionTypeHandler handler);

    QLineEdit* getSearchEditor() const;
    QString activeSearchFilter() const;
    QStringList searchResultPageIds(const QString& filterText) const;

    QTextBrowser* textBrowser() const;
    LC_PrintableIconDocument* document() const;
    LC_CategoryBrowserWidget* categoryBrowser() const;

    void saveState(LC_SettingsGroupBase& group, bool savePositions) const;
    void loadState(LC_SettingsGroupBase& group, bool loadPosition);

    const LC_HelpBrowserWidgetOptions& docsOptions() const;
    LC_HelpBrowserWidgetOptions& docsOptions();

    void setShowToolHelpWhenToolInvoked(bool show);
    bool getShowToolHelpWhenToolInvoked() const;

    bool eventFilter(QObject* watched, QEvent* event) override;

    void setUIInspectorActive(bool on);

    void setHelpInspector(LC_HelpInspector* helpInspector);
signals:
    void escape();
    void layoutContextChanged();
    void optionsChanged();
    void graphicViewAvailabilityChanged(bool available);

public slots:
    void onAnchorClicked(const QUrl& url);

protected:
    QLayout* getTopLevelLayout() const override;

    void keyPressEvent(QKeyEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void changeEvent(QEvent* event) override;

private slots:
    void onToggleTreeClicked(bool checked);
    void onHomeClicked();
    void onExportPdfClicked();
    void onShowCurrentToolHelp();
    void onOptionsClicked();

private:
    void handleDefaultAnchor(const QUrl& url);

    void ensureInitialized();
    void registerUnifiedHomePage();
    void registerDefaultPlaceholderHome();
    QList<LC_HelpHomePageSection> collectUniqueHomeSections() const;
    QString buildHomeHtml(const QList<LC_HelpHomePageSection>& sections) const;
    bool doHasTopic(const QString& pageId) const;
    void applyHomeHighlightFilter(LC_HelpPage* homePage) const;
    void validatePageLinks() const;

    void updateCompactLayoutState(bool emitSignal = true);
    void updateDocumentIconSize();
    void reapplySearchHighlights();
    void updateHoverState(const QPoint& viewportPos);
    void clearHoverState();
    void applyExtraSelections();
    QColor hoverLinkColor() const;
    bool handleViewportToolTip(QHelpEvent* helpEvent);

    void initSearchResultsOverlay();
    void updateToolbarForTreeVisibility(bool visible);
    void updateSearchResultsOverlay(bool showIfNonEmpty);
    void populateSearchResultsModel(const QString& filterText);

    struct SearchMatchEntry {
        QString m_pageId;
        QString m_displayName;
        QString m_breadcrumb;
        QIcon m_icon;
        QString m_toolTip;
        int m_score{0};
    };

    QList<SearchMatchEntry> collectSearchMatches(const QString& filterText, bool sortByScore) const;
    void collectMatchingSearchItems(const QModelIndex& parentProxyIndex,
                                    const QString& filterText,
                                    QList<SearchMatchEntry>& entries) const;

    void showSearchResultsOverlay();
    void hideSearchResultsOverlay();
    void repositionSearchResultsOverlay();
    void moveSearchSelection(int delta);
    void activateSearchResultIndex(const QModelIndex& index);
    bool isPointInsideSearchWidgets(const QPoint& globalPos) const;

    void exportManualToPdf();

    QString buildHomeBodyFragment(const QList<LC_HelpHomePageSection>& sections,
                                  const LC_HelpHtmlOptions& htmlOpts,
                                  bool includePlaceholderLegend) const;
    QString buildWhatsThisHtml(const QString& title, const QString& whatsThisText) const;

    std::unique_ptr<Ui::LC_HelpBrowserWidget> ui;
    LC_PrintableIconDocument* m_document{nullptr};
    /*
     * Declared before m_providers on purpose: members are destroyed in reverse declaration order,
     * and the structured provider reads this registry through a reference, so the providers must
     * go first.
     */
    std::unique_ptr<LC_StructuredDocRegistryBase> m_structuredDocRegistry;
    std::vector<std::unique_ptr<LC_HelpPagesProvider>> m_providers;
    ActionTypeHandler m_actionTypeHandler;
    AnchorHandler m_anchorHandler;
    ExportPdfHandler m_exportPdfHandler;
    TransientRefreshHandler m_transientRefreshHandler;
    QFrame* m_searchOverlay{nullptr};
    QListView* m_searchResultsView{nullptr};
    QStandardItemModel* m_searchResultsModel{nullptr};
    bool m_appFilterInstalled{false};
    int m_compactWidthThreshold{480};
    bool m_isCompactLayout{false};
    int m_maxImageWidthPx{0};
    int m_lastImageWidthBucket{0};
    bool m_finalized{false};
    bool m_hasGraphicView{false};
    bool m_preserveScrollOnNextHtml{false};
    bool m_suppressSearchRefresh{false};
    QString m_pendingAnchor;
    LC_HelpBrowserWidgetOptions m_options;
    QList<QTextEdit::ExtraSelection> m_searchExtraSelections;
    QList<QTextEdit::ExtraSelection> m_hoverExtraSelections;
    QString m_hoveredAnchor;
    int m_hoveredRangeStart{-1};
    int m_hoveredRangeEnd{-1};
    RS_GraphicView* m_graphicView{nullptr};
    std::unique_ptr<LC_HelpInspector> m_helpInspector{nullptr};
};

#endif
