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

// This file was first published at: github.com/r-a-v-a-s/LibreCAD.git

// lc_actionfactory is a rewrite of qg_actionfactory; some copied content remains.
// qg_actionfactory contributors:
// Andrew Mustun, Claude Sylvain, R. van Twisk, Dongxu Li, Rallaz, Armin Stebich, ravas, korhadris

#include "lc_action_factory.h"

#include <QAction>
#include <QKeySequence>

#include "lc_action.h"
#include "lc_action_descriptor_registry.h"
#include "lc_action_group.h"
#include "lc_action_group_manager.h"
#include "lc_group_names.h"
#include "lc_settings_drafting_keyboard.h"
#include "lc_shortcuts_manager.h"
#include "lc_shortcut_info.h"
#include "qc_applicationwindow.h"
#include "qg_actionhandler.h"

LC_ActionFactory::LC_ActionFactory(QC_ApplicationWindow* parent, QG_ActionHandler* actionHandler, LC_ActionDescriptorRegistryBase* registry)
    : LC_ActionFactoryBase(parent, actionHandler, registry){
}

void LC_ActionFactory::initActions(LC_ActionGroupManager* agm, const bool useTheme) {
   initActionGroupManager(agm);
   fillActionContainer(agm, useTheme);
}

void LC_ActionFactory::initActionGroupManager(LC_ActionGroupManager* agm) {
    // NOTE: the order is important now!
    using namespace LC_GroupNames;
    createActionGroups(m_actionDescriptorRegistry->leafGroups(), agm);

    const auto fileGroup = agm->getGroupByName(FILES);
    const auto optionsGroup = agm->getGroupByName(OPTIONS);

    for (const auto& actionGroup : agm->findChildren<LC_ActionGroup*>()) {
        actionGroup->setExclusive(false);
        if (fileGroup != actionGroup && optionsGroup != actionGroup) {
            connect(m_appWin, &QC_ApplicationWindow::windowsChanged, actionGroup, &LC_ActionGroup::setEnabled);
        }
    }
    /*auto toolGroups = agm->toolGroups();
    for (auto actionGroup : toolGroups) {
        connect(actionGroup, &LC_ActionGroup::triggered, m_appWin, &QC_ApplicationWindow::relayAction);
    }*/
}

void LC_ActionFactory::updateActionByCapabilities(QAction* action, LC_ActionDescriptor& desc) {
    auto actionCapabilities = desc.capabilities();
    action->setCheckable(actionCapabilities.testFlag(ActionCheckable));

    if (actionCapabilities.testFlag(ActionShortcutNonEditable)) {
        action->setProperty(LC_ShortcutInfo::PROPERTY_ACTION_SHORTCUT_CONFIGURABLE, false);
    }
    if (actionCapabilities.testFlag(ActionProhibitedInMainMenu)) {
        LC_ActionKeys::setProhibitedForMainMenu(action);
    }
    if (actionCapabilities.testFlag(ActionProhibitedInContextMenu)) {
        LC_ActionKeys::setProhibitedForContextMenu(action);
    }

    if (actionCapabilities.testFlag(ActionProhibitedInToolbar)) {
        LC_ActionKeys::setProhibitedForToolbar(action);
    }

    if (actionCapabilities.testFlag(ActionExcludedFromRecentMenu)) {
        action->setProperty(LC_ActionNames::PropertyExcludeFromRecent, true);
    }

    // Print-preview availability is opt-in: every descriptor-backed action that does not
    // request it stays enabled for normal work and is disabled while a print preview is open.
    if (!actionCapabilities.testFlag(ActionAvailableInPrintPreview) && m_appWin != nullptr) {
        m_appWin->m_actionsToDisableInPrintPreviewList.append(action);
    }
}

void LC_ActionFactory::registerToolActionDescriptors(LC_ActionGroupManager* agm, QMap<QString, QAction*>& actionsMap) {
    m_actionDescriptorRegistry->forEachToolDescriptor([agm, &actionsMap, this](LC_ToolActionDescriptor& desc) {
         QString groupName = desc.getGroup();
         auto parentGroup = agm->getGroupByName(groupName);
         QAction* action = justCreateAction(actionsMap, desc.id(), desc.getDisplayName(), desc.getIcon(), parentGroup, desc.getDescription());
         QG_ActionHandler* capturedHandler = m_actionHandler;
         auto actionType = desc.actionType();
         connect(action, &QAction::triggered, capturedHandler, [ capturedHandler, actionType](bool) {
               capturedHandler->setCurrentAction(actionType);
           });
         LC_ActionGroupManager::associateQActionWithActionType(action, actionType);

         updateActionByCapabilities(action, desc);
         applyActionSetup(desc, action, actionsMap);
    });
}

void LC_ActionFactory::registerApplicationActionDescriptors(LC_ActionGroupManager* agm, QMap<QString, QAction*>& actionsMap) {
    m_actionDescriptorRegistry->forEachApplicationActionDescriptor([agm, &actionsMap, this](LC_ApplicationActionDescriptor& desc) {
        const QString groupName = desc.getGroup();
        auto parentGroup = agm->getGroupByName(groupName);
        QAction* action = justCreateAction(actionsMap, desc.id(), desc.getDisplayName(), desc.getIcon(), parentGroup, desc.getDescription());
        updateActionByCapabilities(action, desc);

        // the capability picks the signal: an entry that keeps a state listens to toggled,
        // every other entry to triggered
        const bool toggled = desc.capabilities().testFlag(ActionToggled);

        if (const auto& handler = desc.applicationHandler(); handler != nullptr) {
            if (m_appWin == nullptr) {
                return;
            }
            // the connection ends with the window, which is what the handler needs to reach
            const auto invoke = [handler, w = m_appWin](bool checked) {
                handler(w, checked);
            };
            if (toggled) {
                connect(action, &QAction::toggled, m_appWin, invoke);
            }
            else {
                connect(action, &QAction::triggered, m_appWin, invoke);
            }
        }
        else if (const auto& handler = desc.standaloneHandler(); handler != nullptr) {
            // no window is involved, so the action itself is the context object
            const auto invoke = [handler](bool checked) {
                handler(checked);
            };
            if (toggled) {
                connect(action, &QAction::toggled, invoke);
            }
            else {
                connect(action, &QAction::triggered, invoke);
            }
        }

        // capabilities and handler are in place; whatever the entry still needs - a state
        // it mirrors, a sibling it drives, a property - is the descriptor's setup hook
        applyActionSetup(desc, action, actionsMap);
    });
}
void LC_ActionFactory::applyActionSetup(const LC_ActionDescriptor& desc, QAction* action,
                                        const QMap<QString, QAction*>& actions) const {
    const auto& setup = desc.actionSetup();
    if (setup) {
        setup(m_appWin, action, actions);
    }
}

void LC_ActionFactory::fillActionContainer(LC_ActionGroupManager* agm, const bool useTheme){
    m_usingTheme = useTheme;
    QMap<QString, QAction*>& actionMap = agm->getActionsMap();
    /*
     * Every main-window action comes from its descriptor now: the tool descriptors create
     * the drawing tools, the application descriptors create the window entries, and both
     * carry their own label, icon, description, capabilities and wiring. No table of
     * names is left to walk - a new entry is added where descriptors are registered.
     */
    registerToolActionDescriptors(agm, actionMap);
    registerApplicationActionDescriptors(agm, actionMap);
}

void LC_ActionFactory::setupDefaultShortcutsAndCompleteInit(LC_ActionGroupManager* agm) {
    QMap<QString, QAction*>& actionMap = agm->getActionsMap();
    setDefaultShortcuts(actionMap, agm);

    // Every capability (non-editable shortcuts, exclusions, menu and toolbar restrictions,
    // print-preview availability) and every setting or signal the entry follows arrives on
    // the descriptor and is applied when the QAction is created, so nothing is marked here
    // by name any more.
    agm->completeInit();

    fillActionLists(actionMap);
    addActionsToMainWindow(actionMap);
}

void LC_ActionFactory::setDefaultShortcuts(QMap<QString, QAction*>& map, [[maybe_unused]] const LC_ActionGroupManager* agm) {
    QList<QKeySequence> commandLineShortcuts;
    commandLineShortcuts << QKeySequence(Qt::CTRL | Qt::Key_M) << QKeySequence(Qt::Key_Colon);
    if (CFG_DraftingKeyboard::o_ToggleFreeSnapOnSpace) {
        commandLineShortcuts << QKeySequence(Qt::Key_Space);
    }

    std::vector<LC_ShortcutInfo> shortcutsList = {
        {"ModifyRevertDirection", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R)},
        {"ModifyDuplicate",QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_D)},
        {"OrderBottom", QKeySequence(Qt::Key_End)},
        {"OrderLower", QKeySequence(Qt::Key_PageDown)},
        {"OrderRaise", QKeySequence(Qt::Key_PageUp)},
        {"OrderTop", QKeySequence(Qt::Key_Home)},
        {"SelectAll", QKeySequence::SelectAll},
        // RVT April 29, 2011 - Added esc key to de-select all entities
        {"DeselectAll", QKeySequence(Qt::CTRL | Qt::Key_K)},
        {"EditUndo", QKeySequence::Undo},
        {"EditRedo", QKeySequence::Redo},
        {"EditCut", QKeySequence::Cut},
        {"EditCutQuick", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_X)},
        {"EditCopy", QKeySequence::Copy},
        {"EditCopyQuick", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C)},
        {"EditPaste", QKeySequence::Paste},
        {"EditPasteTransform", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V)},
        {"ZoomIn", QKeySequence::ZoomIn},
        {"ZoomOut", QKeySequence::ZoomOut},
        {"ZoomAuto", QKeySequence(Qt::CTRL | Qt::Key_F)},
        {"ZoomRedraw", QKeySequence::Refresh},
        {"OptionsDrawing", QKeySequence::Preferences},
        {"ReloadStyleSheet", QKeySequence("Ctrl+T")},
        {"FileClose", QKeySequence::Close},
        {"FileCloseAll", QKeySequence("Shift+" + QKeySequence(QKeySequence::Close).toString())},
        {"ViewGrid", QKeySequence(Qt::CTRL | Qt::Key_G)},
        // todo - it's better to replace to something different.... ctrl+d is rather for duplicate
        {"ViewDraft", QKeySequence(Qt::CTRL | Qt::Key_D)},
        {"ViewStatusBar", QKeySequence(Qt::CTRL | Qt::Key_I)},
        {"ModifyDeleteQuick",QKeySequence::Delete  /*QList<QKeySequence>() << QKeySequence::Delete << QKeySequence(Qt::Key_Backspace)*/},
        {"FileNew", QKeySequence::New},
        {"FileOpen", QKeySequence::Open},
        {"FileSave", QKeySequence::Save},
        {"FileSaveAs", QKeySequence::SaveAs},
        {"FilePrint", QKeySequence::Print},
        {"FileQuit", QKeySequence::Quit},
        // {"FocusCommand", QKeySequence(Qt::CTRL | Qt::Key_M)},
        // commandLineShortcuts}, // fixme - restore shortcuts for focus command line!!!
#if defined(Q_OS_LINUX)
           {"Fullscreen", QKeySequence("F11")},
#else
        {"Fullscreen", QKeySequence::FullScreen},
        {"ExclusiveSnapMode", QKeySequence(Qt::ALT | Qt::Key_X)},
#endif
        {"MainMenu", QKeySequence("F10")},
        {"RelativeInputLength", QKeySequence(Qt::SHIFT | Qt::Key_D)},
        {"RelativeInputAngle", QKeySequence(Qt::SHIFT | Qt::Key_A)},
        {"RelativeInputDX", QKeySequence(Qt::SHIFT | Qt::Key_X)},
        {"RelativeInputDY", QKeySequence(Qt::SHIFT | Qt::Key_Z)},
        {"RelativeAddLine", QKeySequence(Qt::SHIFT | Qt::Key_L)},
        {"RelativeAddCircle", QKeySequence(Qt::SHIFT | Qt::Key_C)},
        {"RelativeAddPoint", QKeySequence(Qt::SHIFT | Qt::Key_P)},
        {"RestrictOrthogonal", QKeySequence(Qt::Key_F8)}, // Issue #2526: default shortcut for snapping: restriction orthogonal
        {LC_ActionNames::ToggleHelpBrowser, QKeySequence(Qt::CTRL | Qt::Key_0)},
        {LC_ActionNames::ToggleDockProperties, QKeySequence(Qt::CTRL | Qt::Key_1)}, // AutoCAD standard Ctrl+1
        {LC_ActionNames::ToggleDockLayerTree, QKeySequence(Qt::CTRL | Qt::Key_2)}, // AutoCAD standard Ctrl+1
        {LC_ActionNames::ToggleDockBlocks, QKeySequence(Qt::CTRL | Qt::Key_3)},
        {LC_ActionNames::ToggleDockNamedViews, QKeySequence(Qt::CTRL | Qt::Key_4)},
        {LC_ActionNames::ToggleDockUCS, QKeySequence(Qt::CTRL | Qt::Key_5)},
        {LC_ActionNames::ToggleDockLibrary, QKeySequence(Qt::CTRL | Qt::Key_6)},
        {LC_ActionNames::ToggleDockPenPalette, QKeySequence(Qt::CTRL | Qt::Key_7)},
        {LC_ActionNames::ToggleDockQuickInfo, QKeySequence(Qt::CTRL | Qt::Key_8)},
        {LC_ActionNames::ToggleDockCommandLine, QKeySequence(Qt::CTRL | Qt::Key_9)},  // AutoCAD standard Ctrl+9
        {"UIInspector", QKeySequence(Qt::SHIFT | Qt::Key_F1)},
    };


    QKeySequence shortcut = QKeySequence::SaveAs; //(Qt::CTRL + Qt::SHIFT + Qt::Key_S);
    // only define this shortcut for platforms not already using it for save as
    if (shortcut != QKeySequence::SaveAs){
        shortcutsList.emplace_back("FileSaveAll", shortcut);
    }

    LC_ShortcutsManager::assignShortcutsToActions(map, shortcutsList);
}

void LC_ActionFactory::fillActionLists([[maybe_unused]] const QMap<QString, QAction*>& map) {
    file_Actions = {"FileNew", "FileNewTemplate", "FileOpen", "FileSave", "FileSaveAs", "FileSaveAll"};

    shapeActions = {
        "DrawLineRectangle",
        "DrawLineRectangle1Point",
        "DrawLineRectangle2Points",
        "DrawLineRectangle3Points",
        "DrawLinePolygonCenCor",
        "DrawLinePolygonCenTan",
        "DrawLinePolygonCorCor",
        "DrawLinePolygonSideSide",
        "DrawStar"
    };

    lineActions = {
        "DrawLine",
        "DrawLineAngle",
        "DrawLineHorizontal",
        "DrawLineVertical",
        "DrawLineParallelThrough",
        "DrawLineParallel",
        "DrawLineBisector",
        "DrawLineTangent1",
        "DrawLineTangent2",
        "DrawLineOrthTan",
        "DrawLineOrthogonal",
        "DrawLineRelAngle",
        "DrawLineRel",
        "DrawLineRelX",
        "DrawLineRelY",
        "DrawLineAngleRel",
        "DrawLineOrthogonalRel",
        "DrawLineFromPointToLine",
        "DrawSliceDivideLine",
        "DrawSliceDivideCircle",
        "DrawCross",
        "DrawLineMiddle",
        "DrawLineRadiant"
    };

    pointActions = {
        "DrawPoint",
        "DrawLinePoints",
        "DrawPointsMiddle",
        "DrawPointLattice",
        "SelectPoints",
        "PasteToPoints"};

    circleActions = {
        "DrawCircle",
        "DrawCircle2P",
        "DrawCircle2PR",
        "DrawCircle3P",
        "DrawCircleCR",
        "DrawCircleTan2_1P",
        "DrawCircleTan1_2P",
        "DrawCircleTan2",
        "DrawCircleTan3",
        "DrawCircleInscribe",
        "DrawCircleParallel",
        "DrawCircleByArc"
    };

    curveActions = {
        "DrawArc",
        "DrawArcChord",
        "DrawArcAngleLen",
        "DrawArc3P",
        "DrawArc2PAngle",
        "DrawArc2PRadius",
        "DrawArc2PLength",
        "DrawArc2PHeight",
        "DrawArcTangential",
        "DrawEllipseArcAxis",
        "DrawEllipseArc1Point"
    };

    splineActions = {
        "DrawSpline",
        "DrawSplinePoints",
        "DrawSplineFromPolyline",
        "DrawSplinePointsAppend",
        "DrawSplinePointsAdd",
        "DrawSplinePointsRemove",
        "DrawSplinePointsDelTwo",
        "DrawSplineExplode",
        "DrawLineFree",
        "DrawParabola4Points",
        "DrawParabolaFD",
        "DrawHyperbolaFP"
    };

    ellipseActions = {
        "DrawEllipse1Point",
        "DrawEllipseAxis",
        "DrawEllipseFociPoint",
        "DrawEllipse4Points",
        "DrawEllipseCenter3Points",
        "DrawEllipseInscribe"
    };

    polylineActions = {
        "DrawPolyline",
        "PolylineAdd",
        "PolylineAppend",
        "PolylineDel",
        "PolylineDelBetween",
        "PolylineTrim",
        "PolylineEquidistant",
        "PolylineSegment",
        "PolylineArcToLines",
        "PolylineSegmentType"
    };

    textActions = {
        "DrawText", "DrawMText", "ModifyExplodeText"
    };

    selectActions = {
        "EditKillAllActions",
        "DeselectAll",
        "SelectAll",
        "SelectSingle",
        "SelectContour",
        "SelectWindow",
        "DeselectWindow",
        "SelectIntersected",
        "DeselectIntersected",
        "SelectLayer",
        "SelectPoints",
        "SelectInvert",
        "SelectQuick"
    };

    dimensionActions = {
        "DimAligned",
        "DimLinear",
        "DimLinearHor",
        "DimLinearVer",
        "DimBaseline",
        "DimContinue",
        "DimRadial",
        "DimDiametric",
        "DimAngular",
        "DimArc",
        "DimLeader",
        "DimOrdinate",
        "DimOrdinateForBase",
        "DimOrdinateReBase",
        "DimPickApply",
        "DimRegenerate",
        "DimStyles",
        "DimMeasuredValueCopy",
        "DimMeasuredValueCopyFormatted"
    };

    otherDrawingActions = {
        "DrawHatch",
        "DrawImage",
        "DrawBoundingBox"
    };

    modifyActions = {
        "ModifyMove",
        "ModifyCopy",
        "ModifyDuplicate",
        "ModifyAlign",
        "ModifyAlignOne",
        "ModifyAlignRef",
        "ModifyRotate",
        "ModifyScale",
        "ModifyMirror",
        "ModifyMoveRotate",
        "ModifyRotate2",
        "ModifyRevertDirection",
        "ModifyTrim",
        "ModifyTrim2",
        "ModifyTrimAmount",
        "ModifyLineJoin",
        "ModifyCut",
        "ModifyBreakDivide",
        "ModifyLineGap",
        "ModifyOffset",
        "ModifyBevel",
        "ModifyRound",
        "ModifyStretch",
        "ModifyEntity",
        "ModifyAttributes",
        "ModifyExplodeText",
        "BlocksExplode",
        "ModifyDelete"
    };

    orderActions = {
        "OrderTop",
        "OrderBottom",
        "OrderRaise",
        "OrderLower"};

    infoActions = {
        "InfoPoint",
        "InfoDist",
        "InfoDist2",
        "InfoDist3",
        "InfoAngle",
        "InfoAngle3Points",
        "InfoTotalLength",
        "InfoArea",
        "EntityInfo"
    };

    layerActions = {
        "LayersDefreezeAll",
        "LayersFreezeAll",
        "LayersUnlockAll",
        "LayersLockAll",
        "LayersAdd",
        "LayersRemove",
        "LayersEdit",
        "LayersToggleLock",
        "LayersToggleView",
        "LayersTogglePrint",
        "LayersToggleConstruction",
        "LayersExportSelected",
        "LayersExportVisible"
    };

    blockActions = {
        "BlocksDefreezeAll",
        "BlocksFreezeAll",
        "BlocksToggleView",
        "BlocksAdd",
        "BlocksRemove",
        "BlocksAttributes",
        "BlocksInsert",
        "BlocksEdit",
        "BlocksSave",
        "BlocksCreate",
        "BlocksExplode"
    };

    penActions = {
        "PenSyncFromLayer",
        "PenPick",
        "PenPickResolved",
        "PenApply",
        "PenCopy"};

    entityLayerActions = {
        "EntityLayerView",
        "EntityLayerHideOthers",
        "EntityLayerLock",
        "EntityLayerConstruction",
        "EntityLayerPrint",
        "LayersDefreezeAll"
    };
}
