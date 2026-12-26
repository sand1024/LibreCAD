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

#include "lc_special_menu_service.h"

#include <QAction>
#include <QDockWidget>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QToolBar>
#include <QMenuBar>

#include "lc_action_factory.h"
#include "lc_action_group_manager.h"
#include "lc_group_names.h"
#include "lc_help_inspector.h"
#include "lc_mdiapplicationwindow.h"
#include "lc_namedviewslistwidget.h"
#include "lc_settings_app_styling.h"
#include "lc_settings_startup.h"
#include "lc_settings_window_options.h"
#include "lc_ucslistwidget.h"
#include "lc_view.h"
#include "lc_ucs.h"
#include "lc_workspacelistbutton.h"
#include "qc_applicationwindow.h"
#include "qc_mdiwindow.h"
#include "qg_graphicview.h"

LC_SpecialMenuService::LC_SpecialMenuService(QC_ApplicationWindow* appWin) : m_appWindow(appWin) {
}

QAction* LC_SpecialMenuService::getAction(const QString& name) const {
    if (m_appWindow != nullptr) {
        return m_appWindow->getAction(name);
    }
    return nullptr;
}

QMenu* LC_SpecialMenuService::createDynamicSubMenu(QMenu* parentMenu, const QString& title, const QString& iconPath,
                                                   const std::function<void(QMenu*)>& populateFunc) const {
    if (m_appWindow == nullptr || parentMenu == nullptr) {
        return nullptr;
    }

    // Only inherit tear-off if parent menu is also tear-off enabled (main menu bar only)
    const bool allowTearOff = CFG_AppStyling::o_AllowMenusTearOff && parentMenu->isTearOffEnabled();

    auto* subMenu = parentMenu->addMenu(title);
    if (subMenu == nullptr) {
        return nullptr;
    }

    if (!iconPath.isEmpty()) {
        subMenu->setIcon(QIcon(iconPath));
    }
    subMenu->setTearOffEnabled(allowTearOff);

    if (populateFunc != nullptr) {
        QObject::connect(subMenu, &QMenu::aboutToShow, subMenu, [subMenu, populateFunc]() {
            subMenu->clear();
            populateFunc(subMenu);
        });
    }

    return subMenu;
}

QAction* LC_SpecialMenuService::getDockWidgetToggleAction(const QString& actionToken) const {
    if (m_appWindow != nullptr) {
        auto* act = m_appWindow->getAction(actionToken);
        if (act != nullptr) {
            return act;
        }
    }
    return nullptr;
}

QAction* LC_SpecialMenuService::getSpecialAction(const QString& actionToken) const {
    return getDockWidgetToggleAction(actionToken);
}

bool LC_SpecialMenuService::isContextMenuContext(const QMenu* menu) const {
    if (menu == nullptr) {
        return false;
    }
    if (menu->testAttribute(Qt::WA_DeleteOnClose)) {
        return true;
    }
    const QWidget* w = menu;
    while (w != nullptr) {
        if (qobject_cast<const QMenuBar*>(w) != nullptr) {
            return false; // Under main QMenuBar
        }
        if (w->inherits("QG_GraphicView")) {
            return true; // Context menu on canvas
        }
        w = w->parentWidget();
    }
    return true; // Default to popup/context policy
}

QMenu* LC_SpecialMenuService::bindOrOmitSubMenu(QMenu* parentMenu, const QString& title, const QString& iconPath, bool isEmpty,
                                                const std::function<void(QMenu*)>& populateFunc) const {
    if (parentMenu == nullptr) {
        return nullptr;
    }

    if (isEmpty) {
        // Option C: In context menus, omit completely to save space
        if (isContextMenuContext(parentMenu)) {
            return nullptr;
        }

        // Option C: In main menu bar, show as disabled so user sees the feature exists
        auto* subMenu = parentMenu->addMenu(title);
        if (subMenu != nullptr) {
            if (!iconPath.isEmpty()) {
                subMenu->setIcon(QIcon(iconPath));
            }
            subMenu->menuAction()->setEnabled(false);
        }
        return subMenu;
    }

    return createDynamicSubMenu(parentMenu, title, iconPath, populateFunc);
}

bool LC_SpecialMenuService::bindMenu(const QString& specialMenuName, QMenu* parentMenu) {
    if (specialMenuName == LC_ActionNames::MenuRecentActions) {
        bindRecentActionsMenu(parentMenu);
        return true;
    }
    if (specialMenuName == LC_ActionNames::MenuRecentFiles) {
        bindRecentFilesMenu(parentMenu);
        return true;
    }
    if (specialMenuName == LC_ActionNames::MenuPlugins) {
        bindPluginsMenu(parentMenu);
        return true;
    }
    if (specialMenuName == LC_ActionNames::MenuWorkspacesRescue) {
        bindWorkspacesRescueMenu(parentMenu);
        return true;
    }
    if (specialMenuName == LC_ActionNames::MenuDockWidgets) {
        bindDockWidgetsMenu(parentMenu);
        return true;
    }
    if (specialMenuName == LC_ActionNames::MenuCadDockWidgets) {
        bindCadDockWidgetsMenu(parentMenu);
        return true;
    }
    if (specialMenuName == LC_ActionNames::MenuToolbars) {
        bindToolbarsMenu(parentMenu);
        return true;
    }
    if (specialMenuName == LC_ActionNames::MenuCadToolbars) {
        bindCadToolbarsMenu(parentMenu);
        return true;
    }
    if (specialMenuName == LC_ActionNames::MenuWorkspacesList) {
        bindWorkspacesListMenu(parentMenu);
        return true;
    }
    if (specialMenuName == LC_ActionNames::MenuDrawings) {
        bindDrawingsMenu(parentMenu);
        return true;
    }
    if (specialMenuName == LC_ActionNames::MenuNamedViewsList) {
        bindNamedViewsListMenu(parentMenu);
        return true;
    }
    if (specialMenuName == LC_ActionNames::MenuUCSList) {
        bindUCSListMenu(parentMenu);
        return true;
    }


    if (specialMenuName.startsWith(LC_ActionNames::PrefixSpecialAction)) {
        auto* toggleAct = getDockWidgetToggleAction(specialMenuName);
        if (toggleAct != nullptr) {
            parentMenu->addAction(toggleAct);
            return true;
        }
    }

    return false;
}

void LC_SpecialMenuService::bindRecentActionsMenu(QMenu* parentMenu) {
    if (m_appWindow == nullptr || parentMenu == nullptr) {
        return;
    }

    auto* gv = m_appWindow->getCurrentGraphicView();
    if (gv != nullptr) {
        auto* view = dynamic_cast<QG_GraphicView*>(gv);
        const auto recent = (gv != nullptr) ? view->getRecentActions() : QList<QAction*>();
        const bool isEmpty = recent.isEmpty();

        bindOrOmitSubMenu(parentMenu, QObject::tr("Recent Actions"), ":/icons/recent.lci", isEmpty, [recent](QMenu* menu) {
            for (auto* a : recent) {
                if (a != nullptr) {
                    auto* p = menu->addAction(a->icon(), a->iconText());
                    QObject::connect(p, &QAction::triggered, a, &QAction::trigger);
                }
            }
        });
    }
}

void LC_SpecialMenuService::bindRecentFilesMenu(QMenu* parentMenu) const {
    if (m_appWindow == nullptr || parentMenu == nullptr) {
        return;
    }

    QMenu* recent = m_appWindow->getRecentFilesMenu();
    LC_HelpInspector::setWidgetHelpTopic(recent, "menu-recent-files");
    const bool isEmpty = recent->actions().isEmpty();

    const bool allowTearOff = CFG_AppStyling::o_AllowMenusTearOff && parentMenu->isTearOffEnabled();
    recent->setTearOffEnabled(allowTearOff);

    if (isEmpty) {
        if (isContextMenuContext(parentMenu)) {
            return;
       }
       recent->menuAction()->setEnabled(false);
    }

    recent->menuAction()->setEnabled(true);
    parentMenu->addMenu(recent);
}

void LC_SpecialMenuService::bindPluginsMenu(QMenu* parentMenu) {
    if (m_appWindow != nullptr && parentMenu != nullptr) {
        QMenu* plugins = m_appWindow->getPluginsMenu();
        if (plugins != nullptr) {
            const bool isEmpty = plugins->actions().isEmpty();
            if (isEmpty) {
                if (isContextMenuContext(parentMenu)) {
                    return;
                }
                plugins->setEnabled(false);
            }
            else {
                plugins->setEnabled(true);
            }
            const bool allowTearOff = CFG_AppStyling::o_AllowMenusTearOff && parentMenu->isTearOffEnabled();
            plugins->setTearOffEnabled(allowTearOff);
            parentMenu->addMenu(plugins);
        }
    }
}

void LC_SpecialMenuService::populateDockWidgets(QMenu* menu, bool cadWidgetsOnly) const {
    if (m_appWindow == nullptr || menu == nullptr) {
        return;
    }

    auto* group = m_appWindow->getActionGroup(cadWidgetsOnly ? LC_GroupNames::CAD_DOCK_WIDGETS : LC_GroupNames::DOCK_WIDGETS);
    if (group != nullptr) {
        for (auto* act : group->actions()) {
            if (act != nullptr) {
                menu->addAction(act);
            }
        }
    }
}

void LC_SpecialMenuService::bindDockWidgetsMenu(QMenu* parentMenu) {
    auto* group = m_appWindow->getActionGroup(LC_GroupNames::DOCK_WIDGETS);
    createDynamicSubMenu(parentMenu, group->getTitle(), QString(group->getIconPath()), [this](QMenu* menu) {
        populateDockWidgets(menu, false);
    });
}

void LC_SpecialMenuService::bindCadDockWidgetsMenu(QMenu* parentMenu) {
    if (!CFG_Startup::o_EnableCADDockWidgets) {
        return;
    }
    auto* group = m_appWindow->getActionGroup(LC_GroupNames::CAD_DOCK_WIDGETS);
    createDynamicSubMenu(parentMenu, group->getTitle(), QString(group->getIconPath()), [this](QMenu* menu) {
        populateDockWidgets(menu, true);
    });
}

void LC_SpecialMenuService::populateToolbars(QMenu* menu, bool cadToolbarsOnly) const {
    if (m_appWindow == nullptr || menu == nullptr) {
        return;
    }

    QList<QToolBar*> toolbarsList = m_appWindow->findChildren<QToolBar*>();
    QList<QToolBar*> filtered;

    for (auto* tb : toolbarsList) {
        if (tb != nullptr) {
            const bool isCad = (tb->property("_group").toInt() == 2);
            if (cadToolbarsOnly == isCad) {
                filtered.append(tb);
            }
        }
    }

    m_appWindow->sortWidgetsByGroupAndTitle(filtered);
    for (auto* tb : filtered) {
        if (tb != nullptr) {
            menu->addAction(tb->toggleViewAction());
        }
    }
}

void LC_SpecialMenuService::bindToolbarsMenu(QMenu* parentMenu) {
    auto menu = createDynamicSubMenu(parentMenu, QObject::tr("&Toolbars"), QString(), [this](QMenu* menu) {
        populateToolbars(menu, false);
    });
    LC_HelpInspector::setWidgetHelpTopic(menu, "menu-toolbars");
}

void LC_SpecialMenuService::bindCadToolbarsMenu(QMenu* parentMenu) {
    if (!CFG_Startup::o_EnableCADToolbars) {
        return;
    }
    auto menu = createDynamicSubMenu(parentMenu, QObject::tr("&CAD Toolbars"), QString(), [this](QMenu* menu) {
        populateToolbars(menu, true);
    });
    LC_HelpInspector::setWidgetHelpTopic(menu, "menu-cad-toolbars");
}

void LC_SpecialMenuService::bindDrawingsMenu(QMenu* parentMenu) {
    if (m_appWindow == nullptr || parentMenu == nullptr) {
        return;
    }

    const QString cleanTitle = parentMenu->title().remove('&').trimmed();
    const bool isAlreadyDrawingsMenu = (cleanTitle == QObject::tr("Drawings") || cleanTitle == "Drawings");

    if (isAlreadyDrawingsMenu) {
        // Direct mounting into top-level menu bar container
        QObject::connect(parentMenu, &QMenu::aboutToShow, parentMenu, [this, parentMenu]() {
            parentMenu->clear();
            populateDrawings(parentMenu);
        });
    }
    else {
        // Nested mounting as a submenu (e.g. inside Workspace menu)
        auto menu = createDynamicSubMenu(parentMenu, QObject::tr("&Drawings"), ":/icons/document.lci", [this](QMenu* menu) {
            populateDrawings(menu);
        });
        LC_HelpInspector::setWidgetHelpTopic(menu, "mdi-drawings-list");
    }
}

void LC_SpecialMenuService::bindWorkspacesRescueMenu(QMenu* parentMenu) {
    if (CFG_AppState::o_MainMenuVisible || parentMenu == nullptr) {
        return;
    }

    createDynamicSubMenu(parentMenu, QObject::tr("Workspaces"), ":/icons/workspace.lci", [this](QMenu* menu) {
        auto* actFullscreen = getAction("Fullscreen");
        if (actFullscreen != nullptr) {
            menu->addAction(actFullscreen);
        }
        auto* actMainMenu = getAction("MainMenu");
        if (actMainMenu != nullptr) {
            menu->addAction(actMainMenu);
        }
        menu->addSeparator();

        // 1. Area Toggles
        auto* tbAreas = menu->addMenu(QObject::tr("Toolbar Areas"));
        tbAreas->addAction(getAction("LeftTBAreaToggle"));
        tbAreas->addAction(getAction("RightTBAreaToggle"));
        tbAreas->addAction(getAction("TopTBAreaToggle"));
        tbAreas->addAction(getAction("BottomTBAreaToggle"));

        auto* dockAreas = menu->addMenu(QObject::tr("Dock Areas"));
        dockAreas->addAction(getAction("LeftDockAreaToggle"));
        dockAreas->addAction(getAction("RightDockAreaToggle"));
        dockAreas->addAction(getAction("TopDockAreaToggle"));
        dockAreas->addAction(getAction("BottomDockAreaToggle"));
        dockAreas->addAction(getAction("FloatingDockwidgetsToggle"));

        // 2. Widget & Toolbar Menus
        bindDockWidgetsMenu(menu);
        bindToolbarsMenu(menu);
        bindCadDockWidgetsMenu(menu);
        bindCadToolbarsMenu(menu);
        menu->addSeparator();

        // 3. Workspace Operations
        auto* actRedock = getAction("RedockWidgets");
        if (actRedock != nullptr) {
            menu->addAction(actRedock);
        }

        menu->addSeparator();
        auto* actCreateWs = getAction("WorkspaceCreate");
        if (actCreateWs != nullptr) {
            menu->addAction(actCreateWs);
        }
        bindWorkspacesListMenu(menu);
    });
}

void LC_SpecialMenuService::bindWorkspacesListMenu(QMenu* parentMenu) {

    QList<QPair<int, QString>> wsList;
    m_appWindow->fillWorkspacesList(wsList);
    const bool isEmpty = wsList.isEmpty();

    auto menu = bindOrOmitSubMenu(parentMenu, QObject::tr("Restore Workspace"), ":/icons/workspace.lci", isEmpty, [this, isEmpty, wsList](QMenu* menu) {
        for (const auto& ws : wsList) {
            auto* act = menu->addAction(ws.second);
            const int id = ws.first;
            QObject::connect(act, &QAction::triggered, m_appWindow, [this, id]() {
                m_appWindow->applyWorkspaceById(id);
            });
        }
    });
    LC_HelpInspector::setWidgetHelpTopic(menu, "menu-workspaces-restore");
}

void LC_SpecialMenuService::populateDrawings(QMenu* menu) const {
    if (m_appWindow == nullptr || menu == nullptr) {
        return;
    }

    QMdiArea* mdiArea = m_appWindow->getMdiArea();
    if (mdiArea == nullptr) {
        return;
    }

    using namespace CFG_DrawingDocumentsMDIOptions;
    const bool tabbed = (mdiArea->viewMode() == QMdiArea::TabbedView);
    const bool allowTearOff = CFG_AppStyling::o_AllowMenusTearOff && menu->isTearOffEnabled();

    // 1. MDI View Mode Toggles
    auto* actTab = menu->addAction(QObject::tr("Ta&b mode"), m_appWindow, &LC_MDIApplicationWindow::slotToggleTab);
    actTab->setCheckable(true);
    actTab->setChecked(tabbed);
    LC_HelpInspector::setActionHelpTopic(actTab, "mdi-windows-tabify");

    auto* actWin = menu->addAction(QObject::tr("&Window mode"), m_appWindow, &LC_MDIApplicationWindow::slotToggleTab);
    actWin->setCheckable(true);
    actWin->setChecked(!tabbed);
    LC_HelpInspector::setActionHelpTopic(actWin, "mdi-window-arrange");

    // 2. Conditional Submenus (Layout for Tab Mode, Arrange for Window Mode)
    if (tabbed) {
        auto* layoutSub = menu->addMenu(QObject::tr("&Layout"));
        if (layoutSub != nullptr) {
            LC_HelpInspector::setWidgetHelpTopic(layoutSub, "mdi-windows-tabify");
            layoutSub->setTearOffEnabled(allowTearOff);

            auto* actRounded = layoutSub->addAction(QObject::tr("Rounded"), m_appWindow, &LC_MDIApplicationWindow::slotTabShapeRounded);
            actRounded->setCheckable(true);
            actRounded->setChecked(o_DocumentTabShape == RS2::Rounded);

            auto* actTriangular = layoutSub->addAction(QObject::tr("Triangular"), m_appWindow, &LC_MDIApplicationWindow::slotTabShapeTriangular);
            actTriangular->setCheckable(true);
            actTriangular->setChecked(o_DocumentTabShape == RS2::Triangular);

            layoutSub->addSeparator();

            auto* actNorth = layoutSub->addAction(QObject::tr("North"), m_appWindow, &LC_MDIApplicationWindow::slotTabPositionNorth);
            actNorth->setCheckable(true);
            actNorth->setChecked(o_DocumentTabPosition == RS2::North);

            auto* actSouth = layoutSub->addAction(QObject::tr("South"), m_appWindow, &LC_MDIApplicationWindow::slotTabPositionSouth);
            actSouth->setCheckable(true);
            actSouth->setChecked(o_DocumentTabPosition == RS2::South);

            auto* actEast = layoutSub->addAction(QObject::tr("East"), m_appWindow, &LC_MDIApplicationWindow::slotTabPositionEast);
            actEast->setCheckable(true);
            actEast->setChecked(o_DocumentTabPosition == RS2::East);
            auto* actWest = layoutSub->addAction(QObject::tr("West"), m_appWindow, &LC_MDIApplicationWindow::slotTabPositionWest);
            actWest->setCheckable(true);
            actWest->setChecked(o_DocumentTabPosition == RS2::West);
        }
    }
    else {
        auto* arrangeSub = menu->addMenu(QObject::tr("&Arrange"));
        if (arrangeSub != nullptr) {
            LC_HelpInspector::setWidgetHelpTopic(arrangeSub, "mdi-window-arrange");
            arrangeSub->setTearOffEnabled(allowTearOff);

            auto* actMax = arrangeSub->addAction(QObject::tr("&Maximized"), m_appWindow, &LC_MDIApplicationWindow::slotSetMaximized);
            actMax->setCheckable(true);
            actMax->setChecked(o_SubWindowMode == RS2::Maximized);

            arrangeSub->addSeparator();
            arrangeSub->addAction(QObject::tr("&Cascade"), m_appWindow, &LC_MDIApplicationWindow::slotCascade);
            arrangeSub->addAction(QObject::tr("&Tile"), m_appWindow, &LC_MDIApplicationWindow::slotTile);
            arrangeSub->addAction(QObject::tr("Tile &Vertically"), m_appWindow, &LC_MDIApplicationWindow::slotTileVertical);
            arrangeSub->addAction(QObject::tr("Tile &Horizontally"), m_appWindow, &LC_MDIApplicationWindow::slotTileHorizontal);
        }
    }

    // 3. Open Drawings Subwindow List
    const auto windowList = mdiArea->subWindowList();
    if (!windowList.isEmpty()) {
        menu->addSeparator();
        const QMdiSubWindow* active = mdiArea->activeSubWindow();
        for (int i = 0; i < windowList.size(); ++i) {
            auto* sub = windowList.at(i);
            if (sub == nullptr) {
                continue;
            }

            QString title = sub->windowTitle();
            if (title.contains("[*]")) {
                const qsizetype idx = title.lastIndexOf("[*]");
                auto* mdiWin = qobject_cast<QC_MDIWindow*>(sub);
                const bool isMod = (mdiWin != nullptr) ? mdiWin->isWindowModified() : false;
                if (isMod) {
                    title.replace(idx, 3, "*");
                }
                else {
                    title.remove(idx, 3);
                }
            }

            auto* act = menu->addAction(sub->windowIcon(), title, m_appWindow, &QC_ApplicationWindow::slotWindowsMenuActivated);
            act->setCheckable(true);
            act->setData(i);
            act->setChecked(sub == active);
        }
    }
}


void LC_SpecialMenuService::bindNamedViewsListMenu(QMenu* parentMenu) {
    if (m_appWindow == nullptr || parentMenu == nullptr) {
        return;
    }

    auto* viewsWidget = m_appWindow->getNamedViewsListWidget();
    QList<LC_View*> viewsList;
    if (viewsWidget != nullptr) {
        viewsWidget->fillViewsList(viewsList);
    }
    const bool isEmpty = viewsList.isEmpty();
    auto menu = bindOrOmitSubMenu(parentMenu, QObject::tr("Restore View"), ":/icons/nview_visible.lci", isEmpty, [this, viewsList](QMenu* menu) {
        auto* viewsWidget = m_appWindow->getNamedViewsListWidget();
        if (viewsWidget != nullptr) {
            for (const auto* v : viewsList) {
                if (v != nullptr) {
                    const QString name = v->getName();
                    auto* act = menu->addAction(viewsWidget->getViewTypeIcon(v), name);
                    QObject::connect(act, &QAction::triggered, m_appWindow, [this, name]() {
                        m_appWindow->restoreNamedView(name);
                    });
                }
            }
        }
    });

    LC_HelpInspector::setWidgetHelpTopic(menu, "menu-named-views-list");
}

void LC_SpecialMenuService::bindUCSListMenu(QMenu* parentMenu) {
    if (m_appWindow == nullptr || parentMenu == nullptr) {
        return;
    }

    auto* ucsWidget = m_appWindow->getUCSListWidget();
    QList<LC_UCS*> ucsList;
    if (ucsWidget != nullptr) {
        ucsWidget->fillUCSList(ucsList);
    }
    const bool isEmpty = ucsList.isEmpty();

    bindOrOmitSubMenu(parentMenu, QObject::tr("User Coordinate Systems"), ":/icons/ucs_ucs.lci", isEmpty, [this, ucsList](QMenu* menu) {
        auto* ucsWidget = m_appWindow->getUCSListWidget();
        if (ucsWidget != nullptr) {
            const auto* activeUCS = ucsWidget->getActiveUCS();

            for (const auto* u : ucsList) {
                if (u != nullptr) {
                    const QString name = u->getName();
                    auto* act = menu->addAction(ucsWidget->getUCSTypeIcon(u), name);
                    act->setCheckable(true);
                    act->setChecked(u == activeUCS);
                    const QModelIndex idx = ucsWidget->getIndexForUCS(u);

                    QObject::connect(act, &QAction::triggered, ucsWidget, [ucsWidget, idx]() {
                        ucsWidget->applyUCSByIndex(idx);
                    });
                }
            }
        }
    });
}

bool LC_SpecialMenuService::embedToolbarControl(const QString& widgetToken, QToolBar* targetToolbar) {
    if (m_appWindow == nullptr || targetToolbar == nullptr) {
        return false;
    }

    if (widgetToken == LC_ActionNames::WidgetUCSSelector) {
        auto ucsListWidget = m_appWindow->getUCSListWidget();
        if (ucsListWidget != nullptr) {
            auto* ucsCreate = m_appWindow->getAction("UCSCreate");
            auto* ucsSetWcs = m_appWindow->getAction("UCSSetWCS");
            ucsSetWcs->setCheckable(false);
            QObject::connect(ucsSetWcs, &QAction::triggered, ucsListWidget, &LC_UCSListWidget::setWCS);
            const auto ucsSelectionWidget = ucsListWidget->createSelectionWidget(ucsCreate, ucsSetWcs);
            ucsListWidget->setStateWidget(m_appWindow->getUcsStateWidget());
            if (ucsSelectionWidget != nullptr) {
                targetToolbar->addWidget(ucsSelectionWidget);
                return true;
            }
        }
    }
    else if (widgetToken == LC_ActionNames::WidgetNamedViewsSelector) {
        auto namedViewsListWidget = m_appWindow->getNamedViewsListWidget();
        if (namedViewsListWidget != nullptr) {
            auto* saveView = m_appWindow->getAction("ZoomViewSave");
            auto* restoreView = m_appWindow->getAction("ZoomViewRestore");
            auto* w = namedViewsListWidget->createSelectionWidget(saveView, restoreView);
            if (w != nullptr) {
                targetToolbar->addWidget(w);
                return true;
            }
        }
    }
    else if (widgetToken == LC_ActionNames::WidgetWorkspaceSelector) {
        auto* w = new LC_WorkspaceListButton(m_appWindow);
        auto* restoreAction = m_appWindow->getAction("WorkspaceRestore");
        if (restoreAction != nullptr) {
            w->setDefaultAction(restoreAction);
            QObject::connect(m_appWindow, &QC_ApplicationWindow::workspacesChanged, w, &LC_WorkspaceListButton::enableSubActions);
            QObject::connect(m_appWindow, &QC_ApplicationWindow::workspacesChanged, restoreAction, &QAction::setEnabled);
        }
        targetToolbar->addWidget(w);
        return true;
    }

    return false;
}
