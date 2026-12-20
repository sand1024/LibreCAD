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

#ifndef LC_ACTION_APPLICATION_OPTIONS_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_OPTIONS_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QAction>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationDeviceOptions {
    inline constexpr auto NAME = "DeviceOptions";
    inline constexpr auto GROUP = LC_GroupNames::OPTIONS;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Device Options", NAME), ICON, actions::tr("Configures pointing devices, mice, and digitizer tablets."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->showDeviceOptions(); });
        return d;
    }
}

namespace ActionApplicationOptionsCustomization {
    inline constexpr auto NAME = "OptionsCustomization";
    inline constexpr auto GROUP = LC_GroupNames::OPTIONS;
    inline constexpr auto ICON = ":/icons/options_customize.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Customization", NAME), ICON, actions::tr("Customizes keyboard shortcuts, command aliases, menus, and toolbars."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotOptionsCustomization(); });
        return d;
    }
}

namespace ActionApplicationOptionsDrafting {
    inline constexpr auto NAME = "OptionsDrafting";
    inline constexpr auto GROUP = LC_GroupNames::OPTIONS;
    inline constexpr auto ICON = ":/icons/options_drafting.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Drafting Preferences", NAME), ICON, actions::tr("Customizes visual and other settings that affect drawing area."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotOptionsDrafting(); });
        return d;
    }
}

namespace ActionApplicationOptionsGeneral {
    inline constexpr auto NAME = "OptionsGeneral";
    inline constexpr auto GROUP = LC_GroupNames::OPTIONS;
    inline constexpr auto ICON = ":/icons/settings.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Application Preferences", NAME), ICON, actions::tr("Configures global application settings, paths, and defaults."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotOptionsGeneral(); });

        // the entry opens a dialog; on macOS the platform would otherwise move it into the
        // application menu because of its name, so it is kept where the menu places it
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            action->setMenuRole(QAction::NoRole);
        });
        return d;
    }
}

namespace ActionApplicationOptionsStyling {
    inline constexpr auto NAME = "OptionsStyling";
    inline constexpr auto GROUP = LC_GroupNames::OPTIONS;
    inline constexpr auto ICON = ":/icons/options_styling.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("UI Styling", NAME), ICON, actions::tr("Configures themes, colors, and visual styling for the user interface."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->stylingOptionsDialog(); });
        return d;
    }
}

namespace ActionApplicationReloadStyleSheet {
    inline constexpr auto NAME = "ReloadStyleSheet";
    inline constexpr auto GROUP = LC_GroupNames::OPTIONS;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Reload Style Sheet", NAME), ICON, actions::tr("Reloads active CSS style sheet from disk."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->reloadStyleSheet(); });
        return d;
    }
}

namespace ActionApplicationShortcutsOptions {
    inline constexpr auto NAME = "ShortcutsOptions";
    inline constexpr auto GROUP = LC_GroupNames::OPTIONS;
    inline constexpr auto ICON = ":/icons/shortcuts_settings.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Keyboard Shortcuts", NAME), ICON, actions::tr("Opens keyboard shortcuts customization page."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotOptionsShortcuts(); });
        return d;
    }
}


#endif
