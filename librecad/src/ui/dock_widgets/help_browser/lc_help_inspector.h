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

#ifndef LC_HELP_INSPECTOR_H
#define LC_HELP_INSPECTOR_H

#include <functional>
#include <optional>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QString>

class QMdiSubWindow;
class QMdiArea;
class QTabBar;
class QToolBar;
class QMenuBar;
class QAction;
class QEvent;
class QMenu;
class QPoint;
class QToolButton;
class QWidget;
class LC_HelpBrowserWidget;
class LC_HelpHighlightOverlay;

class LC_HelpInspector : public QObject {
    Q_OBJECT
public:
    enum class HelpBrowserPolicy {
        InspectAll,
        AllowDocumentLinks,
        ExcludeHelpBrowser
    };

    constexpr static const char* PROPERTY_NAME_HELP_TOPIC = "whats_this:help_topic";

    using BoundaryPredicate = std::function<bool(const QWidget*)>;

    explicit LC_HelpInspector(LC_HelpBrowserWidget* helpBrowser, QObject* parent = nullptr);
    ~LC_HelpInspector() override;

    void setActive(bool active);
    bool isActive() const;

    void setToggleAction(QAction* action);
    QAction* toggleAction() const;

    void addExcludedWidget(QWidget* widget);
    void removeExcludedWidget(QWidget* widget);

    void setNoHelpTopic(const QString& topic);
    const QString& noHelpTopic() const;

    void setHelpBrowserPolicy(HelpBrowserPolicy policy);
    HelpBrowserPolicy helpBrowserPolicy() const;

    void setBoundaryPredicate(BoundaryPredicate predicate);

    void setHighlightEnabled(bool enabled);
    bool isHighlightEnabled() const;

    bool eventFilter(QObject* watched, QEvent* event) override;

    static void setWidgetHelpTopic(QWidget* w, QString topic, bool group = false);
    static void setActionHelpTopic(QAction* w, QString topic, bool group = false);
    static void setSameWidgetHelpTopic(QWidget* target, QWidget* src);
    static bool hasWidgetHelpTopic(QWidget* w);

signals:
    void activeChanged(bool active);
    void helpRequested();

private:
    enum class TargetKind {
        PassThrough,
        Action,
        Topic,
        WhatsThis,
        NoHelp
    };

    struct ResolvedTarget {
        TargetKind m_kind{TargetKind::NoHelp};
        QString m_id;
        QString m_anchor;
        QString m_title;
        QString m_whatsThis;
        QPointer<QWidget> m_highlightWidget;
        QRect m_highlightLocalRect;
        std::optional<Qt::CursorShape> m_cursorShape;
        bool m_closeActivePopupOnDispatch{false};
    };

    void syncToggleActionState(bool active);
    void applyCursor(std::optional<Qt::CursorShape> shape);
    void updateHoverFeedback(const QPoint& globalPos);
    void updateHighlight(const ResolvedTarget& target);
    void clearHighlight();

    bool handleKeyPress(QEvent* event);
    bool handleMousePress(QObject* watched, QEvent* event);
    bool handleMouseRelease(QObject* watched, QEvent* event);

    ResolvedTarget resolveTargetAt(const QPoint& globalPos) const;
    ResolvedTarget resolveMenuTarget(QMenu* menu, const QPoint& globalPos) const;
    ResolvedTarget resolveMenuBarTarget(QMenuBar* menuBar, const QPoint& globalPos) const;
    ResolvedTarget resolveDockTabBarWidget(QTabBar* tabBar) const;
    ResolvedTarget resolveDocumentTabBarTarget(QTabBar* tabBar) const;
    ResolvedTarget resolveToolBarTarget(QToolBar* toolBar, const QPoint& globalPos) const;
    ResolvedTarget resolveToolButtonTarget(QToolButton* button, const QPoint& globalPos) const;
    ResolvedTarget resolveMdiAreaTarget(QMdiArea* mdiArea) const;
    ResolvedTarget resolveActionData(const QAction* action,
                                     QWidget* highlightWidget,
                                     const QRect& highlightRect,
                                     bool closePopup) const;
    ResolvedTarget resolveSingleWidgetTarget(QWidget* widget) const;
    ResolvedTarget resolveWidgetHierarchy(QWidget* startWidget) const;
    ResolvedTarget resolveTopicTarget(QWidget* highlightWidget,
                                      const QRect& highlightRect,
                                      const QString& topicId,
                                      bool closePopup) const;

    bool isExcludedWidget(const QWidget* widget) const;
    bool isToggleAction(const QAction* action) const;
    bool isBoundaryWidget(const QWidget* widget) const;
    bool isInsideHelpBrowser(const QWidget* widget) const;
    bool isOverDocumentLink(const QWidget* widget, const QPoint& globalPos) const;
    bool isPointOnToolButtonMenuArrow(const QToolButton* button, const QPoint& localPos) const;

    static QTabBar* findTargetTabBar(QWidget* widget);
    static bool isDockTabBar(const QTabBar* tabBar);
    static bool isDocumentTabBar(const QTabBar* tabBar);
    static QMdiArea* findDirectMdiArea(QWidget* widget);
    static QMdiSubWindow* findEnclosingMdiSubWindow(QWidget* widget);

    void dispatchTarget(const ResolvedTarget& target);
    static void splitTopicAndAnchor(const QString& rawValue, QString& pageId, QString& anchor);
    static QString extractWidgetTitle(const QWidget* widget);
    static QString stripMnemonic(const QString& text);

    QPointer<LC_HelpBrowserWidget> m_helpBrowser;
    QPointer<QAction> m_toggleAction;
    QList<QPointer<QWidget>> m_excludedWidgets;
    QPointer<LC_HelpHighlightOverlay> m_highlightOverlay;
    BoundaryPredicate m_boundaryPredicate;

    QString m_noHelpTopic{QStringLiteral("ui-no-help")};
    HelpBrowserPolicy m_helpBrowserPolicy{HelpBrowserPolicy::AllowDocumentLinks};

    bool m_active{false};
    bool m_highlightEnabled{true};
    bool m_overrideCursorActive{false};
    Qt::CursorShape m_currentCursorShape{Qt::ArrowCursor};
    bool m_consumeNextRelease{false};
    QPoint m_lastHoverGlobalPos;
    bool m_hasLastHoverPos{false};
};

#endif
