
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

#include <QCoreApplication>
#include <QIcon>
#include <QList>
#include <QString>
#include <QStringList>
#include "lc_cheatsheet_options.h"

class QPrinter;
class QPainter;
class QAbstractItemModel;
class QWidget;

struct LC_CheatsheetEntry {
    QString m_name;
    QString m_description;
    QIcon m_icon;
    QString m_shortcutText;
    QString m_keycode;
    QStringList m_triggers;
    bool m_isKeyword{false};
};

struct LC_CheatsheetCategory {
    QString m_title;
    QIcon m_icon;
    QList<LC_CheatsheetEntry> m_entries;
};

class LC_CheatsheetGenerator {
    Q_DECLARE_TR_FUNCTIONS(LC_CheatsheetGenerator)
public:
    static bool generate(QWidget* parent, const LC_CheatsheetOptions& options, const QAbstractItemModel* model);
    static bool generate(QWidget* parent, const LC_CheatsheetOptions& options, const QList<LC_CheatsheetCategory>& categories);
};
