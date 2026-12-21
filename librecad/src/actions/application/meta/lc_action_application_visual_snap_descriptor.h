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

#ifndef LC_ACTION_APPLICATION_VISUAL_SNAP_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_VISUAL_SNAP_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QAction>
#include <QIcon>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_settings_snap_visual.h"
#include "rs_settings.h"
#include "lc_actioncontext.h"
#include "rs_actioninterface.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationSnapVisual {
    inline constexpr auto NAME = "SnapVisual";
    inline constexpr auto GROUP = LC_GroupNames::VISUAL_SNAP;
    inline constexpr auto ICON = ":/icons/snap_visual.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Snap Visual", NAME), ICON, actions::tr("Enables visual snap guides and dynamic alignment rays."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationSnapVisualAngleSnap {
    inline constexpr auto NAME = "SnapVisualAngleSnap";
    inline constexpr auto GROUP = LC_GroupNames::VISUAL_SNAP;
    inline constexpr auto ICON = ":/icons/snap_visual_angle_snap.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Show Angle Rays", NAME), ICON, actions::tr("Displays angle snap ray guides from snapped vertices."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // a visual snap guide option lives in the program settings, not in a drawing: the
        // entry shows the stored value and follows every later change of the option
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            const auto sync = [action]() {
                action->setChecked(CFG_VisualSnap::o_VSAngleSnapStepRaysVertexes.get());
            };
            sync();
            QObject::connect(RS_SETTINGS, &RS_Settings::optionsChanged, action, sync);
        });
        return d;
    }
}

namespace ActionApplicationSnapVisualAutoAddSnap {
    inline constexpr auto NAME = "SnapVisualAutoAddSnap";
    inline constexpr auto GROUP = LC_GroupNames::VISUAL_SNAP;
    inline constexpr auto ICON = ":/icons/snap_visual_add_snaps_auto.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Add Snap Points", NAME), ICON, actions::tr("Automatically adds snap points as references."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // a visual snap guide option lives in the program settings, not in a drawing: the
        // entry shows the stored value and follows every later change of the option
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            const auto sync = [action]() {
                action->setChecked(CFG_VisualSnap::o_VSSnapAutoAddSnapPoint.get());
            };
            sync();
            QObject::connect(RS_SETTINGS, &RS_Settings::optionsChanged, action, sync);
        });
        return d;
    }
}

namespace ActionApplicationSnapVisualAutoAddSnapLast {
    inline constexpr auto NAME = "SnapVisualAutoAddSnapLast";
    inline constexpr auto GROUP = LC_GroupNames::VISUAL_SNAP;
    inline constexpr auto ICON = ":/icons/snap_visual_add_snaps_last.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Add Last Snap Only", NAME), ICON, actions::tr("Limits visual guide points to the most recently snapped vertex."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // a visual snap guide option lives in the program settings, not in a drawing: the
        // entry shows the stored value and follows every later change of the option
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            const auto sync = [action]() {
                action->setChecked(CFG_VisualSnap::o_VSSnapAutoAddLastSnapPointOnly.get());
            };
            sync();
            QObject::connect(RS_SETTINGS, &RS_Settings::optionsChanged, action, sync);
        });
        // adding only the last point makes no sense while points are not added at all
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>& actions) {
            const auto addAutoSnap = actions.value("SnapVisualAutoAddSnap");
            if (addAutoSnap == nullptr) {
                return;
            }
            action->setEnabled(addAutoSnap->isChecked());
            QObject::connect(addAutoSnap, &QAction::toggled, action, &QAction::setEnabled);
        });
        return d;
    }
}

namespace ActionApplicationSnapVisualDistanceTan {
    inline constexpr auto NAME = "SnapVisualDistanceTan";
    inline constexpr auto GROUP = LC_GroupNames::VISUAL_SNAP;
    inline constexpr auto ICON = ":/icons/snap_visual_dynamic_distance_tangent.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Show Distance Tangentials", NAME), ICON, actions::tr("Displays tangent guide circles from snapped vertices."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // a visual snap guide option lives in the program settings, not in a drawing: the
        // entry shows the stored value and follows every later change of the option
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            const auto sync = [action]() {
                action->setChecked(CFG_VisualSnap::o_VSVertexVertexDistanceTangents.get());
            };
            sync();
            QObject::connect(RS_SETTINGS, &RS_Settings::optionsChanged, action, sync);
        });
        return d;
    }
}

namespace ActionApplicationSnapVisualDynDistance {
    inline constexpr auto NAME = "SnapVisualDynDistance";
    inline constexpr auto GROUP = LC_GroupNames::VISUAL_SNAP;
    inline constexpr auto ICON = ":/icons/snap_visual_dynamic_distance.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Show Dynamic Distance Circles", NAME), ICON, actions::tr("Displays dynamic distance circle guides from snapped vertices."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // a visual snap guide option lives in the program settings, not in a drawing: the
        // entry shows the stored value and follows every later change of the option
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            const auto sync = [action]() {
                action->setChecked(CFG_VisualSnap::o_VSVertexVertexDistanceCircles.get());
            };
            sync();
            QObject::connect(RS_SETTINGS, &RS_Settings::optionsChanged, action, sync);
        });
        return d;
    }
}

namespace ActionApplicationSnapVisualLock {
    inline constexpr auto NAME = "SnapVisualLock";
    inline constexpr auto GROUP = LC_GroupNames::VISUAL_SNAP;
    inline constexpr auto ICON = ":/icons/snap_visual_lock.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Toggle Snap Visual Lock", NAME), ICON, actions::tr("Locks visual snap reference lines and points."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // the lock flips a mode of the running tool, and the icon of the visual snap entry
        // shows its state; the action is the connection context, so it ends with the action
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>& actions) {
            const auto actionSnapVisual = actions.value("SnapVisual");
            QObject::connect(action, &QAction::toggled, action, [w, actionSnapVisual](const bool locked) {
                // the running tool applies the lock to its snap guides; without a window there is none
                if (w != nullptr) {
                    LC_ActionContext* ctx = w->getActionContext();
                    if (ctx != nullptr) {
                        const auto currentAction = ctx->getCurrentAction();
                        if (currentAction != nullptr) {
                            currentAction->lockVisualSnap(locked);
                        }
                    }
                }
                if (actionSnapVisual != nullptr) {
                    // the bar shows the lock state through the icon of the visual snap entry
                    actionSnapVisual->setIcon(QIcon(locked ? ":/icons/snap_visual_lock.lci" : ":/icons/snap_visual.lci"));
                }
            });
        });
        return d;
    }
}

namespace ActionApplicationSnapVisualRelAngleSnap {
    inline constexpr auto NAME = "SnapVisualRelAngleSnap";
    inline constexpr auto GROUP = LC_GroupNames::VISUAL_SNAP;
    inline constexpr auto ICON = ":/icons/snap_visual_rel_angle_snap.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Show Angle Relative Rays", NAME), ICON, actions::tr("Displays relative angle rays aligned with existing segments."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // a visual snap guide option lives in the program settings, not in a drawing: the
        // entry shows the stored value and follows every later change of the option
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            const auto sync = [action]() {
                action->setChecked(CFG_VisualSnap::o_VSAngleSnapStepRaysRelative.get());
            };
            sync();
            QObject::connect(RS_SETTINGS, &RS_Settings::optionsChanged, action, sync);
        });
        return d;
    }
}

namespace ActionApplicationSnapVisualShowFarGuides {
    inline constexpr auto NAME = "SnapVisualShowFarGuides";
    inline constexpr auto GROUP = LC_GroupNames::VISUAL_SNAP;
    inline constexpr auto ICON = ":/icons/snap_visual_show_far_guides.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Show Far Guides", NAME), ICON, actions::tr("Displays extended visual projection lines across the viewport."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);

        // a visual snap guide option lives in the program settings, not in a drawing: the
        // entry shows the stored value and follows every later change of the option
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            const auto sync = [action]() {
                action->setChecked(CFG_VisualSnap::o_VSShowNotSnappableGuides.get());
            };
            sync();
            QObject::connect(RS_SETTINGS, &RS_Settings::optionsChanged, action, sync);
        });
        return d;
    }
}


#endif
