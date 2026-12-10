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

#include "lc_category_filter_model.h"

LC_CategoryFilterModel::LC_CategoryFilterModel(QObject* parent, MatchCallback matchCallback)
    : QSortFilterProxyModel(parent)
    , m_matchCallback(std::move(matchCallback)) {
}

void LC_CategoryFilterModel::setMatchCallback(MatchCallback matchCallback) {
    m_matchCallback = std::move(matchCallback);
    invalidateFilter();
}

void LC_CategoryFilterModel::setFilterText(const QString& text) {
    m_filterText = text.trimmed();
    invalidateFilter();
}

bool LC_CategoryFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const {
    if (sourceModel() == nullptr) {
        return false;
    }

    const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);
    if (!idx.isValid()) {
        return false;
    }

    if (m_filterText.isEmpty()) {
        return true;
    }

    const QString pageId = idx.data(Qt::UserRole).toString();
    if (m_matchCallback != nullptr) {
        if (m_matchCallback(pageId, m_filterText)) {
            return true;
        }
    }
    else {
        const QString name = idx.data(Qt::DisplayRole).toString();
        if (name.contains(m_filterText, Qt::CaseInsensitive)) {
            return true;
        }
    }

    const int childCount = sourceModel()->rowCount(idx);
    for (int r = 0; r < childCount; ++r) {
        if (filterAcceptsRow(r, idx)) {
            return true;
        }
    }

    return false;
}
