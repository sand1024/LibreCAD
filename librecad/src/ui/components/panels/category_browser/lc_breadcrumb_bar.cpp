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

#include "lc_breadcrumb_bar.h"

#include <QAction>
#include <QEvent>
#include <QFont>
#include <QLabel>
#include <QLayout>
#include <QToolButton>

LC_BreadcrumbBar::LC_BreadcrumbBar(QWidget* parent)
    : QToolBar(parent) {
    setMovable(false);
    setFloatable(false);
    setToolButtonStyle(Qt::ToolButtonTextOnly);
    setContentsMargins(0, 0, 0, 0);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setStyleSheet(QStringLiteral(
        "LC_BreadcrumbBar { border: none; background: transparent; spacing: 0px; padding: 0px; }"));

    if (layout() != nullptr) {
        layout()->setContentsMargins(0, 0, 0, 0);
        layout()->setSpacing(0);
    }
}

void LC_BreadcrumbBar::setBreadcrumbs(const QList<BreadcrumbItem>& items) {
    const int count = static_cast<int>(items.size());
    m_activeCount = count;

    if (count <= 0) {
        clearBreadcrumbs();
        return;
    }

    setUpdatesEnabled(false);
    ensurePoolSize(count);

    for (int i = 0; i < count; ++i) {
        const bool clickable = (i < count - 1);
        configureSegmentAction(i, items.at(i), clickable);
    }

    for (int i = count; i < m_segmentActions.size(); ++i) {
        QAction* action = m_segmentActions.at(i);
        if (action != nullptr) {
            action->setVisible(false);
        }
    }

    const int visibleSeparators = count - 1;
    for (int i = 0; i < m_separatorActions.size(); ++i) {
        QAction* sepAction = m_separatorActions.at(i);
        if (sepAction != nullptr) {
            sepAction->setVisible(i < visibleSeparators);
        }
    }

    setUpdatesEnabled(true);
}

void LC_BreadcrumbBar::clearBreadcrumbs() {
    m_activeCount = 0;
    for (QAction* action : m_segmentActions) {
        if (action != nullptr) {
            action->setVisible(false);
        }
    }
    for (QAction* sepAction : m_separatorActions) {
        if (sepAction != nullptr) {
            sepAction->setVisible(false);
        }
    }
}

bool LC_BreadcrumbBar::eventFilter(QObject* watched, QEvent* event) {
    if (event != nullptr && (event->type() == QEvent::Enter || event->type() == QEvent::Leave)) {
        auto* button = qobject_cast<QToolButton*>(watched);
        if (button != nullptr) {
            const bool isClickable = !button->testAttribute(Qt::WA_TransparentForMouseEvents);
            const bool underline = (event->type() == QEvent::Enter) && isClickable;
            setButtonUnderline(button, underline);
        }
    }
    return QToolBar::eventFilter(watched, event);
}

void LC_BreadcrumbBar::ensurePoolSize(int segmentCount) {
    while (m_segmentActions.size() < segmentCount) {
        if (!m_segmentActions.isEmpty()) {
            m_separatorActions.append(createSeparatorAction());
        }
        m_segmentActions.append(createSegmentAction());
    }
}

QAction* LC_BreadcrumbBar::createSegmentAction() {
    auto* action = new QAction(this);
    connect(action, &QAction::triggered, this, [this, action]() {
        if (m_activeCount <= 1 || m_segmentActions.value(m_activeCount - 1) == action) {
            return;
        }
        const QString pageId = action->data().toString();
        if (!pageId.isEmpty()) {
            emit breadcrumbClicked(pageId);
        }
    });

    addAction(action);

    auto* button = qobject_cast<QToolButton*>(widgetForAction(action));
    if (button != nullptr) {
        QFont font = button->font();
        font.setBold(true);
        button->setFont(font);
        button->setAutoRaise(true);
        button->installEventFilter(this);
    }

    return action;
}

QAction* LC_BreadcrumbBar::createSeparatorAction() {
    auto* sepLabel = new QLabel(QStringLiteral(">"), this);
    QFont font = sepLabel->font();
    font.setBold(true);
    sepLabel->setFont(font);
    sepLabel->setIndent(0);
    sepLabel->setMargin(0);
    sepLabel->setContentsMargins(0, 0, 0, 0);
    sepLabel->setAlignment(Qt::AlignCenter);
    sepLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    sepLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    sepLabel->setEnabled(false);

    return addWidget(sepLabel);
}

void LC_BreadcrumbBar::configureSegmentAction(int index, const BreadcrumbItem& item, bool clickable) {
    QAction* action = m_segmentActions.at(index);
    if (action == nullptr) {
        return;
    }

    action->setText(escapeMnemonic(item.displayName));
    action->setData(item.pageId);
    action->setToolTip(clickable ? tr("Go to %1").arg(item.displayName) : tr("Current category"));
    action->setVisible(true);

    auto* button = qobject_cast<QToolButton*>(widgetForAction(action));
    if (button != nullptr) {
        button->setAttribute(Qt::WA_TransparentForMouseEvents, !clickable);
        button->setFocusPolicy(clickable ? Qt::TabFocus : Qt::NoFocus);
        if (clickable) {
            button->setCursor(Qt::PointingHandCursor);
            setButtonUnderline(button, button->underMouse());
        }
        else {
            button->unsetCursor();
            button->setAttribute(Qt::WA_UnderMouse, false);
            setButtonUnderline(button, false);
            button->update();
        }
    }
}

void LC_BreadcrumbBar::setButtonUnderline(QToolButton* button, bool underline) const {
    if (button == nullptr) {
        return;
    }
    QFont font = button->font();
    if (font.underline() != underline) {
        font.setUnderline(underline);
        button->setFont(font);
    }
}

QString LC_BreadcrumbBar::escapeMnemonic(const QString& text) {
    QString escaped = text;
    escaped.replace(QStringLiteral("&"), QStringLiteral("&&"));
    return escaped;
}
