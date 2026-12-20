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

#ifndef RS_ACTIONOPTIONSDRAWING_DESCRIPTOR_H
#define RS_ACTIONOPTIONSDRAWING_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QAction>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "rs_actionoptionsdrawing.h"
#include "qc_applicationwindow.h"

namespace ActionOptionsDrawing {
    inline constexpr auto NAME = "OptionsDrawing";
    inline constexpr auto TYPE = RS2::ActionOptionsDrawing;
    inline constexpr auto GROUP = LC_GroupNames::OPTIONS;
    inline constexpr auto ICON = ":/icons/drawing_settings.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Current Drawing Preferences", NAME), ICON, actions::tr("Configures units, grid, dimensions, and paper for active drawing."));
        d->capabilities(ActionInvocableViaCommandLine);
        // drawing preferences need a drawing: the entry is enabled only while one is open
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            if (w != nullptr) {
                QObject::connect(w, &QC_ApplicationWindow::windowsChanged, action, &QAction::setEnabled);
            }
        });
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "drawpref", "drawing preferences - command"),
            QT_TRANSLATE_NOOP3("cmd", "dp", "drawing preferences - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "drawingoptions", "drawing preferences - alias"),
                QT_TRANSLATE_NOOP3("cmd", "drawingpreferences", "drawing preferences - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new RS_ActionOptionsDrawing(ctx);
        });
        return d;
    }
}


#endif
