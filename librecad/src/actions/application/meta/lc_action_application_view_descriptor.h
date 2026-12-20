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

#ifndef LC_ACTION_APPLICATION_VIEW_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_VIEW_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QAction>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_settings_app_state.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationFocusCommand {
    inline constexpr auto NAME = "FocusCommand";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/editclear.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Focus on Command Line", NAME), ICON, actions::tr("Transfers keyboard focus directly to the command line input."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFocusCommandLine(); });
        return d;
    }
}

namespace ActionApplicationFocusOptions {
    inline constexpr auto NAME = "FocusOptions";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/drawing_settings.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Focus on Options Widget", NAME), ICON, actions::tr("Transfers keyboard focus directly to the active tool options bar."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFocusOptionsWidget(); });
        return d;
    }
}

namespace ActionApplicationFullscreen {
    inline constexpr auto NAME = "Fullscreen";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/fullscreen.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Fullscreen", NAME), ICON, actions::tr("Toggles full screen application display mode."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleFullscreen(checked); });

        // the mode is stored by the application, so a session that ended full screen starts full screen
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            action->setChecked(CFG_AppState::o_FullscreenMode.get());
        });
        return d;
    }
}

namespace ActionApplicationMainMenu {
    inline constexpr auto NAME = "MainMenu";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/main_menu.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Main Menu", NAME), ICON, actions::tr("Toggles visibility of the top menu bar."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->toggleMainMenu(checked); });

        // the bar is shown or hidden according to the stored application state
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            action->setChecked(CFG_AppState::o_MainMenuVisible.get());
        });
        return d;
    }
}

namespace ActionApplicationViewAntialiasing {
    inline constexpr auto NAME = "ViewAntialiasing";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/anti_aliasing.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Antialiasing", NAME), ICON, actions::tr("Toggles smooth anti-aliased rendering for graphics."));
        d->capabilities(ActionCheckable | ActionToggled);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->slotViewAntialiasing(checked); });

        // the window reports the antialiasing state, so the entry shows what the views do
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            if (w != nullptr) {
                QObject::connect(w, &QC_ApplicationWindow::antialiasingChanged, action, &QAction::setChecked);
            }
        });
        return d;
    }
}

namespace ActionApplicationViewDraft {
    inline constexpr auto NAME = "ViewDraft";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/draft.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Draft", NAME), ICON, actions::tr("Toggles draft mode: uses fixed line widths and simple text and image rendering for maximum redraw speed."));
        d->capabilities(ActionCheckable | ActionToggled);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->slotViewDraft(checked); });

        // the windows report draft mode, so the entry mirrors the active drawing
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            if (w != nullptr) {
                QObject::connect(w, &QC_ApplicationWindow::draftChanged, action, &QAction::setChecked);
            }
        });
        return d;
    }
}

namespace ActionApplicationViewGrid {
    inline constexpr auto NAME = "ViewGrid";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/grid.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Grid", NAME), ICON, actions::tr("Toggles visibility of the drawing grid."));
        d->capabilities(ActionCheckable | ActionToggled);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->slotViewGrid(checked); });

        // the grid is a property of the drawing; the entry shows the state of the active one
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            if (w != nullptr) {
                QObject::connect(w, &QC_ApplicationWindow::gridChanged, action, &QAction::setChecked);
            }
        });
        return d;
    }
}

namespace ActionApplicationViewGridIsoLeft {
    inline constexpr auto NAME = "ViewGridIsoLeft";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/grid_iso_left.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Isometric Left Grid", NAME), ICON, actions::tr("Switches drawing grid to isometric left plane."));
        d->capabilities(ActionCheckable | ActionToggled);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->slotViewGridIsoLeft(checked); });
        return d;
    }
}

namespace ActionApplicationViewGridIsoRight {
    inline constexpr auto NAME = "ViewGridIsoRight";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/grid_iso_right.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Isometric Right Grid", NAME), ICON, actions::tr("Switches drawing grid to isometric right plane."));
        d->capabilities(ActionCheckable | ActionToggled);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->slotViewGridIsoRight(checked); });
        return d;
    }
}

namespace ActionApplicationViewGridIsoTop {
    inline constexpr auto NAME = "ViewGridIsoTop";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/grid_iso_top.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Isometric Top Grid", NAME), ICON, actions::tr("Switches drawing grid to isometric top plane."));
        d->capabilities(ActionCheckable | ActionToggled);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->slotViewGridIsoTop(checked); });
        return d;
    }
}

namespace ActionApplicationViewGridOrtho {
    inline constexpr auto NAME = "ViewGridOrtho";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/grid_ortho.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Orthogonal Grid", NAME), ICON, actions::tr("Switches drawing grid to standard Cartesian orthogonal grid."));
        d->capabilities(ActionCheckable | ActionToggled);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->slotViewGridOrtho(checked); });
        return d;
    }
}

namespace ActionApplicationViewLinesDraft {
    inline constexpr auto NAME = "ViewLinesDraft";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/draftLineWidth.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Draft Lines", NAME), ICON, actions::tr("Toggles draft mode line widths (no width scaling, fixed line width)."));
        d->capabilities(ActionCheckable | ActionToggled);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->slotViewDraftLines(checked); });

        // draft line widths follow draft mode: switching the latter off leaves the entry disabled
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            if (w != nullptr) {
                QObject::connect(w, &QC_ApplicationWindow::draftChanged, action, &QAction::setDisabled);
            }
        });
        return d;
    }
}

namespace ActionApplicationViewStatusBar {
    inline constexpr auto NAME = "ViewStatusBar";
    inline constexpr auto GROUP = LC_GroupNames::VIEW;
    inline constexpr auto ICON = ":/icons/status_bar.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Statusbar", NAME), ICON, actions::tr("Toggles visibility of the bottom status bar."));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->slotViewStatusBar(checked); });

        // the bar is shown or hidden according to the stored application state
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            action->setChecked(CFG_AppState::o_StatusBarVisible.get());
        });
        return d;
    }
}


#endif
