/*
 * ********************************************************************************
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
 * ********************************************************************************
 */

#include "lc_action_group.h"

#include "lc_action_group_manager.h"

LC_ActionGroup::LC_ActionGroup(LC_ActionGroupManager* parent, const QString& name, const QString& title,
                               const QString& description, const QString& iconPath, const QString& token)
    : QActionGroup(parent)
    , m_name(name)
    , m_title(title)
    , m_description(description)
    , m_iconPath(iconPath) {
    if (!token.isEmpty()) {
        m_token = token;
    }
    else {
        QString cap = name;
        if (!cap.isEmpty()) {
            cap[0] = cap[0].toUpper();
        }
        m_token = QString("Menu:") + cap;
    }

    if (!iconPath.isEmpty()) {
        m_icon = QIcon(iconPath);
    }
}

LC_ActionGroup::~LC_ActionGroup() {
}

const QString &LC_ActionGroup::getName() const {
    return m_name;
}

void LC_ActionGroup::setName(const QString &name) {
    m_name = name;
}

QString LC_ActionGroup::getTitle() const {
    return m_title;
}

QString LC_ActionGroup::cleanTitle() const {
    QString clean = m_title;
    clean.remove('&');
    return clean.trimmed();
}

void LC_ActionGroup::sortActionsByWeight() {
    const QList<QAction*> currentActions = actions();
    if (currentActions.size() < 2) {
        return;
    }

    QList<QAction*> sortedActions = currentActions;
    std::stable_sort(sortedActions.begin(), sortedActions.end(), [](const QAction* left, const QAction* right) {
        return LC_ActionKeys::getWeight(left) < LC_ActionKeys::getWeight(right);
    });

    if (sortedActions == currentActions) {
        return; // already ordered - avoid remove/re-add and signal churn
    }

    for (QAction* action : std::as_const(currentActions)) {
        if (action != nullptr) {
            removeAction(action);
        }
    }
    for (QAction* action : std::as_const(sortedActions)) {
        if (action != nullptr) {
            addAction(action);
        }
    }
}


const QString &LC_ActionGroup::getDescription() const {
    return m_description;
}

void LC_ActionGroup::setDescription(const QString &description) {
    m_description = description;
}

const QIcon &LC_ActionGroup::getIcon() const {
    return m_icon;
}

void LC_ActionGroup::setIcon(const QIcon &icon) {
    m_icon = icon;
}

bool LC_ActionGroup::isActionMappingsMayBeConfigured() const {
    return m_actionMappingsMayBeConfigured;
}

void LC_ActionGroup::setActionMappingsMayBeConfigured(const bool actionMappingsMayBeConfigured) {
    m_actionMappingsMayBeConfigured = actionMappingsMayBeConfigured;
}

bool LC_ActionGroup::isToolbarMenuConfigurable() const {
    return m_isToolbarMenuConfigurable;
}

void LC_ActionGroup::setToolbarMenuConfigurable(const bool configurable) {
    m_isToolbarMenuConfigurable = configurable;
}

const QString& LC_ActionGroup::getIconPath() const {
    return m_iconPath;
}

void LC_ActionGroup::setIconPath(const QString& iconPath) {
    m_iconPath = iconPath;
    m_icon = QIcon(m_iconPath);
}
