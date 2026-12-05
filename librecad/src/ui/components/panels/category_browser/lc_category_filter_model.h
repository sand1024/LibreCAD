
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

#ifndef LC_CATEGORY_FILTER_MODEL_H
#define LC_CATEGORY_FILTER_MODEL_H

#include <QSortFilterProxyModel>
#include <QString>
#include <functional>

class LC_CategoryFilterModel : public QSortFilterProxyModel {
    Q_OBJECT
public:
    using MatchCallback = std::function<bool(const QString& pageId, const QString& filterText)>;

    explicit LC_CategoryFilterModel(QObject* parent = nullptr, MatchCallback matchCallback = nullptr);
    void setMatchCallback(MatchCallback matchCallback);
    void setFilterText(const QString& text);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    QString m_filterText;
    MatchCallback m_matchCallback;
};

#endif
