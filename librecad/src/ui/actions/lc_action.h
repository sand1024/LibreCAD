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

#ifndef LC_ACTION_H
#define LC_ACTION_H

#include <QAction>
#include <QElapsedTimer>

struct LC_ActionDescriptorItem {
    QIcon icon;
    QString title;
    QString description;
    QString tooltip;
};

// fixme - sand - add typed properties?? readonly, action type?

class LC_Action: public QAction {
    Q_OBJECT
public:
    LC_Action() = default;

    LC_Action(const QString& text, QObject* const parent)
        : QAction(text, parent) {
    }

    LC_Action(const QIcon& icon, const QString& text, QObject* const parent)
        : QAction(icon, text, parent) {
    }

    LC_Action(QActionPrivate& dd, QObject* const parent)
        : QAction(dd, parent) {
    }

    bool isInvokedViaShortcut();

    QString description() const { return m_description; }
    void setDescription(const QString& desc) { m_description = desc; }

    QString getClearedText() const {
        return text().remove('&').trimmed();
    }

protected:
    bool event(QEvent*) override;
    QElapsedTimer m_elapsedTimer;
    QString m_description;
};

namespace LC_ActionKeys {
    inline const char* PROP_DESCRIPTION = "lc_description";
    inline const char* PROP_WEIGHT = "lc_weight";
    inline constexpr const char* PROP_READ_ONLY_SHORTCUT   = "_lc_read_only_shortcut";
    inline constexpr const char* PROP_DATA_ONLY_ACTION     = "_lc_data_only_action";
    inline constexpr const char* PROP_CUSTOM_SHORTCUT_TEXT = "_lc_custom_shortcut_text";
    inline constexpr const char* PROP_NOT_FOR_MAIN_MENU    = "_lc_action_no_main_menu";
    inline constexpr const char* PROP_NOT_FOR_CONTEXT_MENU    = "_lc_action_no_context_menu";
    inline constexpr const char* PROP_NOT_FOR_TOOLBAR_MENU    = "_lc_action_no_toolbar";

    inline bool isProhibitedForContextMenu(const QAction* a) {
        return a->property(PROP_NOT_FOR_CONTEXT_MENU).toBool();
    }

    inline int getWeight(const QAction* a) {
        bool ok = false;
        int result = a->property(PROP_WEIGHT).toInt(&ok);
        if (!ok) {
            result = 1000;
        }
        return result;
    }

    inline bool setProhibitedForContextMenu(QAction* a) {
        return a->setProperty(PROP_NOT_FOR_CONTEXT_MENU, true);
    }

    inline bool isProhibitedForMainMenu(const QAction* a) {
        return a->property(PROP_NOT_FOR_MAIN_MENU).toBool();
    }

    inline bool setProhibitedForMainMenu(QAction* a) {
        return a->setProperty(PROP_NOT_FOR_MAIN_MENU, true);
    }

    inline bool isProhibitedForToolbar(const QAction* a) {
        return a->property(PROP_NOT_FOR_TOOLBAR_MENU).toBool();
    }

    inline bool setProhibitedForToolbar(QAction* a) {
        return a->setProperty(PROP_NOT_FOR_TOOLBAR_MENU, true);
    }

    inline bool isReadOnly(const QAction* a) {
        return a->property(PROP_READ_ONLY_SHORTCUT).toBool();
    }

    inline bool isReadOnlyAction(const QAction* a) {
        return a->property(PROP_DATA_ONLY_ACTION).toBool();
    }

    inline LC_ActionDescriptorItem getActionItem(const QAction* a) {
        LC_ActionDescriptorItem result;
        if (a!= nullptr) {
            result.title = a->text().remove('&').trimmed(); // fixme - sand - caching? Actually, it could be system wide
            result.tooltip = a->toolTip();
            result.icon = a->icon();
            // fixme - sand - check whether we'll need description too if it's necessary
            // auto*  lc_action = dynamic_cast<const LC_Action*>(a);
            // if (lc_action != nullptr) {
                // result.description = lc_action->description();
            // }
        }
        return result;
    }
}

#endif
