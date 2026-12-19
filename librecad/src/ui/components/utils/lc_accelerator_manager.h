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

#ifndef LC_ACCELERATORMANAGER_H
#define LC_ACCELERATORMANAGER_H

#include <QString>

class QWidget;

/**
 * --------------- Global use:
 *   QApplication app(argc, argv);
 *   // Optional: Optimal is already the default; switch to Heuristic if preferred
 *   LC_AcceleratorManager::setMatchingPolicy(LC_AcceleratorManager::MatchingPolicy::Optimal);
 *
 *   // Optional: give common localized actions priority on shared letters
 *   LC_AcceleratorManager::addStandardActionName(QObject::tr("Open"));
 *   LC_AcceleratorManager::addStandardActionName(QObject::tr("Save"));
 *   LC_AcceleratorManager::addStandardActionName(QObject::tr("Close"));
 *   LC_AcceleratorManager::addStandardActionName(QObject::tr("Cancel"));
 *
 *   // Automatically assigns accelerators on QEvent::Show and updates on QEvent::LanguageChange
 *   LC_AcceleratorManager::setAutoManage(true);
 *
 *   // ... show main window ...
 *   return app.exec();
 *
 *   ---------------- Explicit Per-Dialog / Per-Window Management
 *
 * LC_SettingsDialog::LC_SettingsDialog(QWidget *parent)
 *    : QDialog(parent)
 * {
 *   m_ui.setupUi(this);
 *  // Exclude dynamic or decorative widgets from getting accelerators
 *  LC_AcceleratorManager::setNoAccel(m_ui.previewWidget);
 *  LC_AcceleratorManager::setNoAccel(m_ui.dynamicPathLabel);
 *
 *  // Assign accelerators for this dialog, its tab pages, and attached menus
 *  LC_AcceleratorManager::manage(this);
 * }
 *
 * -------------- Note: Retranslate (if will be supported)
 * if (event != nullptr && event->type() == QEvent::LanguageChange)
 *   {
 *       m_ui.retranslateUi(this);
 *       LC_AcceleratorManager::manage(this);
 *   }
 *
 * ----  Overriding Matching Policy
 * void LC_ExportDialog::initAccelerators()
 * {
 *   // Use KDE-style heuristic for this specific dialog
 *   LC_AcceleratorManager::manage(
 *       this,
 *       LC_AcceleratorManager::MatchingPolicy::Heuristic,
 *       false);
 * }
 * #ifndef NDEBUG
 * void LC_ExportDialog::auditAccelerators()
 * {
 *   // Ignores manual '&' weighting and prints conflicts/missing accelerators to LC_ERR
 *   LC_AcceleratorManager::manage(this, true);
 * }
 * #endif
 * ----------- Dynamic Context Menus & Dynamically Populated Widgets
 *  For standalone dynamically created context menus:
 *  void LC_CanvasView::contextMenuEvent(QContextMenuEvent *event)
 *   {
 *    QMenu menu(this);
 *    menu.addAction(tr("Copy"));
 *    menu.addAction(tr("Paste"));
 *    menu.addAction(tr("Properties"));
 *
 *    // Only needed explicitly if setAutoManage(true) is NOT enabled
 *    if (!LC_AcceleratorManager::isAutoManageEnabled())
 *    {
 *        LC_AcceleratorManager::manage(&menu);
 *    }
 *
 *    if (event != nullptr)
 *    {
 *        menu.exec(event->globalPos());
 *    }
 *  }
 *
 * --------- Dynamic Update
 * If you dynamically add new buttons or tabs to an already-shown window at runtime without triggering
 * Show, call manage() again on the updated container — previously auto-assigned & markers will be
 * cleanly recalculated without duplicating &:
 * void LC_PluginPanel::addPluginButton(const QString &title)
 * {
 *     auto *button = new QPushButton(title, this);
 *     m_layout->addWidget(button);
 *
 *     // Safe to call repeatedly; updates the scope cleanly
 *     LC_AcceleratorManager::manage(this);
 *  }
 *
 *
 */
class LC_AcceleratorManager {
public:
    enum class MatchingPolicy {
        Optimal,
        Heuristic
    };

    static void manage(QWidget* widget, bool programmersMode = false);
    static void manage(QWidget* widget, MatchingPolicy policy, bool programmersMode = false);

    static void setNoAccel(QWidget* widget);
    static bool isNoAccel(const QWidget* widget);

    static void setMatchingPolicy(MatchingPolicy policy);
    static MatchingPolicy matchingPolicy();

    static void setAutoManage(bool enabled);
    static bool isAutoManageEnabled();

    static void addStandardActionName(const QString& name);
};

#endif
