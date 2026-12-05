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

#include "lc_category_page_index.h"

#include "lc_highlight_overlay.h"
#include "lc_settings_list_widget.h"

LC_CategoryPageIndex::LC_CategoryPageIndex(const QString& displayName,
                                           const QString& description,
                                           QWidget* parentWidget)
    : QObject(parentWidget)
    , m_displayName(displayName)
    , m_description(description) {

    m_mainWidget = new QWidget(parentWidget);
    m_mainLayout = new QVBoxLayout(m_mainWidget);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(12);

    m_descLabel = new QLabel(m_description, m_mainWidget);
    m_descLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_descLabel->setWordWrap(true);
    m_mainLayout->addWidget(m_descLabel);

    connect(this, &LC_CategoryPageIndex::navigateToPage, this, [this](const QString& pageId) {
        if (m_navigationHandler != nullptr) {
            m_navigationHandler(pageId);
        }
    });
}

void LC_CategoryPageIndex::setNavigationHandler(std::function<void(const QString&)> handler) {
    m_navigationHandler = std::move(handler);
}

void LC_CategoryPageIndex::setChildPages(const QList<LC_CategoryPageInterface*>& children) {
    if (m_linksWidget != nullptr) {
        m_mainLayout->removeWidget(m_linksWidget);
        m_linksWidget->deleteLater();
        m_linksWidget = nullptr;
    }

    if (children.isEmpty()) {
        return;
    }

    QList<QPair<QString, QString>> links;
    for (const auto* child : children) {
        if (child != nullptr) {
            links.append({child->id(), child->displayName()});
        }
    }

    m_linksWidget = new LC_SettingsLinksWidget(links, m_mainWidget);
    m_mainLayout->addWidget(m_linksWidget);
    m_mainLayout->addStretch();

    connect(m_linksWidget, &LC_SettingsLinksWidget::pageSelected,
            this, &LC_CategoryPageIndex::navigateToPage);
}

QList<LC_SearchTarget> LC_CategoryPageIndex::searchTargets() const {
    QList<LC_SearchTarget> targets;
    if (m_descLabel != nullptr) {
        targets.append({m_description, m_descLabel});
    }
    if (m_linksWidget != nullptr) {
        const auto buttons = m_linksWidget->findChildren<LC_HyperlinkButton*>();
        for (auto* btn : buttons) {
            if (btn != nullptr) {
                const QString original = btn->property("originalText").toString();
                targets.append({original, btn});
            }
        }
    }
    return targets;
}

void LC_CategoryPageIndex::highlightSearchPattern(const QString& pattern) {
    clearSearchHighlight();
    if (pattern.isEmpty()) {
        return;
    }

    if (m_descLabel != nullptr && m_description.contains(pattern, Qt::CaseInsensitive)) {
        new LC_HighlightOverlay(m_descLabel);
    }

    if (m_linksWidget != nullptr) {
        const auto buttons = m_linksWidget->findChildren<LC_HyperlinkButton*>();
        for (auto* btn : buttons) {
            if (btn != nullptr) {
                const QString original = btn->property("originalText").toString();
                if (original.contains(pattern, Qt::CaseInsensitive)) {
                    new LC_HighlightOverlay(btn);
                }
            }
        }
    }
}

void LC_CategoryPageIndex::clearSearchHighlight() {
    if (m_mainWidget == nullptr) {
        return;
    }

    const auto childWidgets = m_mainWidget->findChildren<QWidget*>();
    for (auto* widget : childWidgets) {
        if (auto* overlay = dynamic_cast<LC_HighlightOverlay*>(widget); overlay != nullptr) {
            overlay->hide();
            overlay->deleteLater();
        }
    }
}

void LC_CategoryPageIndex::setGating(std::function<bool()> isGatedFunc,
                                     std::function<QString()> messageFunc,
                                     const QString& actionText,
                                     std::function<void()> actionCallback) {
    m_isGatedFunc = std::move(isGatedFunc);
    m_gatedMessageFunc = std::move(messageFunc);
    m_gatedActionText = actionText;
    m_gatedActionCallback = std::move(actionCallback);
}

bool LC_CategoryPageIndex::isPageGated() const {
    if (m_isGatedFunc != nullptr) {
        return m_isGatedFunc();
    }
    return false;
}

QString LC_CategoryPageIndex::gatedMessage() const {
    if (m_gatedMessageFunc != nullptr) {
        return m_gatedMessageFunc();
    }
    return QString();
}

bool LC_CategoryPageIndex::requiresScrollArea() const {
    return false;
}
