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

#ifndef LC_ACTION_APPLICATION_INFO_CURSOR_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_INFO_CURSOR_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QAction>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_infocursorsettingsmanager.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationEntityDescriptionInfo {
    inline constexpr auto NAME = "EntityDescriptionInfo";
    inline constexpr auto GROUP = LC_GroupNames::INFO_CURSOR;
    inline constexpr auto ICON = ":/icons/entity_description_info.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Show Entity Description", NAME), ICON, actions::tr("Displays entity description and layer information in cursor overlay."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->slotShowEntityDescriptionOnHover(checked); });

        // the description is the sixth zone of the overlay: it exists only while the overlay
        // itself is on, and the window reports whenever the hover description is switched
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            action->setProperty("InfoCursorActionTag", 6);
            if (w == nullptr) {
                return;
            }
            QObject::connect(w, &QC_ApplicationWindow::showEntityDescriptionOnHoverChanged, action, &QAction::setChecked);
            if (const auto manager = w->getInfoCursorSettingsManager(); manager != nullptr) {
                QObject::connect(manager, &LC_InfoCursorSettingsManager::showInfoCursorSettingChanged, action, &QAction::setVisible);
            }
        });
        return d;
    }
}

namespace ActionApplicationInfoCursorAbs {
    inline constexpr auto NAME = "InfoCursorAbs";
    inline constexpr auto GROUP = LC_GroupNames::INFO_CURSOR;
    inline constexpr auto ICON = ":/icons/info_cursor_zone1.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Absolute Pos", NAME), ICON, actions::tr("Displays absolute Cartesian coordinates on the cursor overlay."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // the absolute position zone is tag 1 of the overlay: it follows the overlay switch,
        // so the manager reports whenever that switch changes
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            action->setProperty("InfoCursorActionTag", 1);
            if (w == nullptr) {
                return;
            }
            if (const auto manager = w->getInfoCursorSettingsManager(); manager != nullptr) {
                QObject::connect(action, &QAction::triggered, manager, &LC_InfoCursorSettingsManager::slotInfoCursorSetting);
                QObject::connect(manager, &LC_InfoCursorSettingsManager::showInfoCursorSettingChanged, action, &QAction::setEnabled);
            }
        });
        return d;
    }
}

namespace ActionApplicationInfoCursorCaughtEntity {
    inline constexpr auto NAME = "InfoCursorCaughtEntity";
    inline constexpr auto GROUP = LC_GroupNames::INFO_CURSOR;
    inline constexpr auto ICON = ":/icons/info_cursor_zone2_entity.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Caught Entity", NAME), ICON, actions::tr("Displays hovered entity properties and type on cursor overlay."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // the caught entity zone is tag 5 of the overlay: it follows the overlay switch,
        // so the manager reports whenever that switch changes
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            action->setProperty("InfoCursorActionTag", 5);
            if (w == nullptr) {
                return;
            }
            if (const auto manager = w->getInfoCursorSettingsManager(); manager != nullptr) {
                QObject::connect(action, &QAction::triggered, manager, &LC_InfoCursorSettingsManager::slotInfoCursorSetting);
                QObject::connect(manager, &LC_InfoCursorSettingsManager::showInfoCursorSettingChanged, action, &QAction::setEnabled);
            }
        });
        return d;
    }
}

namespace ActionApplicationInfoCursorEnable {
    inline constexpr auto NAME = "InfoCursorEnable";
    inline constexpr auto GROUP = LC_GroupNames::INFO_CURSOR;
    inline constexpr auto ICON = ":/icons/info_cursor_enable.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Enable Info Cursor", NAME), ICON, actions::tr("Toggles visibility of the interactive info cursor overlay."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // the overlay itself is tag 0: it is the switch every zone of the overlay depends on
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            action->setProperty("InfoCursorActionTag", 0);
            if (w == nullptr) {
                return;
            }
            if (const auto manager = w->getInfoCursorSettingsManager(); manager != nullptr) {
                QObject::connect(action, &QAction::triggered, manager, &LC_InfoCursorSettingsManager::slotInfoCursorSetting);
            }
        });
        return d;
    }
}

namespace ActionApplicationInfoCursorPrompt {
    inline constexpr auto NAME = "InfoCursorPrompt";
    inline constexpr auto GROUP = LC_GroupNames::INFO_CURSOR;
    inline constexpr auto ICON = ":/icons/info_cursor_zone4.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Prompt", NAME), ICON, actions::tr("Displays action instructions and prompts beside the cursor."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // the prompt zone is tag 4 of the overlay: it follows the overlay switch, so the
        // manager reports whenever that switch changes
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            action->setProperty("InfoCursorActionTag", 4);
            if (w == nullptr) {
                return;
            }
            if (const auto manager = w->getInfoCursorSettingsManager(); manager != nullptr) {
                QObject::connect(action, &QAction::triggered, manager, &LC_InfoCursorSettingsManager::slotInfoCursorSetting);
                QObject::connect(manager, &LC_InfoCursorSettingsManager::showInfoCursorSettingChanged, action, &QAction::setEnabled);
            }
        });
        return d;
    }
}

namespace ActionApplicationInfoCursorRel {
    inline constexpr auto NAME = "InfoCursorRel";
    inline constexpr auto GROUP = LC_GroupNames::INFO_CURSOR;
    inline constexpr auto ICON = ":/icons/info_cursor_zone3.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Relative", NAME), ICON, actions::tr("Displays relative coordinates from relative zero on cursor overlay."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // the relative coordinates zone is tag 3 of the overlay: it follows the overlay
        // switch, so the manager reports whenever that switch changes
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            action->setProperty("InfoCursorActionTag", 3);
            if (w == nullptr) {
                return;
            }
            if (const auto manager = w->getInfoCursorSettingsManager(); manager != nullptr) {
                QObject::connect(action, &QAction::triggered, manager, &LC_InfoCursorSettingsManager::slotInfoCursorSetting);
                QObject::connect(manager, &LC_InfoCursorSettingsManager::showInfoCursorSettingChanged, action, &QAction::setEnabled);
            }
        });
        return d;
    }
}

namespace ActionApplicationInfoCursorSnap {
    inline constexpr auto NAME = "InfoCursorSnap";
    inline constexpr auto GROUP = LC_GroupNames::INFO_CURSOR;
    inline constexpr auto ICON = ":/icons/info_cursor_zone2.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Snap", NAME), ICON, actions::tr("Displays active magnetic snap mode details on the cursor overlay."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // the snap zone is tag 2 of the overlay: it follows the overlay switch, so the
        // manager reports whenever that switch changes
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            action->setProperty("InfoCursorActionTag", 2);
            if (w == nullptr) {
                return;
            }
            if (const auto manager = w->getInfoCursorSettingsManager(); manager != nullptr) {
                QObject::connect(action, &QAction::triggered, manager, &LC_InfoCursorSettingsManager::slotInfoCursorSetting);
                QObject::connect(manager, &LC_InfoCursorSettingsManager::showInfoCursorSettingChanged, action, &QAction::setEnabled);
            }
        });
        return d;
    }
}


#endif
