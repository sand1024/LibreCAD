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
#include "lc_action_application_dimension_descriptor.h"
#include "lc_action_application_edit_descriptor.h"
#include "lc_action_application_file_descriptor.h"
#include "lc_action_application_help_descriptor.h"
#include "lc_action_application_options_descriptor.h"
#include "lc_action_application_relative_input_descriptor.h"
#include "lc_action_application_restriction_descriptor.h"
#include "lc_action_application_snap_extras_descriptor.h"
#include "lc_action_application_view_descriptor.h"
#include "lc_action_block_insert_descriptor.h"
#include "lc_action_blocks_add_descriptor.h"
#include "lc_action_blocks_attributes_descriptor.h"
#include "lc_action_blocks_create_descriptor.h"
#include "lc_action_blocks_edit_descriptor.h"
#include "lc_action_blocks_explode_descriptor.h"
#include "lc_action_blocks_freeze_all_descriptor.h"
#include "lc_action_blocks_remove_descriptor.h"
#include "lc_action_blocks_save_descriptor.h"
#include "lc_action_blocks_toggle_view_descriptor.h"
#include "lc_action_descriptor_registry.h"
#include "lc_action_dim_aligned_descriptor.h"
#include "lc_action_dim_angular_descriptor.h"
#include "lc_action_dim_arc_descriptor.h"
#include "lc_action_dim_diametric_descriptor.h"
#include "lc_action_dim_leader_descriptor.h"
#include "lc_action_dim_linear_descriptor.h"
#include "lc_action_dim_ordinate_descriptor.h"
#include "lc_action_dim_ordinate_rebase_descriptor.h"
#include "lc_action_dim_radial_descriptor.h"
#include "lc_action_dim_style_apply_descriptor.h"
#include "lc_action_draw_arc2_points_angle_descriptor.h"
#include "lc_action_draw_arc2_points_height_descriptor.h"
#include "lc_action_draw_arc2_points_length_descriptor.h"
#include "lc_action_draw_arc2_points_radius_descriptor.h"
#include "lc_action_draw_arc3_points_descriptor.h"
#include "lc_action_draw_arc_center_point_param_descriptor.h"
#include "lc_action_draw_arc_tangential_descriptor.h"
#include "lc_action_draw_bounding_box_descriptor.h"
#include "lc_action_draw_center_line_descriptor.h"
#include "lc_action_draw_center_mark_descriptor.h"
#include "lc_action_draw_circle2_points_descriptor.h"
#include "lc_action_draw_circle2_points_radius_descriptor.h"
#include "lc_action_draw_circle3_points_descriptor.h"
#include "lc_action_draw_circle_by_arc_descriptor.h"
#include "lc_action_draw_circle_center_point_descriptor.h"
#include "lc_action_draw_circle_center_radius_descriptor.h"
#include "lc_action_draw_circle_inscribe_descriptor.h"
#include "lc_action_draw_circle_tangental1_entity2_points_descriptor.h"
#include "lc_action_draw_circle_tangental2_entities1_point_descriptor.h"
#include "lc_action_draw_circle_tangental2_entities_radius_descriptor.h"
#include "lc_action_draw_circle_tangental3_entities_descriptor.h"
#include "lc_action_draw_dim_baseline_descriptor.h"
#include "lc_action_draw_ellipse1_point_descriptor.h"
#include "lc_action_draw_ellipse4_points_descriptor.h"
#include "lc_action_draw_ellipse_axis_descriptor.h"
#include "lc_action_draw_ellipse_center3_points_descriptor.h"
#include "lc_action_draw_ellipse_foci_point_descriptor.h"
#include "lc_action_draw_ellipse_inscribe_descriptor.h"
#include "lc_action_draw_hatch_descriptor.h"
#include "lc_action_draw_hyperbola_fp_descriptor.h"
#include "lc_action_draw_image_descriptor.h"
#include "lc_action_draw_line_angle_descriptor.h"
#include "lc_action_draw_line_angle_rel_descriptor.h"
#include "lc_action_draw_line_bisector_descriptor.h"
#include "lc_action_draw_line_descriptor.h"
#include "lc_action_draw_line_freehand_descriptor.h"
#include "lc_action_draw_line_from_point_to_line_descriptor.h"
#include "lc_action_draw_line_orth_tan_descriptor.h"
#include "lc_action_draw_line_parallel_descriptor.h"
#include "lc_action_draw_line_parallel_through_descriptor.h"
#include "lc_action_draw_line_polygon_center_corner_descriptor.h"
#include "lc_action_draw_line_polygon_center_tangent_descriptor.h"
#include "lc_action_draw_line_polygon_corner_corner_descriptor.h"
#include "lc_action_draw_line_polygon_side_side_descriptor.h"
#include "lc_action_draw_line_radiant_descriptor.h"
#include "lc_action_draw_line_rectangle_descriptor.h"
#include "lc_action_draw_line_rel_angle_descriptor.h"
#include "lc_action_draw_line_snake_descriptor.h"
#include "lc_action_draw_line_tangent1_descriptor.h"
#include "lc_action_draw_line_tangent2_descriptor.h"
#include "lc_action_draw_m_text_descriptor.h"
#include "lc_action_draw_parabola4_points_descriptor.h"
#include "lc_action_draw_parabola_fd_descriptor.h"
#include "lc_action_draw_point_descriptor.h"
#include "lc_action_draw_points_lattice_descriptor.h"
#include "lc_action_draw_points_line_descriptor.h"
#include "lc_action_draw_polyline_descriptor.h"
#include "lc_action_draw_rectangle1_point_descriptor.h"
#include "lc_action_draw_rectangle2_points_descriptor.h"
#include "lc_action_draw_rectangle3_points_descriptor.h"
#include "lc_action_draw_slice_divide_descriptor.h"
#include "lc_action_draw_spline_descriptor.h"
#include "lc_action_draw_spline_points_descriptor.h"
#include "lc_action_draw_star_descriptor.h"
#include "lc_action_draw_text_descriptor.h"
#include "lc_action_edit_copy_paste_descriptor.h"
#include "lc_action_edit_paste_transform_descriptor.h"
#include "lc_action_edit_undo_redo_descriptor.h"
#include "lc_action_group.h"
#include "lc_action_group_manager.h"
#include "lc_action_info3_points_angle_descriptor.h"
#include "lc_action_info_angle_descriptor.h"
#include "lc_action_info_area_descriptor.h"
#include "lc_action_info_dist_descriptor.h"
#include "lc_action_info_dist_point_to_entity_descriptor.h"
#include "lc_action_info_point_descriptor.h"
#include "lc_action_info_properties_descriptor.h"
#include "lc_action_info_total_length_descriptor.h"
#include "lc_action_layer_toggle_descriptor.h"
#include "lc_action_layers_add_descriptor.h"
#include "lc_action_layers_edit_descriptor.h"
#include "lc_action_layers_export_descriptor.h"
#include "lc_action_layers_freeze_all_descriptor.h"
#include "lc_action_layers_lock_all_descriptor.h"
#include "lc_action_layers_remove_descriptor.h"
#include "lc_action_layers_toggle_construction_descriptor.h"
#include "lc_action_layers_toggle_lock_descriptor.h"
#include "lc_action_layers_toggle_print_descriptor.h"
#include "lc_action_layers_toggle_view_descriptor.h"
#include "lc_action_modify_align_descriptor.h"
#include "lc_action_modify_align_ref_descriptor.h"
#include "lc_action_modify_align_single_descriptor.h"
#include "lc_action_modify_attributes_descriptor.h"
#include "lc_action_modify_bevel_descriptor.h"
#include "lc_action_modify_break_divide_descriptor.h"
#include "lc_action_modify_cut_descriptor.h"
#include "lc_action_modify_delete_descriptor.h"
#include "lc_action_modify_duplicate_descriptor.h"
#include "lc_action_modify_entity_descriptor.h"
#include "lc_action_modify_explode_text_descriptor.h"
#include "lc_action_modify_line_gap_descriptor.h"
#include "lc_action_modify_line_join_descriptor.h"
#include "lc_action_modify_mirror_descriptor.h"
#include "lc_action_modify_move_descriptor.h"
#include "lc_action_modify_move_rotate_descriptor.h"
#include "lc_action_modify_offset_descriptor.h"
#include "lc_action_modify_revert_direction_descriptor.h"
#include "lc_action_modify_rotate_descriptor.h"
#include "lc_action_modify_rotate_twice_descriptor.h"
#include "lc_action_modify_round_descriptor.h"
#include "lc_action_modify_scale_descriptor.h"
#include "lc_action_modify_stretch_descriptor.h"
#include "lc_action_modify_trim_amount_descriptor.h"
#include "lc_action_modify_trim_descriptor.h"
#include "lc_action_options_drawing_descriptor.h"
#include "lc_action_order_descriptor.h"
#include "lc_action_paste_to_points_descriptor.h"
#include "lc_action_pen_apply_descriptor.h"
#include "lc_action_pen_pick_descriptor.h"
#include "lc_action_pen_sync_active_by_layer_descriptor.h"
#include "lc_action_polyline_add_descriptor.h"
#include "lc_action_polyline_append_descriptor.h"
#include "lc_action_polyline_arcs_to_lines_descriptor.h"
#include "lc_action_polyline_change_segment_type_descriptor.h"
#include "lc_action_polyline_delete_node_between_descriptor.h"
#include "lc_action_polyline_delete_node_descriptor.h"
#include "lc_action_polyline_equidistant_descriptor.h"
#include "lc_action_polyline_from_segment_descriptor.h"
#include "lc_action_polyline_trim_descriptor.h"
#include "lc_action_remove_spline_points_descriptor.h"
#include "lc_action_select_all_descriptor.h"
#include "lc_action_select_contour_descriptor.h"
#include "lc_action_select_dim_ordinate_same_origin_descriptor.h"
#include "lc_action_select_intersected_descriptor.h"
#include "lc_action_select_invert_descriptor.h"
#include "lc_action_select_layer_descriptor.h"
#include "lc_action_select_points_descriptor.h"
#include "lc_action_select_quick_descriptor.h"
#include "lc_action_select_single_descriptor.h"
#include "lc_action_select_window_descriptor.h"
#include "lc_action_spline_add_point_descriptor.h"
#include "lc_action_spline_append_point_descriptor.h"
#include "lc_action_spline_explode_descriptor.h"
#include "lc_action_spline_from_polyline_descriptor.h"
#include "lc_action_spline_remove_between_descriptor.h"
#include "lc_action_tool_regenerate_dimensions_descriptor.h"
#include "lc_action_zoom_auto_descriptor.h"
#include "lc_action_zoom_in_descriptor.h"
#include "lc_action_zoom_redraw_descriptor.h"
#include "lc_group_names.h"
#include "lc_settings_drafting_keyboard.h"
#include "lc_shortcut_info.h"
#include "lc_shortcuts_manager.h"
#include "qc_applicationwindow.h"

LC_ActionFactory::LC_ActionFactory(QC_ApplicationWindow* parent, QG_ActionHandler* actionHandler, LC_ActionDescriptorRegistryBase* registry)
    : LC_ActionFactoryBase(parent, actionHandler, registry){
}

void LC_ActionFactory::initActions(LC_ActionGroupManager* agm, const bool useTheme) {
   initActionGroupManager(agm);
   fillActionContainer(agm, useTheme);
}

void LC_ActionFactory::initActionGroupManager(LC_ActionGroupManager* agm) {
    createActionGroups(m_actionDescriptorRegistry->leafGroups(), agm);

    const auto fileGroup = agm->getGroupByName(LC_GroupNames::FILES);
    const auto optionsGroup = agm->getGroupByName(LC_GroupNames::OPTIONS);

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
        {ActionModifyRevertDirection::NAME, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R)},
        {ActionModifyDuplicate::NAME,       QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_D)},
        {ActionOrderBottom::NAME,           QKeySequence(Qt::Key_End)},
        {ActionOrderLower::NAME, QKeySequence(Qt::Key_PageDown)},
        {ActionOrderRaise::NAME, QKeySequence(Qt::Key_PageUp)},
        {ActionOrderTop::NAME, QKeySequence(Qt::Key_Home)},
        {ActionSelectAll::NAME, QKeySequence::SelectAll},
        // RVT April 29, 2011 - Added esc key to de-select all entities
        {ActionDeselectAll::NAME, QKeySequence(Qt::CTRL | Qt::Key_K)},
        {ActionEditUndo::NAME, QKeySequence::Undo},
        {ActionEditRedo::NAME, QKeySequence::Redo},
        {ActionEditCut::NAME, QKeySequence::Cut},
        {ActionEditCutQuick::NAME, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_X)},
        {ActionEditCopy::NAME, QKeySequence::Copy},
        {ActionEditCopyQuick::NAME, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C)},
        {ActionEditPaste::NAME, QKeySequence::Paste},
        {ActionEditPasteTransform::NAME, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V)},
        {ActionZoomIn::NAME, QKeySequence::ZoomIn},
        {ActionZoomOut::NAME, QKeySequence::ZoomOut},
        {ActionZoomAuto::NAME, QKeySequence(Qt::CTRL | Qt::Key_F)},
        {ActionZoomRedraw::NAME, QKeySequence::Refresh},
        {ActionOptionsDrawing::NAME, QKeySequence::Preferences},
        {ActionApplicationReloadStyleSheet::NAME, QKeySequence("Ctrl+T")},
        {ActionApplicationFileClose::NAME, QKeySequence::Close},
        {ActionApplicationFileCloseAll::NAME, QKeySequence("Shift+" + QKeySequence(QKeySequence::Close).toString())},
        {ActionApplicationViewGrid::NAME, QKeySequence(Qt::CTRL | Qt::Key_G)},
        // todo - it's better to replace to something different.... ctrl+d is rather for duplicate
        {ActionApplicationViewDraft::NAME, QKeySequence(Qt::CTRL | Qt::Key_D)},
        {ActionApplicationViewStatusBar::NAME, QKeySequence(Qt::CTRL | Qt::Key_I)},
        {ActionModifyDeleteQuick::NAME,QKeySequence::Delete  /*QList<QKeySequence>() << QKeySequence::Delete << QKeySequence(Qt::Key_Backspace)*/},
        {ActionApplicationFileNew::NAME, QKeySequence::New},
        {ActionApplicationFileOpen::NAME, QKeySequence::Open},
        {ActionApplicationFileSave::NAME, QKeySequence::Save},
        {ActionApplicationFileSaveAs::NAME, QKeySequence::SaveAs},
        {ActionApplicationFilePrint::NAME, QKeySequence::Print},
        {ActionApplicationFileQuit::NAME, QKeySequence::Quit},
        // {"FocusCommand", QKeySequence(Qt::CTRL | Qt::Key_M)},
        // commandLineShortcuts}, // fixme - restore shortcuts for focus command line!!!
#if defined(Q_OS_LINUX)
           {ActionApplicationFullscreen::NAME, QKeySequence("F11")},
#else
        {ActionApplicationFullscreen::NAME, QKeySequence::FullScreen},
        {ActionApplicationExclusiveSnapMode::NAME, QKeySequence(Qt::ALT | Qt::Key_X)},
#endif
        {ActionApplicationMainMenu::NAME, QKeySequence("F10")},
        {ActionApplicationRelativeInputLength::NAME, QKeySequence(Qt::SHIFT | Qt::Key_D)},
        {ActionApplicationRelativeInputAngle::NAME, QKeySequence(Qt::SHIFT | Qt::Key_A)},
        {ActionApplicationRelativeInputDX::NAME, QKeySequence(Qt::SHIFT | Qt::Key_X)},
        {ActionApplicationRelativeInputDY::NAME, QKeySequence(Qt::SHIFT | Qt::Key_Z)},
        {ActionApplicationRelativeAddLine::NAME, QKeySequence(Qt::SHIFT | Qt::Key_L)},
        {ActionApplicationRelativeAddCircle::NAME, QKeySequence(Qt::SHIFT | Qt::Key_C)},
        {ActionApplicationRelativeAddPoint::NAME, QKeySequence(Qt::SHIFT | Qt::Key_P)},
        {ActionApplicationRestrictOrthogonal::NAME, QKeySequence(Qt::Key_F8)}, // Issue #2526: default shortcut for snapping: restriction orthogonal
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
        {ActionApplicationUIInspector::NAME, QKeySequence(Qt::SHIFT | Qt::Key_F1)},
    };


    QKeySequence shortcut = QKeySequence::SaveAs; //(Qt::CTRL + Qt::SHIFT + Qt::Key_S);
    // only define this shortcut for platforms not already using it for save as
    if (shortcut != QKeySequence::SaveAs){
        shortcutsList.emplace_back(ActionApplicationFileSaveAll::NAME, shortcut);
    }

    LC_ShortcutsManager::assignShortcutsToActions(map, shortcutsList);
}

void LC_ActionFactory::fillActionLists([[maybe_unused]] const QMap<QString, QAction*>& map) {
    file_Actions = {
        ActionApplicationFileNew::NAME,
        ActionApplicationFileNewTemplate::NAME,
        ActionApplicationFileOpen::NAME,
        ActionApplicationFileSave::NAME,
        ActionApplicationFileSaveAs::NAME,
        ActionApplicationFileSaveAll::NAME};

    shapeActions = {
        ActionDrawLineRectangle::NAME,
        ActionDrawRectangle1Point::NAME,
        ActionDrawRectangle2Points::NAME,
        ActionDrawRectangle3Points::NAME,
        ActionDrawLinePolygonCenCor::NAME,
        ActionDrawLinePolygonCenTan::NAME,
        ActionDrawLinePolygonCorCor::NAME,
        ActionDrawLinePolygonSideSide::NAME,
        ActionDrawStar::NAME
    };

    lineActions = {
        ActionDrawLine::NAME,
        ActionDrawLineAngle::NAME,
        ActionDrawLineHorizontal::NAME,
        ActionDrawLineVertical::NAME,
        ActionDrawLineParallelThrough::NAME,
        ActionDrawLineParallel::NAME,
        ActionDrawLineBisector::NAME,
        ActionDrawLineTangent1::NAME,
        ActionDrawLineTangent2::NAME,
        ActionDrawLineOrthTan::NAME,
        ActionDrawLineOrthogonal::NAME,
        ActionDrawLineRelAngle::NAME,
        ActionDrawSnakeLine::NAME,
        ActionDrawSnakeLineX::NAME,
        ActionDrawSnakeLineY::NAME,
        ActionDrawLineAngleRel::NAME,
        ActionDrawLineOrthogonalRel::NAME,
        ActionDrawLineFromPointToLine::NAME,
        ActionDrawSliceDivideLine::NAME,
        ActionDrawSliceDivideCircle::NAME,
        ActionDrawCenterMark::NAME,
        ActionDrawCenterLine::NAME,
        ActionDrawLineRadiant::NAME
    };

    pointActions = {
        ActionDrawPoint::NAME,
        ActionDrawPointsLine::NAME,
        ActionDrawPointsMiddle::NAME,
        ActionDrawPointsLattice::NAME,
        ActionSelectPoints::NAME,
        ActionPasteToPoints::NAME};

    circleActions = {
        ActionDrawCircleCenterPoint::NAME,
        ActionDrawCircle2Points::NAME,
        ActionDrawCircle2PointsRadius::NAME,
        ActionDrawCircle3Points::NAME,
        ActionDrawCircleCenterRadius::NAME,
        ActionDrawCircleTangental2Entities1Point::NAME,
        ActionDrawCircleTangental1Entity2Points::NAME,
        ActionDrawCircleTan2EntitiesRadius::NAME,
        ActionDrawCircleTan3Entities::NAME,
        ActionDrawCircleInscribe::NAME,
        ActionDrawCircleParallel::NAME,
        ActionDrawCircleByArc::NAME
    };

    curveActions = {
        ActionDrawArc::NAME,
        ActionDrawArcChord::NAME,
        ActionDrawArcAngleLen::NAME,
        ActionDrawArc3P::NAME,
        ActionDrawArc2PAngle::NAME,
        ActionDrawArc2PRadius::NAME,
        ActionDrawArc2PLength::NAME,
        ActionDrawArc2PHeight::NAME,
        ActionDrawArcTangential::NAME,
        ActionDrawEllipseArcAxis::NAME,
        ActionDrawEllipseArc1Point::NAME
    };

    splineActions = {
        ActionDrawSpline::NAME,
        ActionDrawSplinePoints::NAME,
        ActionDrawSplineFromPolyline::NAME,
        ActionDrawSplinePointAppend::NAME,
        ActionDrawSplinePointAdd::NAME,
        ActionDrawSplinePointRemove::NAME,
        ActionDrawSplinePointDelTwo::NAME,
        ActionDrawSplineExplode::NAME,
        ActionDrawLineFreehand::NAME,
        ActionDrawParabola4Points::NAME,
        ActionDrawParabolaFocusDiretrix::NAME,
        ActionDrawHyperbolaFoci2Points::NAME
    };

    ellipseActions = {
        ActionDrawEllipse1Point::NAME,
        ActionDrawEllipseAxis::NAME,
        ActionDrawEllipseFociPoint::NAME,
        ActionDrawEllipse4Points::NAME,
        ActionDrawEllipseCenter3Points::NAME,
        ActionDrawEllipseInscribe::NAME
    };

    polylineActions = {
        ActionDrawPolyline::NAME,
        ActionPolylineAdd::NAME,
        ActionPolylineAppend::NAME,
        ActionPolylineDel::NAME,
        ActionPolylineDelBetween::NAME,
        ActionPolylineTrim::NAME,
        ActionPolylineEquidistant::NAME,
        ActionPolylineSegment::NAME,
        ActionPolylineArcsToLines::NAME,
        ActionPolylineChangeSegmentType::NAME
    };

    textActions = {
        ActionDrawText::NAME, ActionDrawMText::NAME, ActionModifyExplodeText::NAME
    };

    selectActions = {
        ActionApplicationEditKillAllActions::NAME,
        ActionDeselectAll::NAME,
        ActionSelectAll::NAME,
        ActionSelectSingle::NAME,
        ActionSelectContour::NAME,
        ActionSelectWindow::NAME,
        ActionDeselectWindow::NAME,
        ActionSelectIntersected::NAME,
        ActionDeselectIntersected::NAME,
        ActionSelectLayer::NAME,
        ActionSelectPoints::NAME,
        ActionSelectInvert::NAME,
        ActionSelectQuick::NAME
    };

    dimensionActions = {
        ActionDimAligned::NAME,
        ActionDimLinear::NAME,
        ActionDimLinearHor::NAME,
        ActionDimLinearVer::NAME,
        ActionDimBaseline::NAME,
        ActionDimContinue::NAME,
        ActionDimRadial::NAME,
        ActionDimDiametric::NAME,
        ActionDimAngular::NAME,
        ActionDimArc::NAME,
        ActionDimLeader::NAME,
        ActionDimOrdinate::NAME,
        ActionDimOrdByOriginSelect::NAME,
        ActionDimOrdRebase::NAME,
        ActionDimStyleApply::NAME,
        ActionDimRegenerate::NAME,
        ActionApplicationDimStyles::NAME,
        ActionApplicationDimMeasuredValueCopy::NAME,
        ActionApplicationDimMeasuredValueCopyFormatted::NAME
    };

    otherDrawingActions = {
        ActionDrawHatch::NAME,
        ActionDrawImage::NAME,
        ActionDrawBoundingBox::NAME
    };

    modifyActions = {
        ActionModifyMove::NAME,
        ActionModifyCopy::NAME,
        ActionModifyDuplicate::NAME,
        ActionModifyAlign::NAME,
        ActionModifyAlignOne::NAME,
        ActionModifyAlignRef::NAME,
        ActionModifyRotate::NAME,
        ActionModifyScale::NAME,
        ActionModifyMirror::NAME,
        ActionModifyMoveRotate::NAME,
        ActionModifyRotateTwice::NAME,
        ActionModifyRevertDirection::NAME,
        ActionModifyTrim::NAME,
        ActionModifyTrim2::NAME,
        ActionModifyTrimAmount::NAME,
        ActionModifyLineJoin::NAME,
        ActionModifyCut::NAME,
        ActionModifyBreakDivide::NAME,
        ActionModifyLineGap::NAME,
        ActionModifyOffset::NAME,
        ActionModifyBevel::NAME,
        ActionModifyRound::NAME,
        ActionModifyStretch::NAME,
        ActionModifyEntity::NAME,
        ActionModifyAttributes::NAME,
        ActionModifyExplodeText::NAME,
        ActionBlocksExplode::NAME,
        ActionModifyDelete::NAME
    };

    orderActions = {
        ActionOrderTop::NAME,
        ActionOrderBottom::NAME,
        ActionOrderRaise::NAME,
        ActionOrderLower::NAME};

    infoActions = {
        ActionInfoPoint::NAME,
        ActionInfoDistPoint2Point::NAME,
        ActionInfoDistEntity2Point::NAME,
        ActionInfoDistPoint2Entity::NAME,
        ActionInfoAngle::NAME,
        ActionInfoAngle3Points::NAME,
        ActionInfoTotalLength::NAME,
        ActionInfoArea::NAME,
        ActionInfoProperties::NAME
    };

    layerActions = {
        ActionLayersDefreezeAll::NAME,
        ActionLayersFreezeAll::NAME,
        ActionLayersUnlockAll::NAME,
        ActionLayersLockAll::NAME,
        ActionLayersAdd::NAME,
        ActionLayersRemove::NAME,
        ActionLayersEdit::NAME,
        ActionLayersToggleLock::NAME,
        ActionLayersToggleView::NAME,
        ActionLayersTogglePrint::NAME,
        ActionLayersToggleConstruction::NAME,
        ActionLayersExportSelected::NAME,
        ActionLayersExportVisible::NAME
    };

    blockActions = {
        ActionBlocksDefreezeAll::NAME,
        ActionBlocksFreezeAll::NAME,
        ActionBlocksToggleView::NAME,
        ActionBlocksAdd::NAME,
        ActionBlocksRemove::NAME,
        ActionBlocksAttributes::NAME,
        ActionBlocksInsert::NAME,
        ActionBlocksEdit::NAME,
        ActionBlocksSave::NAME,
        ActionBlocksCreate::NAME,
        ActionBlocksExplode::NAME
    };

    penActions = {
        ActionPenSyncFromLayer::NAME,
        ActionPenPick::NAME,
        ActionPenPickResolved::NAME,
        ActionPenApply::NAME,
        ActionPenCopy::NAME};

    entityLayerActions = {
        ActionLayerEntityToggleView::NAME,
        ActionLayerEntityHideOthers::NAME,
        ActionLayerEntityToggleLock::NAME,
        ActionLayerEntityToggleConstruction::NAME,
        ActionLayerEntityTogglePrint::NAME,
        ActionLayersDefreezeAll::NAME
    };
}
