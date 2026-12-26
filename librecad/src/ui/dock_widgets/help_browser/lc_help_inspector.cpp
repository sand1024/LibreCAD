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

#include "lc_help_inspector.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCursor>
#include <QDockWidget>
#include <QEvent>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHoverEvent>
#include <QKeyEvent>
#include <QMainWindow>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QStyle>
#include <QStyleOptionToolButton>
#include <QTextBrowser>
#include <QToolBar>
#include <QToolButton>
#include <QWidget>
#include "lc_help_browser_widget.h"

class LC_HelpHighlightOverlay : public QWidget {
public:
    explicit LC_HelpHighlightOverlay(QWidget* parent = nullptr)
        : QWidget(parent) {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setFocusPolicy(Qt::NoFocus);
        hide();
    }

    void setHasHelp(bool hasHelp) {
        if (m_hasHelp != hasHelp) {
            m_hasHelp = hasHelp;
            update();
        }
    }

protected:
    void paintEvent([[maybe_unused]] QPaintEvent* event) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, false);

        QColor borderColor = m_hasHelp
                                 ? palette().color(QPalette::Highlight)
                                 : QColor(180, 70, 70);
        QColor fillColor = borderColor;
        fillColor.setAlpha(28);

        const QRect drawRect = rect().adjusted(1, 1, -1, -1);
        painter.fillRect(drawRect, fillColor);

        QPen pen(borderColor, 2);
        painter.setPen(pen);
        painter.drawRect(drawRect);
    }

private:
    bool m_hasHelp{true};
};

LC_HelpInspector::LC_HelpInspector(LC_HelpBrowserWidget* helpBrowser, QObject* parent)
    : QObject(parent)
    , m_helpBrowser(helpBrowser) {
}

LC_HelpInspector::~LC_HelpInspector() {
    setActive(false);
    if (m_highlightOverlay != nullptr) {
        m_highlightOverlay->setParent(nullptr);
        delete m_highlightOverlay;
        m_highlightOverlay = nullptr;
    }
}

void LC_HelpInspector::setActive(bool active) {
    if (m_active == active) {
        return;
    }

    m_active = active;
    m_consumeNextRelease = false;
    m_hasLastHoverPos = false;

    if (m_active) {
        if (QCoreApplication::instance() != nullptr) {
            QCoreApplication::instance()->installEventFilter(this);
        }
        syncToggleActionState(true);
        updateHoverFeedback(QCursor::pos());
    }
    else {
        if (QCoreApplication::instance() != nullptr) {
            QCoreApplication::instance()->removeEventFilter(this);
        }
        clearHighlight();
        applyCursor(std::nullopt);
        syncToggleActionState(false);
    }

    emit activeChanged(m_active);
}

bool LC_HelpInspector::isActive() const {
    return m_active;
}

void LC_HelpInspector::setToggleAction(QAction* action) {
    if (m_toggleAction == action) {
        return;
    }
    if (m_toggleAction != nullptr) {
        disconnect(m_toggleAction, &QAction::toggled, this, &LC_HelpInspector::setActive);
    }
    m_toggleAction = action;
    if (m_toggleAction != nullptr) {
        m_toggleAction->setCheckable(true);
        syncToggleActionState(m_active);
        connect(m_toggleAction, &QAction::toggled, this, &LC_HelpInspector::setActive);
    }
}

QAction* LC_HelpInspector::toggleAction() const {
    return m_toggleAction;
}

void LC_HelpInspector::addExcludedWidget(QWidget* widget) {
    if (widget == nullptr) {
        return;
    }
    for (const QPointer<QWidget>& existing : m_excludedWidgets) {
        if (existing == widget) {
            return;
        }
    }
    m_excludedWidgets.append(widget);
}

void LC_HelpInspector::removeExcludedWidget(QWidget* widget) {
    if (widget == nullptr) {
        return;
    }
    m_excludedWidgets.removeIf([widget](const QPointer<QWidget>& item) {
        return item == nullptr || item == widget;
    });
}

void LC_HelpInspector::setNoHelpTopic(const QString& topic) {
    m_noHelpTopic = topic;
}

const QString& LC_HelpInspector::noHelpTopic() const {
    return m_noHelpTopic;
}

void LC_HelpInspector::setHelpBrowserPolicy(HelpBrowserPolicy policy) {
    m_helpBrowserPolicy = policy;
}

LC_HelpInspector::HelpBrowserPolicy LC_HelpInspector::helpBrowserPolicy() const {
    return m_helpBrowserPolicy;
}

void LC_HelpInspector::setBoundaryPredicate(BoundaryPredicate predicate) {
    m_boundaryPredicate = std::move(predicate);
}

void LC_HelpInspector::setHighlightEnabled(bool enabled) {
    m_highlightEnabled = enabled;
    if (!m_highlightEnabled) {
        clearHighlight();
    }
}

bool LC_HelpInspector::isHighlightEnabled() const {
    return m_highlightEnabled;
}

void LC_HelpInspector::syncToggleActionState(bool active) {
    if (m_toggleAction != nullptr && m_toggleAction->isChecked() != active) {
        const QSignalBlocker blocker(m_toggleAction);
        m_toggleAction->setChecked(active);
    }
}

void LC_HelpInspector::applyCursor(std::optional<Qt::CursorShape> shape) {
    if (!shape.has_value()) {
        if (m_overrideCursorActive) {
            QGuiApplication::restoreOverrideCursor();
            m_overrideCursorActive = false;
        }
        return;
    }

    if (!m_overrideCursorActive) {
        QGuiApplication::setOverrideCursor(*shape);
        m_overrideCursorActive = true;
        m_currentCursorShape = *shape;
    }
    else if (m_currentCursorShape != *shape) {
        QGuiApplication::changeOverrideCursor(*shape);
        m_currentCursorShape = *shape;
    }
}

bool LC_HelpInspector::eventFilter(QObject* watched, QEvent* event) {
    if (!m_active || event == nullptr || watched == nullptr) {
        return QObject::eventFilter(watched, event);
    }

    if (m_highlightOverlay != nullptr && watched == m_highlightOverlay) {
        return QObject::eventFilter(watched, event);
    }

    switch (event->type()) {
        case QEvent::KeyPress: {
            return handleKeyPress(event);
        }
        case QEvent::MouseMove: {
            if (watched->isWindowType() || watched->isWidgetType()) {
                const auto* mouseEvent = static_cast<QMouseEvent*>(event);
                const QPoint globalPos = mouseEvent->globalPosition().toPoint();
                if (!m_hasLastHoverPos || m_lastHoverGlobalPos != globalPos) {
                    m_lastHoverGlobalPos = globalPos;
                    m_hasLastHoverPos = true;
                    updateHoverFeedback(globalPos);
                }
            }
            break;
        }
        case QEvent::HoverMove: {
            if (watched->isWidgetType()) {
                const auto* hoverEvent = static_cast<QHoverEvent*>(event);
                const QPoint globalPos = hoverEvent->globalPosition().toPoint();
                if (!m_hasLastHoverPos || m_lastHoverGlobalPos != globalPos) {
                    m_lastHoverGlobalPos = globalPos;
                    m_hasLastHoverPos = true;
                    updateHoverFeedback(globalPos);
                }
            }
            break;
        }
        case QEvent::Leave: {
            if (watched->isWindowType()) {
                m_hasLastHoverPos = false;
                clearHighlight();
            }
            break;
        }
        case QEvent::ApplicationDeactivate: {
            m_hasLastHoverPos = false;
            clearHighlight();
            break;
        }
        case QEvent::MouseButtonPress: {
            if (watched->isWidgetType()) {
                return handleMousePress(watched, event);
            }
            break;
        }
        case QEvent::MouseButtonRelease: {
            if (watched->isWidgetType()) {
                return handleMouseRelease(watched, event);
            }
            break;
        }
        case QEvent::MouseButtonDblClick:
        case QEvent::ContextMenu: {
            if (watched->isWidgetType()) {
                const QPoint globalPos = QCursor::pos();
                const ResolvedTarget target = resolveTargetAt(globalPos);
                if (target.m_kind != TargetKind::PassThrough) {
                    event->accept();
                    return true;
                }
            }
            break;
        }
        default: {
            break;
        }
    }

    return QObject::eventFilter(watched, event);
}

bool LC_HelpInspector::handleKeyPress(QEvent* event) {
    auto* keyEvent = static_cast<QKeyEvent*>(event);
    if (keyEvent->key() == Qt::Key_Escape) {
        if (QApplication::activePopupWidget() != nullptr) {
            return false;
        }
        setActive(false);
        keyEvent->accept();
        return true;
    }
    return false;
}

bool LC_HelpInspector::handleMousePress(QObject* watched, QEvent* event) {
    auto* mouseEvent = static_cast<QMouseEvent*>(event);
    if (mouseEvent->button() != Qt::LeftButton) {
        const ResolvedTarget target = resolveTargetAt(mouseEvent->globalPosition().toPoint());
        if (target.m_kind != TargetKind::PassThrough) {
            m_consumeNextRelease = true;
            mouseEvent->accept();
            return true;
        }
        m_consumeNextRelease = false;
        return false;
    }

    const QPoint globalPos = mouseEvent->globalPosition().toPoint();
    const ResolvedTarget target = resolveTargetAt(globalPos);
    if (target.m_kind == TargetKind::PassThrough) {
        m_consumeNextRelease = false;
        return false;
    }

    Q_UNUSED(watched);
    m_consumeNextRelease = true;
    mouseEvent->accept();
    dispatchTarget(target);
    return true;
}

bool LC_HelpInspector::handleMouseRelease(QObject* watched, QEvent* event) {
    auto* mouseEvent = static_cast<QMouseEvent*>(event);
    if (m_consumeNextRelease) {
        m_consumeNextRelease = false;
        mouseEvent->accept();
        return true;
    }

    if (auto* menu = qobject_cast<QMenu*>(watched); menu != nullptr) {
        const QPoint globalPos = mouseEvent->globalPosition().toPoint();
        const ResolvedTarget target = resolveMenuTarget(menu, globalPos);
        if (target.m_kind != TargetKind::PassThrough) {
            mouseEvent->accept();
            dispatchTarget(target);
            return true;
        }
    }

    return false;
}

void LC_HelpInspector::updateHoverFeedback(const QPoint& globalPos) {
    const ResolvedTarget target = resolveTargetAt(globalPos);
    if (target.m_kind == TargetKind::PassThrough) {
        applyCursor(target.m_cursorShape);
        clearHighlight();
        return;
    }

    if (target.m_kind == TargetKind::NoHelp) {
        applyCursor(Qt::ForbiddenCursor);
    }
    else {
        applyCursor(Qt::WhatsThisCursor);
    }

    updateHighlight(target);
}

void LC_HelpInspector::updateHighlight(const ResolvedTarget& target) {
    if (!m_highlightEnabled || target.m_highlightWidget == nullptr || !target.m_highlightLocalRect.isValid()) {
        clearHighlight();
        return;
    }

    QWidget* hostWindow = target.m_highlightWidget->window();
    if (hostWindow == nullptr || !hostWindow->isVisible()) {
        clearHighlight();
        return;
    }

    if (m_highlightOverlay == nullptr) {
        m_highlightOverlay = new LC_HelpHighlightOverlay(nullptr);
    }

    if (m_highlightOverlay->parentWidget() != hostWindow) {
        m_highlightOverlay->setParent(hostWindow);
    }

    const QPoint topLeft = target.m_highlightWidget->mapTo(hostWindow, target.m_highlightLocalRect.topLeft());
    const QRect hostRect(topLeft, target.m_highlightLocalRect.size());

    m_highlightOverlay->setHasHelp(target.m_kind != TargetKind::NoHelp);
    m_highlightOverlay->setGeometry(hostRect);
    m_highlightOverlay->show();
    m_highlightOverlay->raise();
}

void LC_HelpInspector::clearHighlight() {
    if (m_highlightOverlay != nullptr) {
        m_highlightOverlay->hide();
        m_highlightOverlay->setParent(nullptr);
    }
}

LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveTargetAt(const QPoint& globalPos) const {
    QWidget* rawWidget = QApplication::widgetAt(globalPos);
    if (rawWidget == nullptr || rawWidget == m_highlightOverlay) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    if (isExcludedWidget(rawWidget)) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    if (auto* menu = qobject_cast<QMenu*>(rawWidget); menu != nullptr) {
        return resolveMenuTarget(menu, globalPos);
    }

    if (auto* menuBar = qobject_cast<QMenuBar*>(rawWidget); menuBar != nullptr) {
        return resolveMenuBarTarget(menuBar, globalPos);
    }

   if (isInsideHelpBrowser(rawWidget)) {
        if (m_helpBrowserPolicy == HelpBrowserPolicy::ExcludeHelpBrowser) {
            ResolvedTarget result;
            result.m_kind = TargetKind::PassThrough;
            return result;
        }
        if (m_helpBrowserPolicy == HelpBrowserPolicy::AllowDocumentLinks
            && isOverDocumentLink(rawWidget, globalPos)) {
            ResolvedTarget result;
            result.m_kind = TargetKind::PassThrough;
            result.m_cursorShape = Qt::PointingHandCursor;
            return result;
        }
    }

    if (QTabBar* tabBar = findTargetTabBar(rawWidget); tabBar != nullptr) {
        if (isDockTabBar(tabBar)) {
            return resolveDockTabBarWidget(tabBar);
        }
        if (isDocumentTabBar(tabBar)) {
            return resolveDocumentTabBarTarget(tabBar);
        }
    }

    if (auto* toolButton = qobject_cast<QToolButton*>(rawWidget); toolButton != nullptr) {
        return resolveToolButtonTarget(toolButton, globalPos);
    }

    if (auto* toolBar = qobject_cast<QToolBar*>(rawWidget); toolBar != nullptr) {
        return resolveToolBarTarget(toolBar, globalPos);
    }

    if (QMdiArea* mdiArea = findDirectMdiArea(rawWidget); mdiArea != nullptr) {
        return resolveMdiAreaTarget(mdiArea);
    }

    if (const auto* mainWindow = qobject_cast<const QMainWindow*>(rawWidget->parentWidget());
        mainWindow != nullptr && mainWindow->centralWidget() == rawWidget) {
        ResolvedTarget singleResult = resolveSingleWidgetTarget(rawWidget);
        if (singleResult.m_kind != TargetKind::NoHelp) {
            return singleResult;
        }
        return resolveTopicTarget(rawWidget, rawWidget->rect(), QStringLiteral("topic:mdi-central-widget"), false);
    }

    ResolvedTarget hierarchyResult = resolveWidgetHierarchy(rawWidget);
    if (hierarchyResult.m_kind != TargetKind::NoHelp) {
        return hierarchyResult;
    }

    if (QMdiSubWindow* mdiSubWindow = findEnclosingMdiSubWindow(rawWidget); mdiSubWindow != nullptr) {
        return resolveTopicTarget(mdiSubWindow, mdiSubWindow->rect(), QStringLiteral("topic:mdi-window"), false);
    }

    return hierarchyResult;
}
namespace {
    QRect tearOffItemRect(const QMenu* menu) {
        if (menu == nullptr || !menu->isTearOffEnabled()) {
            return QRect();
        }

        const QStyle* style = menu->style();
        if (style == nullptr) {
            return QRect();
        }

        const int tearOffHeight = style->pixelMetric(QStyle::PM_MenuTearoffHeight, nullptr, menu);
        if (tearOffHeight <= 0) {
            return QRect();
        }

        for (QAction* act : menu->actions()) {
            if (act != nullptr && act->isVisible()) {
                const QRect firstRect = menu->actionGeometry(act);
                if (firstRect.isValid()) {
                    return QRect(firstRect.left(),
                                 firstRect.top() - tearOffHeight,
                                 firstRect.width(),
                                 tearOffHeight);
                }
                break;
            }
        }

        const QRect contents = menu->contentsRect();
        if (contents.isValid()) {
            return QRect(contents.left(),
                         contents.top(),
                         contents.width(),
                         qMin(tearOffHeight, contents.height()));
        }

        return QRect();
    }
}

LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveMenuTarget(QMenu* menu, const QPoint& globalPos) const {
    if (menu == nullptr) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    const QPoint localPos = menu->mapFromGlobal(globalPos);
    QAction* action = menu->actionAt(localPos);

    if (action == nullptr) {
        const QRect tearOffRect = tearOffItemRect(menu);
        if (tearOffRect.isValid() && tearOffRect.contains(localPos)) {
            return resolveTopicTarget(menu, tearOffRect, QStringLiteral("topic:detach-menu"), true);
        }
    }

    if (isToggleAction(action)) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    if (action != nullptr && action->menu() != nullptr) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    if (action != nullptr && !action->isSeparator()) {
        ResolvedTarget actionResult = resolveActionData(action, menu, menu->actionGeometry(action), true);
        if (actionResult.m_kind != TargetKind::NoHelp) {
            return actionResult;
        }
    }

    ResolvedTarget menuResult = resolveSingleWidgetTarget(menu);
    if (menuResult.m_kind != TargetKind::NoHelp) {
        menuResult.m_closeActivePopupOnDispatch = true;
        return menuResult;
    }

    ResolvedTarget result;
    result.m_kind = TargetKind::NoHelp;
    result.m_highlightWidget = menu;
    result.m_highlightLocalRect = (action != nullptr) ? menu->actionGeometry(action) : menu->rect();
    result.m_closeActivePopupOnDispatch = true;
    return result;
}

LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveMenuBarTarget(QMenuBar* menuBar,
                                                                        const QPoint& globalPos) const {
    if (menuBar == nullptr) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    const QPoint localPos = menuBar->mapFromGlobal(globalPos);
    QAction* action = menuBar->actionAt(localPos);

    if (action != nullptr) {
        if (isToggleAction(action) || action->menu() != nullptr) {
            ResolvedTarget result;
            result.m_kind = TargetKind::PassThrough;
            return result;
        }
        return resolveActionData(action, menuBar, menuBar->actionGeometry(action), false);
    }

    ResolvedTarget hierarchyResult = resolveWidgetHierarchy(menuBar);
    if (hierarchyResult.m_kind != TargetKind::NoHelp) {
        return hierarchyResult;
    }

    return resolveTopicTarget(menuBar, menuBar->rect(), QStringLiteral("guide-group:menu-bar"), false);
}


LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveToolBarTarget(QToolBar* toolBar,
                                                                        const QPoint& globalPos) const {
    if (toolBar == nullptr) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    const QPoint localPos = toolBar->mapFromGlobal(globalPos);
    QAction* tbAction = toolBar->actionAt(localPos);

    if (isToggleAction(tbAction)) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    if (tbAction != nullptr && !tbAction->isSeparator()) {
        ResolvedTarget actionResult = resolveActionData(
            tbAction,
            toolBar,
            toolBar->actionGeometry(tbAction),
            false);
        if (actionResult.m_kind != TargetKind::NoHelp) {
            return actionResult;
        }
    }

    return resolveWidgetHierarchy(toolBar);
}

LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveToolButtonTarget(QToolButton* button,
                                                                           const QPoint& globalPos) const {
    const QAction* defaultAct = button->defaultAction();
    if (isToggleAction(defaultAct)) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    if (button->menu() != nullptr) {
        if (button->popupMode() == QToolButton::InstantPopup) {
            ResolvedTarget result;
            result.m_kind = TargetKind::PassThrough;
            return result;
        }
        if (button->popupMode() == QToolButton::MenuButtonPopup
            && isPointOnToolButtonMenuArrow(button, button->mapFromGlobal(globalPos))) {
            ResolvedTarget result;
            result.m_kind = TargetKind::PassThrough;
            return result;
        }
    }

    if (defaultAct != nullptr) {
        ResolvedTarget actionResult = resolveActionData(defaultAct, button, button->rect(), false);
        if (actionResult.m_kind != TargetKind::NoHelp) {
            return actionResult;
        }
    }

    return resolveWidgetHierarchy(button);
}

LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveActionData(const QAction* action,
                                                                     QWidget* highlightWidget,
                                                                     const QRect& highlightRect,
                                                                     bool closePopup) const {
    ResolvedTarget result;
    result.m_highlightWidget = highlightWidget;
    result.m_highlightLocalRect = highlightRect;
    result.m_closeActivePopupOnDispatch = closePopup;

    if (action == nullptr || m_helpBrowser == nullptr) {
        result.m_kind = TargetKind::NoHelp;
        return result;
    }

    const QVariant propVal = action->property(PROPERTY_NAME_HELP_TOPIC);
    if (propVal.isValid()) {
        const QString rawTopic = propVal.toString().trimmed();
        if (!rawTopic.isEmpty()) {
            QString pageId;
            QString anchor;
            splitTopicAndAnchor(rawTopic, pageId, anchor);
            if (m_helpBrowser->hasTopic(pageId)) {
                result.m_kind = TargetKind::Topic;
                result.m_id = pageId;
                result.m_anchor = anchor;
                return result;
            }
        }
    }

    const QString actionId = action->objectName().trimmed();
    if (!actionId.isEmpty() && m_helpBrowser->hasAction(actionId)) {
        result.m_kind = TargetKind::Action;
        result.m_id = actionId;
        return result;
    }

    const QString whatsThis = action->whatsThis().trimmed();
    if (!whatsThis.isEmpty()) {
        result.m_kind = TargetKind::WhatsThis;
        result.m_title = stripMnemonic(action->text());
        result.m_whatsThis = whatsThis;
        return result;
    }

    result.m_kind = TargetKind::NoHelp;
    return result;
}

LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveDockTabBarWidget(QTabBar* tabBar) const {
    if (tabBar == nullptr) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    return resolveTopicTarget(tabBar, tabBar->rect(), QStringLiteral("topic:dock-widgets-tabify"), false);
}

LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveDocumentTabBarTarget(QTabBar* tabBar) const {
    if (tabBar == nullptr) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    return resolveTopicTarget(tabBar, tabBar->rect(), QStringLiteral("topic:mdi-windows-tabify"), false);
}

LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveMdiAreaTarget(QMdiArea* mdiArea) const {
    if (mdiArea == nullptr) {
        ResolvedTarget result;
        result.m_kind = TargetKind::PassThrough;
        return result;
    }

    ResolvedTarget singleResult = resolveSingleWidgetTarget(mdiArea);
    if (singleResult.m_kind != TargetKind::NoHelp) {
        return singleResult;
    }

    QWidget* parent = mdiArea->parentWidget();
    if (const auto* mainWindow = (parent != nullptr) ? qobject_cast<const QMainWindow*>(parent->parentWidget()) : nullptr;
        mainWindow != nullptr && mainWindow->centralWidget() == parent) {
        ResolvedTarget centralResult = resolveSingleWidgetTarget(parent);
        if (centralResult.m_kind != TargetKind::NoHelp) {
            return centralResult;
        }
        }

    return resolveTopicTarget(mdiArea, mdiArea->rect(), QStringLiteral("topic:mdi-central-widget"), false);
}

LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveSingleWidgetTarget(QWidget* widget) const {
    ResolvedTarget result;
    if (widget == nullptr || m_helpBrowser == nullptr) {
        result.m_kind = TargetKind::NoHelp;
        return result;
    }

    const QVariant propVal = widget->property(PROPERTY_NAME_HELP_TOPIC);
    if (propVal.isValid()) {
        const QString rawTopic = propVal.toString().trimmed();
        if (!rawTopic.isEmpty()) {
            QString pageId;
            QString anchor;
            splitTopicAndAnchor(rawTopic, pageId, anchor);
            if (m_helpBrowser->hasTopic(pageId)) {
                result.m_kind = TargetKind::Topic;
                result.m_id = pageId;
                result.m_anchor = anchor;
                result.m_highlightWidget = widget;
                result.m_highlightLocalRect = widget->rect();
                return result;
            }
        }
    }

    const QString whatsThis = widget->whatsThis().trimmed();
    if (!whatsThis.isEmpty()) {
        result.m_kind = TargetKind::WhatsThis;
        result.m_title = extractWidgetTitle(widget);
        result.m_whatsThis = whatsThis;
        result.m_highlightWidget = widget;
        result.m_highlightLocalRect = widget->rect();
        return result;
    }

    result.m_kind = TargetKind::NoHelp;
    return result;
}

LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveWidgetHierarchy(QWidget* startWidget) const {
    ResolvedTarget result;
    if (startWidget == nullptr || m_helpBrowser == nullptr) {
        result.m_kind = TargetKind::NoHelp;
        return result;
    }

    QWidget* current = startWidget;
    while (current != nullptr) {
        ResolvedTarget currentResult = resolveSingleWidgetTarget(current);
        if (currentResult.m_kind != TargetKind::NoHelp) {
            return currentResult;
        }

        if (isBoundaryWidget(current)) {
            break;
        }

        current = current->parentWidget();
    }

    result.m_kind = TargetKind::NoHelp;
    result.m_highlightWidget = startWidget;
    result.m_highlightLocalRect = startWidget->rect();
    return result;
}

LC_HelpInspector::ResolvedTarget LC_HelpInspector::resolveTopicTarget(QWidget* highlightWidget,
                                                                      const QRect& highlightRect,
                                                                      const QString& topicId,
                                                                      bool closePopup) const {
    ResolvedTarget result;
    result.m_highlightWidget = highlightWidget;
    result.m_highlightLocalRect = highlightRect;
    result.m_closeActivePopupOnDispatch = closePopup;

    if (m_helpBrowser != nullptr && !topicId.isEmpty() && m_helpBrowser->hasTopic(topicId)) {
        result.m_kind = TargetKind::Topic;
        result.m_id = topicId;
    }
    else {
        result.m_kind = TargetKind::NoHelp;
    }

    return result;
}

bool LC_HelpInspector::isExcludedWidget(const QWidget* widget) const {
    const QWidget* current = widget;
    while (current != nullptr) {
        for (const QPointer<QWidget>& excluded : m_excludedWidgets) {
            if (excluded == current) {
                return true;
            }
        }
        current = current->parentWidget();
    }
    return false;
}

bool LC_HelpInspector::isToggleAction(const QAction* action) const {
    return action != nullptr && m_toggleAction != nullptr && action == m_toggleAction;
}

bool LC_HelpInspector::isBoundaryWidget(const QWidget* widget) const {
    if (widget == nullptr) {
        return true;
    }
    if (m_boundaryPredicate != nullptr && m_boundaryPredicate(widget)) {
        return true;
    }
    return widget->isWindow()
           || qobject_cast<const QDockWidget*>(widget) != nullptr
           || qobject_cast<const QToolBar*>(widget) != nullptr
           || qobject_cast<const QMenuBar*>(widget) != nullptr
           || qobject_cast<const QStatusBar*>(widget) != nullptr
           || qobject_cast<const QMdiSubWindow*>(widget) != nullptr
           || qobject_cast<const QMdiArea*>(widget) != nullptr
           || qobject_cast<const QMainWindow*>(widget) != nullptr;
}

bool LC_HelpInspector::isInsideHelpBrowser(const QWidget* widget) const {
    if (m_helpBrowser == nullptr || widget == nullptr) {
        return false;
    }
    return widget == m_helpBrowser || m_helpBrowser->isAncestorOf(widget);
}

bool LC_HelpInspector::isOverDocumentLink(const QWidget* widget, const QPoint& globalPos) const {
    if (m_helpBrowser == nullptr || widget == nullptr) {
        return false;
    }
    const QTextBrowser* browser = m_helpBrowser->textBrowser();
    if (browser == nullptr || browser->viewport() == nullptr) {
        return false;
    }
    if (widget != browser->viewport()) {
        return false;
    }
    const QPoint viewportPos = browser->viewport()->mapFromGlobal(globalPos);
    return !browser->anchorAt(viewportPos).isEmpty();
}

bool LC_HelpInspector::isPointOnToolButtonMenuArrow(const QToolButton* button, const QPoint& localPos) const {
    if (button == nullptr || button->style() == nullptr) {
        return false;
    }
    QStyleOptionToolButton opt;
    opt.initFrom(button);
    opt.features = QStyleOptionToolButton::MenuButtonPopup;
    opt.subControls = QStyle::SC_ToolButton | QStyle::SC_ToolButtonMenu;
    opt.toolButtonStyle = button->toolButtonStyle();
    opt.iconSize = button->iconSize();
    const QRect arrowRect = button->style()->subControlRect(
        QStyle::CC_ToolButton, &opt, QStyle::SC_ToolButtonMenu, button);
    return arrowRect.contains(localPos);
}

void LC_HelpInspector::dispatchTarget(const ResolvedTarget& target) {
    if (target.m_closeActivePopupOnDispatch) {
        if (QWidget* popup = QApplication::activePopupWidget(); popup != nullptr) {
            clearHighlight();
            popup->close();
        }
    }

    if (m_helpBrowser == nullptr) {
        return;
    }

    emit helpRequested();

    bool handled = false;
    switch (target.m_kind) {
        case TargetKind::Action: {
            handled = m_helpBrowser->showAction(target.m_id);
            break;
        }
        case TargetKind::Topic: {
            handled = m_helpBrowser->selectTopic(target.m_id, target.m_anchor);
            break;
        }
        case TargetKind::WhatsThis: {
            m_helpBrowser->showWhatsThis(target.m_title, target.m_whatsThis);
            handled = true;
            break;
        }
        case TargetKind::NoHelp:
        case TargetKind::PassThrough: {
            handled = false;
            break;
        }
    }

    if (!handled) {
        if (!target.m_whatsThis.isEmpty()) {
            m_helpBrowser->showWhatsThis(target.m_title, target.m_whatsThis);
        }
        else if (!m_noHelpTopic.isEmpty()) {
            m_helpBrowser->selectTopic(m_noHelpTopic);
        }
    }

    if (m_active) {
        updateHoverFeedback(QCursor::pos());
    }
}

void LC_HelpInspector::splitTopicAndAnchor(const QString& rawValue, QString& pageId, QString& anchor) {
    const qsizetype hashIdx = rawValue.indexOf(QLatin1Char('#'));
    if (hashIdx >= 0) {
        pageId = rawValue.left(hashIdx).trimmed();
        anchor = rawValue.mid(hashIdx + 1).trimmed();
    }
    else {
        pageId = rawValue.trimmed();
        anchor.clear();
    }
}

QString LC_HelpInspector::extractWidgetTitle(const QWidget* widget) {
    if (widget == nullptr) {
        return QString();
    }
    if (!widget->accessibleName().trimmed().isEmpty()) {
        return widget->accessibleName().trimmed();
    }
    if (const auto* btn = qobject_cast<const QAbstractButton*>(widget); btn != nullptr) {
        const QString text = stripMnemonic(btn->text());
        if (!text.isEmpty()) {
            return text;
        }
    }
    if (const auto* box = qobject_cast<const QGroupBox*>(widget); box != nullptr) {
        const QString title = stripMnemonic(box->title());
        if (!title.isEmpty()) {
            return title;
        }
    }
    if (!widget->windowTitle().trimmed().isEmpty()) {
        return stripMnemonic(widget->windowTitle());
    }
    if (!widget->toolTip().trimmed().isEmpty()) {
        return widget->toolTip().trimmed();
    }
    return QString();
}

QString LC_HelpInspector::stripMnemonic(const QString& text) {
    QString result;
    result.reserve(text.size());
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text.at(i) == QLatin1Char('&')) {
            if (i + 1 < text.size() && text.at(i + 1) == QLatin1Char('&')) {
                result.append(QLatin1Char('&'));
                ++i;
            }
        }
        else {
            result.append(text.at(i));
        }
    }
    return result.trimmed();
}

bool LC_HelpInspector::hasWidgetHelpTopic(QWidget* w) {
    auto topic = w->property(PROPERTY_NAME_HELP_TOPIC);
    bool result = topic.isValid();
    if (result) {
        result = !topic.toString().isEmpty();
    }
    return result;
}

void LC_HelpInspector::setWidgetHelpTopic(QWidget* w, QString topic, bool group) {
    QString value = (group ? "guide-group:" : "topic:") + topic;
    w->setProperty(PROPERTY_NAME_HELP_TOPIC, value);
}

void LC_HelpInspector::setActionHelpTopic(QAction* w, QString topic, bool group) {
    QString value = (group ? "guide-group:" : "topic:") + topic;
    w->setProperty(PROPERTY_NAME_HELP_TOPIC, value);
}


void LC_HelpInspector::setSameWidgetHelpTopic(QWidget* target, QWidget* src) {
    auto topic = src->property(PROPERTY_NAME_HELP_TOPIC);
    target->setProperty(PROPERTY_NAME_HELP_TOPIC, topic);
}

QTabBar* LC_HelpInspector::findTargetTabBar(QWidget* widget) {
    if (widget == nullptr) {
        return nullptr;
    }
    if (auto* tabBar = qobject_cast<QTabBar*>(widget); tabBar != nullptr) {
        return tabBar;
    }
    if (auto* parentTabBar = qobject_cast<QTabBar*>(widget->parentWidget()); parentTabBar != nullptr) {
        if (isDockTabBar(parentTabBar) || isDocumentTabBar(parentTabBar)) {
            return parentTabBar;
        }
    }
    return nullptr;
}

bool LC_HelpInspector::isDockTabBar(const QTabBar* tabBar) {
    if (tabBar == nullptr) {
        return false;
    }
    if (qobject_cast<const QTabWidget*>(tabBar->parentWidget()) != nullptr
        || qobject_cast<const QMdiArea*>(tabBar->parentWidget()) != nullptr) {
        return false;
    }
    return tabBar->inherits("QMainWindowTabBar")
           || qobject_cast<const QMainWindow*>(tabBar->parentWidget()) != nullptr;
}

bool LC_HelpInspector::isDocumentTabBar(const QTabBar* tabBar) {
    if (tabBar == nullptr) {
        return false;
    }
    return qobject_cast<const QMdiArea*>(tabBar->parentWidget()) != nullptr
           || tabBar->inherits("QMdiAreaTabBar");
}

QMdiArea* LC_HelpInspector::findDirectMdiArea(QWidget* widget) {
    if (widget == nullptr) {
        return nullptr;
    }
    if (auto* mdiArea = qobject_cast<QMdiArea*>(widget); mdiArea != nullptr) {
        return mdiArea;
    }
    if (auto* parentMdiArea = qobject_cast<QMdiArea*>(widget->parentWidget());
        parentMdiArea != nullptr && parentMdiArea->viewport() == widget) {
        return parentMdiArea;
    }
    return nullptr;
}

QMdiSubWindow* LC_HelpInspector::findEnclosingMdiSubWindow(QWidget* widget) {
    QWidget* current = widget;
    while (current != nullptr) {
        if (auto* subWindow = qobject_cast<QMdiSubWindow*>(current); subWindow != nullptr) {
            return subWindow;
        }
        if (qobject_cast<const QMdiArea*>(current) != nullptr
            || qobject_cast<const QMainWindow*>(current) != nullptr) {
            break;
        }
        current = current->parentWidget();
    }
    return nullptr;
}
