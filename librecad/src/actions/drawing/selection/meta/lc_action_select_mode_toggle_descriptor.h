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

#ifndef LC_ACTIONSELECTMODETOGGLE_DESCRIPTOR_H
#define LC_ACTIONSELECTMODETOGGLE_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QAction>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_action_select_mode_toggle.h"
#include "lc_settings_selection.h"
#include "rs_settings.h"

namespace ActionSelectModeToggle {
    inline constexpr auto NAME = "SelectionModeToggle";
    inline constexpr auto TYPE = RS2::ActionSelectModeToggle;
    inline constexpr auto GROUP = LC_GroupNames::SELECT;
    inline constexpr auto ICON = ":/icons/select_mode_add.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Additive/Exclusive Selection", NAME), ICON, actions::tr("Toggles between additive selection and single selection modes."));
        d->capabilities(ActionCheckable | ActionInvocableViaCommandLine | ActionExcludedFromRecentMenu | ActionAvailableInPrintPreview);
        // the entry shows the stored selection mode and follows it when the same option is
        // changed from somewhere else; the toggle never becomes the current tool in the view
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            action->setProperty("_SetAsCurrentActionInView", false);
            action->setChecked(CFG_Selection::o_Additivity.get());
            QObject::connect(RS_SETTINGS, &RS_Settings::optionChanged, action,
                             [action](const QString& groupName, const QString& propertyName, QVariant, const QVariant& newValue) {
                                 if (groupName == CFG_Selection::Group.groupName()
                                     && propertyName == CFG_Selection::o_Additivity.key()) {
                                     action->setChecked(newValue.toBool());
                                 }
                             });
        });
        d->defaultCommands(
            QT_TRANSLATE_NOOP3("cmd", "smtoggle", "select mode toggle - command"),
            QT_TRANSLATE_NOOP3("cmd", "ms", "select mode toggle - keycode"), {
                QT_TRANSLATE_NOOP3("cmd", "smt", "select mode toggle - alias")
            });
        d->factory([](LC_ActionContext* ctx, void*)->RS_ActionInterface* {
            return new LC_ActionSelectModeToggle(ctx);
        });
        return d;
    }
}


#endif
