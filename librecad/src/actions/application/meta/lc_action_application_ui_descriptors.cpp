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

#include "lc_action_application_ui_descriptors.h"

#include <QAction>
#include <QKeySequence>

#include "lc_action.h"
#include "lc_action_application_row_descriptor.h"
#include "lc_action_factory.h"
#include "lc_group_names.h"
#include "qc_applicationwindow.h"

namespace {
    // Menu, sub-menu and widget tokens stand for controls the navigation layout builds,
    // not for shortcuts of their own, and none of them is affected by a print preview.
    constexpr LC_ActionCapabilities UiToken = ActionShortcutNonEditable | ActionAvailableInPrintPreview | ActionNotVisibleInHelp;
    // Plain entries of the window stay enabled while a print preview is open: the preview
    // lives in the same window and the entries around it keep working.
    constexpr LC_ActionCapabilities Always = ActionAvailableInPrintPreview;
    // Tool entries keep a pressed state while the tool they start is the current one.
    constexpr LC_ActionCapabilities Checkable = ActionCheckable | ActionAvailableInPrintPreview;

    LC_ActionApplicationRowDescriptor* tokenDescriptor(const char* group, const char* id, const QString& text, const char* icon,
                                                const QString& description) {
        return new LC_ActionApplicationRowDescriptor(group, id, text, icon, description, UiToken);
    }

    LC_ActionApplicationRowDescriptor* pairRow(const char* group, const char* id, const QString& text, const char* icon,
                                               const QString& description, const LC_ActionCapabilities capabilities = Always) {
        return new LC_ActionApplicationRowDescriptor(group, id, text, icon, description, capabilities);
    }

    /*
     * The built-in shortcuts of the drawing area are handled by the view, not by these
     * actions: the entries exist as the data model that the shortcut editor lists and the
     * cheat sheet prints. They carry the key sequence as data, stay disabled and can never
     * be configured or invoked.
     */
    LC_ActionDescriptor* systemShortcut(const char* id, const QString& title, const QKeySequence& shortcut,
                                           const QString& customShortcutText, const QString& description) {
        auto* descriptor = pairRow(LC_GroupNames::BUILTIN_SYSTEM, id, title, "", description, Always | ActionNotVisibleInHelp);
        descriptor->actionSetup([shortcut, customShortcutText](QC_ApplicationWindow*, QAction* action,
                                                               const QMap<QString, QAction*>&) {
            action->setProperty(LC_ActionKeys::PROP_READ_ONLY_SHORTCUT, true);
            action->setProperty(LC_ActionKeys::PROP_DATA_ONLY_ACTION, true);
            action->setEnabled(false);
            if (!customShortcutText.isEmpty()) {
                action->setProperty(LC_ActionKeys::PROP_CUSTOM_SHORTCUT_TEXT, customShortcutText);
            }
            if (!shortcut.isEmpty()) {
                action->setShortcut(shortcut);
            }
        });
        return descriptor;
    }
}

QList<LC_ActionDescriptor*> LC_ApplicationUiDescriptors::buildFileDescriptors() {
    QList<LC_ActionDescriptor*> descriptors = {
        tokenDescriptor(LC_GroupNames::FILES, LC_ActionNames::MenuRecentFiles, tr("Recent Files (Sub-Menu)"), ":/icons/fileopen.lci",
                        tr("List of recently opened drawing files."))
    
    };
    return descriptors;
}

QList<LC_ActionDescriptor*> LC_ApplicationUiDescriptors::buildViewDescriptors() {
    QList<LC_ActionDescriptor*> descriptors = {
        tokenDescriptor(LC_GroupNames::VIEW, LC_ActionNames::MenuRecentActions, tr("Recent Actions (Sub-Menu)"), ":/icons/zoom_in.lci",
                        QString())
    };
    return descriptors;
}

QList<LC_ActionDescriptor*> LC_ApplicationUiDescriptors::buildNamedViewDescriptors() {
    QList<LC_ActionDescriptor*> descriptors = {
        tokenDescriptor(LC_GroupNames::NAMED_VIEWS, LC_ActionNames::WidgetNamedViewsSelector, tr("Named Views Selector (Widget)"),
                        ":/icons/nview_visible.lci", tr("Named views selector dropdown widget.")),
        tokenDescriptor(LC_GroupNames::NAMED_VIEWS, LC_ActionNames::MenuNamedViewsList, tr("Saved Views (Sub-Menu)"),
                        ":/icons/visible_all.lci", tr("List of saved viewport views."))
    };
    return descriptors;
}

QList<LC_ActionDescriptor*> LC_ApplicationUiDescriptors::buildWorkspaceDescriptors() {
    QList<LC_ActionDescriptor*> descriptors = {
        tokenDescriptor(LC_GroupNames::WORKSPACES, LC_ActionNames::WidgetWorkspaceSelector, tr("Workspace Selector (Widget)"),
                        ":/icons/workspace.lci", tr("Workspace selector dropdown widget.")),
        tokenDescriptor(LC_GroupNames::WORKSPACES, LC_ActionNames::MenuWorkspacesList, tr("Saved Workspaces (Sub-Menu)"),
                        ":/icons/workspace.lci", tr("List of saved workspace navigation layouts.")),
        tokenDescriptor(LC_GroupNames::WORKSPACES, LC_ActionNames::MenuDrawings, tr("Drawings & Windows (Sub-Menu)"),
                        ":/icons/workspace.lci", tr("List of currently opened drawing windows.")),
        tokenDescriptor(LC_GroupNames::WORKSPACES, LC_ActionNames::MenuDockWidgets, tr("Tool Windows (Sub-Menu)"),
                        ":/icons/dockwidgets_left.lci", tr("Sub-menu to toggle individual dock widgets.")),
        tokenDescriptor(LC_GroupNames::WORKSPACES, LC_ActionNames::MenuCadDockWidgets, tr("CAD Tool Windows (Sub-Menu)"),
                        ":/icons/dockwidgets_left.lci", tr("Sub-menu to toggle CAD tool dock widgets.")),
        tokenDescriptor(LC_GroupNames::WORKSPACES, LC_ActionNames::MenuToolbars, tr("Toolbars (Sub-Menu)"), ":/icons/create_toolbar.lci",
                        tr("Sub-menu to toggle application toolbars.")),
        tokenDescriptor(LC_GroupNames::WORKSPACES, LC_ActionNames::MenuCadToolbars, tr("CAD Toolbars (Sub-Menu)"),
                        ":/icons/create_toolbar.lci", tr("Sub-menu to toggle CAD toolbars."))
    };
    return descriptors;
}

QList<LC_ActionDescriptor*> LC_ApplicationUiDescriptors::buildUcsDescriptors() {
    QList<LC_ActionDescriptor*> descriptors =
        // the UCS selector and its list were created in the checkable part of the old factory
        // table, so they keep the checkable state they had there
        {
            pairRow(LC_GroupNames::UCS, LC_ActionNames::WidgetUCSSelector, tr("UCS Selector (Widget)"), ":/icons/ucs_set_wcs.lci",
                    tr("User coordinate system selector dropdown widget."), Checkable | ActionShortcutNonEditable | ActionNotVisibleInHelp),
            pairRow(LC_GroupNames::UCS, LC_ActionNames::MenuUCSList, tr("User Coordinate Systems (Sub-Menu)"), ":/icons/ucs_ucs.lci",
                    tr("List of saved user coordinate systems."), Checkable | ActionShortcutNonEditable | ActionNotVisibleInHelp)
        };
    return descriptors;
}

QList<LC_ActionDescriptor*> LC_ApplicationUiDescriptors::buildBlockDescriptors() {
    QList<LC_ActionDescriptor*> descriptors = 
    {
        tokenDescriptor(LC_GroupNames::BLOCK, LC_ActionNames::ActionEditBlock,
                               tr("Edit Block (Context Action)"), ":/icons/properties.lci",
                               tr("Opens selected block in the block editor window."))
    };
    return descriptors;
}

QList<LC_ActionDescriptor*> LC_ApplicationUiDescriptors::buildEntityLayerDescriptors() {
    QList<LC_ActionDescriptor*> descriptors = {
        // the context entry was created in the checkable part of the old factory table
        pairRow(LC_GroupNames::ENTITY_LAYER, LC_ActionNames::ActionEntityLayerActivate,
                               tr("Activate Entity's Layer (Context Action)"), ":/icons/select_entity.lci",
                               tr("Activates the layer of the currently clicked or selected entity."),
                               Checkable | ActionShortcutNonEditable | ActionNotVisibleInHelp)
    };
    return descriptors;
}

QList<LC_ActionDescriptor*> LC_ApplicationUiDescriptors::buildPenDescriptors() {
    QList<LC_ActionDescriptor*> descriptors = {
        // the pen controls token was created in the checkable part of the old factory table
        pairRow(LC_GroupNames::PEN, LC_ActionNames::WidgetPenControls,
                               tr("Pen Controls Bar (Widget)"), ":/icons/pen_apply.lci", QString(),
                               Checkable | ActionShortcutNonEditable | ActionNotVisibleInHelp)
    };
    return descriptors;
}

QList<LC_ActionDescriptor*> LC_ApplicationUiDescriptors::buildSnapDescriptors() {
    QList<LC_ActionDescriptor*> descriptors =
    {
        // the snap controls widget was created in the checkable part of the old factory table; it
        // has no action document of its own, so it stays with the token rows of the window while
        // the magnetic snap entries themselves are generated from their documents
        pairRow(LC_GroupNames::SNAP, LC_ActionNames::WidgetSnapControls,
                               tr("Snap Controls Bar (Widget)"), ":/icons/snap_intersection.lci",
                               tr("Toolbar widget for configuring magnetic entity snaps."),
                               Checkable | ActionShortcutNonEditable | ActionNotVisibleInHelp)
    };
    return descriptors;
}

QList<LC_ActionDescriptor*> LC_ApplicationUiDescriptors::buildSystemShortcutDescriptors() {
    QList<LC_ActionDescriptor*> descriptors = {
        // --- Viewport navigation ---
        systemShortcut("SysNavZoomIn", tr("Zoom In"), QKeySequence(Qt::Key_Plus), QString(), tr("Zooms into the active drawing view.")),
        systemShortcut("SysNavZoomOut", tr("Zoom Out"), QKeySequence(Qt::Key_Minus), QString(),
                       tr("Zooms out of the active drawing view.")),
        systemShortcut("SysNavPanScroll", tr("Pan / Scroll Viewport"), QKeySequence(), tr("Arrow Keys"),
                       tr("Scrolls the drawing view in 4 cardinal directions.")),
        systemShortcut("SysNavNudgeSubGrid", tr("Move Selection (Sub-Grid)"), QKeySequence(Qt::ControlModifier | Qt::Key_Up),
                       tr("Ctrl+Arrow"), tr("Moves selected entities by one sub-grid increment.")),
        systemShortcut("SysNavNudgeGrid", tr("Move Selection (Grid)"), QKeySequence(Qt::ShiftModifier | Qt::Key_Up), tr("Shift+Arrow"),
                       tr("Moves selected entities by one grid increment.")),
        systemShortcut("SysNavNudgeMetaGrid", tr("Move Selection (Meta-Grid)"),
                       QKeySequence(Qt::ControlModifier | Qt::ShiftModifier | Qt::Key_Up), tr("Ctrl+Shift+Arrow"),
                       tr("Moves selected entities by one meta-grid increment.")),

        // --- Action state and drafting control ---
        systemShortcut("SysActionCancel", tr("Cancel Action / Deselect"), QKeySequence(Qt::Key_Escape), QString(),
                       tr("Terminates the active command or clears entity selection.")),
        systemShortcut("SysActionStepBack", tr("Step Back in Visual Snap"), QKeySequence(Qt::ShiftModifier | Qt::Key_Escape), QString(),
                       tr("Removes the last added visual snap point reference.")),
        systemShortcut("SysActionAccept", tr("Accept Action Step / Enter"), QKeySequence(Qt::Key_Return), QString(),
                       tr("Confirms the current drafting step or repeats the last command.")),
        systemShortcut("SysActionVisualSnap", tr("Visual Snap Guides"), QKeySequence(Qt::Key_Tab), QString(),
                       tr("Creates visual snap guides for current point.")),
        systemShortcut("SysActionModifierShift", tr("Action Modifier"), QKeySequence(Qt::Key_Shift), QString(),
                       tr("Current Action context-aware modifier (angle snap, alt mode etc.).")),
        systemShortcut("SysActionModifierCTRL", tr("Action Modifier"), QKeySequence(Qt::Key_Control), QString(),
                       tr("Current Action context-aware modifier (various modes).")),
        systemShortcut("SysActionSelectionEnd", tr("Finish Selection"), QKeySequence(Qt::Key_Return), QString(),
                       tr("Ends entities selection step in selection-aware actions.")),
        systemShortcut("SysActionSelectionEnd1", tr("Finish Selection"), QKeySequence(), tr("CTRL+Left Click"),
                       tr("Ends entities selection step in selection-aware actions.")),
        // --- Command line navigation ---
        systemShortcut("SysCmdComplete", tr("Command Auto-Complete"), QKeySequence(Qt::Key_Tab), QString(),
                       tr("Cycles through available command completions in the command line.")),
        systemShortcut("SysCmdHistoryUp", tr("Command History Previous"), QKeySequence(Qt::Key_Up), QString(),
                       tr("Recalls previously executed commands in the command line.")),
        systemShortcut("SysCmdHistoryDown", tr("Command History Next"), QKeySequence(Qt::Key_Down), QString(),
                       tr("Recalls next commands in the command line history.")),
        systemShortcut("SysCmdRelativeRay", tr("Directional Relative Ray"), QKeySequence(Qt::ControlModifier | Qt::Key_Up),
                       tr("Ctrl+Arrow"), tr("Inserts directional polar distance into command line (@dist,0, etc.).")),

        // --- Mouse gestures ---
        systemShortcut("SysMousePan", tr("Canvas Pan"), QKeySequence(), tr("Middle Mouse Drag"), tr("Pans the drawing viewport smoothly.")),
        systemShortcut("SysMouseContextMenu", tr("Context Menu / Step Back"), QKeySequence(), tr("Right Click"),
                       tr("Opens the contextual menu or steps back one step in an active tool.")),
        systemShortcut("SysMouseEditProperties", tr("Edit Entity Properties"), QKeySequence(), tr("Double Click"),
                       tr("Opens properties or block editor for the double-clicked entity.")),
        systemShortcut("SysMouseToggleFreeSnap", tr("Quick Free Snap"), QKeySequence(), tr("Space (without focus)"),
                       tr("Toggles free snap mode without moving focus to the command line.")),
        systemShortcut("SysMouseToolWindowClose", tr("Close Tool Window"), QKeySequence(), tr("Middle Mouse Click"),
                       tr("Closes docked tool window if click is on the tab."))
    };
    return descriptors;
}
