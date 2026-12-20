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

#include "lc_action_descriptor_registry.h"

#include "lc_action_group_descriptors.h"
#include "lc_action_draw_line_descriptor.h"
#include "lc_action_edit_copy_paste_descriptor.h"
#include "lc_action_draw_center_mark_descriptor.h"
#include "lc_action_draw_line_polygon_center_corner_descriptor.h"
#include "lc_action_draw_line_polygon_center_tangent_descriptor.h"
#include "lc_action_draw_line_polygon_corner_corner_descriptor.h"
#include "lc_action_draw_line_polygon_side_side_descriptor.h"
#include "lc_action_draw_star_descriptor.h"
#include "lc_action_draw_rectangle1_point_descriptor.h"
#include "lc_action_draw_rectangle2_points_descriptor.h"
#include "lc_action_draw_rectangle3_points_descriptor.h"
#include "lc_action_draw_line_rectangle_descriptor.h"
#include "lc_action_info_point_descriptor.h"
#include "lc_action_modify_attributes_descriptor.h"
#include "lc_action_modify_delete_descriptor.h"
#include "lc_action_modify_trim_amount_descriptor.h"
#include "lc_action_polyline_arcs_to_lines_descriptor.h"
#include "lc_action_polyline_equidistant_descriptor.h"
#include "lc_action_select_all_descriptor.h"
#include "lc_action_select_contour_descriptor.h"
#include "lc_action_select_generic_descriptor.h"
#include "lc_action_select_intersected_descriptor.h"
#include "lc_action_select_invert_descriptor.h"
#include "lc_action_select_layer_descriptor.h"
#include "lc_action_select_mode_toggle_descriptor.h"
#include "lc_action_select_points_descriptor.h"
#include "lc_action_select_quick_descriptor.h"
#include "lc_action_select_window_descriptor.h"
#include "lc_action_spline_from_polyline_descriptor.h"
#include "lc_action_zoom_auto_descriptor.h"
#include "lc_action_zoom_in_descriptor.h"
#include "lc_action_zoom_previous_descriptor.h"
#include "lc_action_zoom_redraw_descriptor.h"
#include "lc_action_layers_export_descriptor.h"
#include "lc_action_layers_add_descriptor.h"
#include "lc_action_layers_edit_descriptor.h"
#include "lc_action_layers_freeze_all_descriptor.h"
#include "lc_action_layers_lock_all_descriptor.h"
#include "lc_action_layers_remove_descriptor.h"
#include "lc_action_layers_toggle_construction_descriptor.h"
#include "lc_action_layers_toggle_lock_descriptor.h"
#include "lc_action_layers_toggle_print_descriptor.h"
#include "lc_action_layers_toggle_view_descriptor.h"
#include "lc_action_block_insert_descriptor.h"
#include "lc_action_blocks_add_descriptor.h"
#include "lc_action_blocks_attributes_descriptor.h"
#include "lc_action_blocks_create_descriptor.h"
#include "lc_action_blocks_edit_descriptor.h"
#include "lc_action_blocks_freeze_all_descriptor.h"
#include "lc_action_blocks_remove_descriptor.h"
#include "lc_action_blocks_save_descriptor.h"
#include "lc_action_blocks_toggle_view_descriptor.h"
#include "lc_action_info_pick_coordinates_descriptor.h"
#include "lc_action_ucs_by_dim_ordinate_descriptor.h"
#include "lc_action_ucs_create_descriptor.h"
#include "lc_action_options_drawing_descriptor.h"
#include "lc_action_set_relative_zero_descriptor.h"
#include "lc_action_edit_undo_redo_descriptor.h"
#include "lc_action_order_descriptor.h"
#include "lc_action_pen_apply_descriptor.h"
#include "lc_action_pen_pick_descriptor.h"
#include "lc_action_modify_revert_direction_descriptor.h"
#include "lc_action_draw_point_descriptor.h"
#include "lc_action_info_total_length_descriptor.h"
#include "lc_action_tool_regenerate_dimensions_descriptor.h"
#include "lc_action_zoom_pan_descriptor.h"
#include "lc_action_zoom_window_descriptor.h"
#include "lc_action_draw_line_freehand_descriptor.h"
#include "lc_action_draw_slice_divide_descriptor.h"
#include "lc_action_draw_line_angle_descriptor.h"
#include "lc_action_info3_points_angle_descriptor.h"
#include "lc_action_info_dist_point_to_entity_descriptor.h"
#include "lc_action_info_properties_descriptor.h"
#include "lc_action_info_angle_descriptor.h"
#include "lc_action_info_area_descriptor.h"
#include "lc_action_info_dist_descriptor.h"
#include "lc_action_interactive_pick_angle_descriptor.h"
#include "lc_action_interactive_pick_distance_descriptor.h"
#include "lc_action_interactive_pick_position_descriptor.h"
#include "lc_action_edit_paste_transform_descriptor.h"
#include "lc_action_blocks_explode_descriptor.h"
#include "lc_action_modify_bevel_descriptor.h"
#include "lc_action_modify_break_divide_descriptor.h"
#include "lc_action_modify_explode_text_descriptor.h"
#include "lc_action_modify_round_descriptor.h"
#include "lc_action_modify_stretch_descriptor.h"
#include "lc_action_modify_align_descriptor.h"
#include "lc_action_modify_align_ref_descriptor.h"
#include "lc_action_modify_align_single_descriptor.h"
#include "lc_action_modify_duplicate_descriptor.h"
#include "lc_action_modify_line_gap_descriptor.h"
#include "lc_action_modify_line_join_descriptor.h"
#include "lc_action_modify_move_descriptor.h"
#include "lc_action_modify_mirror_descriptor.h"
#include "lc_action_modify_rotate_descriptor.h"
#include "lc_action_modify_scale_descriptor.h"
#include "lc_action_draw_line_parallel_descriptor.h"
#include "lc_action_draw_line_parallel_through_descriptor.h"
#include "lc_action_draw_line_bisector_descriptor.h"
#include "lc_action_draw_line_tangent1_descriptor.h"
#include "lc_action_draw_line_tangent2_descriptor.h"
#include "lc_action_draw_line_orth_tan_descriptor.h"
#include "lc_action_draw_line_rel_angle_descriptor.h"
#include "lc_action_draw_line_snake_descriptor.h"
#include "lc_action_draw_center_line_descriptor.h"
#include "lc_action_draw_line_from_point_to_line_descriptor.h"
#include "lc_action_draw_spline_descriptor.h"
#include "lc_action_draw_spline_points_descriptor.h"
#include "lc_action_remove_spline_points_descriptor.h"
#include "lc_action_spline_add_point_descriptor.h"
#include "lc_action_spline_append_point_descriptor.h"
#include "lc_action_spline_explode_descriptor.h"
#include "lc_action_spline_remove_between_descriptor.h"
#include "lc_action_modify_cut_descriptor.h"
#include "lc_action_modify_entity_descriptor.h"
#include "lc_action_modify_move_rotate_descriptor.h"
#include "lc_action_modify_offset_descriptor.h"
#include "lc_action_modify_rotate_twice_descriptor.h"
#include "lc_action_modify_trim_descriptor.h"
#include "lc_action_dim_arc_descriptor.h"
#include "lc_action_dim_ordinate_descriptor.h"
#include "lc_action_dim_ordinate_rebase_descriptor.h"
#include "lc_action_dim_style_apply_descriptor.h"
#include "lc_action_draw_dim_baseline_descriptor.h"
#include "lc_action_draw_gdt_feature_control_frame_descriptor.h"
#include "lc_action_select_dim_ordinate_same_origin_descriptor.h"
#include "lc_action_dim_aligned_descriptor.h"
#include "lc_action_dim_angular_descriptor.h"
#include "lc_action_dim_diametric_descriptor.h"
#include "lc_action_dim_leader_descriptor.h"
#include "lc_action_dim_linear_descriptor.h"
#include "lc_action_dim_radial_descriptor.h"
#include "lc_action_draw_arc2_points_angle_descriptor.h"
#include "lc_action_draw_arc2_points_height_descriptor.h"
#include "lc_action_draw_arc2_points_length_descriptor.h"
#include "lc_action_draw_arc2_points_radius_descriptor.h"
#include "lc_action_draw_arc3_points_descriptor.h"
#include "lc_action_draw_arc_center_point_param_descriptor.h"
#include "lc_action_draw_arc_tangential_descriptor.h"
#include "lc_action_draw_bounding_box_descriptor.h"
#include "lc_action_draw_line_radiant_descriptor.h"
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
#include "lc_action_draw_dual_descriptor.h"
#include "lc_action_draw_hyperbola_fp_descriptor.h"
#include "lc_action_draw_parabola4_points_descriptor.h"
#include "lc_action_draw_parabola_fd_descriptor.h"
#include "lc_action_draw_ellipse1_point_descriptor.h"
#include "lc_action_draw_ellipse4_points_descriptor.h"
#include "lc_action_draw_ellipse_axis_descriptor.h"
#include "lc_action_draw_ellipse_center3_points_descriptor.h"
#include "lc_action_draw_ellipse_foci_point_descriptor.h"
#include "lc_action_draw_ellipse_inscribe_descriptor.h"
#include "lc_action_draw_image_descriptor.h"
#include "lc_action_draw_line_angle_rel_descriptor.h"
#include "lc_action_draw_m_text_descriptor.h"
#include "lc_action_draw_text_descriptor.h"
#include "lc_action_draw_points_lattice_descriptor.h"
#include "lc_action_draw_points_line_descriptor.h"
#include "lc_action_draw_polyline_descriptor.h"
#include "lc_action_polyline_add_descriptor.h"
#include "lc_action_polyline_append_descriptor.h"
#include "lc_action_polyline_change_segment_type_descriptor.h"
#include "lc_action_polyline_delete_node_descriptor.h"
#include "lc_action_polyline_delete_node_between_descriptor.h"
#include "lc_action_polyline_from_segment_descriptor.h"
#include "lc_action_polyline_trim_descriptor.h"
#include "lc_action_paste_to_points_descriptor.h"
#include "lc_action_layer_toggle_descriptor.h"
#include "lc_action_pen_sync_active_by_layer_descriptor.h"
#include "lc_action_select_single_descriptor.h"
#include "lc_action_draw_hatch_descriptor.h"
#include "lc_action_snap_middle_manual_descriptor.h"
#include "lc_action_default_descriptor.h"
#include "lc_action_application_file_descriptor.h"
#include "lc_action_application_dimension_descriptor.h"
#include "lc_action_application_help_descriptor.h"
#include "lc_action_application_info_cursor_descriptor.h"
#include "lc_action_application_layout_descriptor.h"
#include "lc_action_application_ui_descriptors.h"
#include "lc_action_application_named_views_descriptor.h"
#include "lc_action_application_options_descriptor.h"
#include "lc_action_application_view_descriptor.h"
#include "lc_action_application_workspaces_descriptor.h"
#include "lc_action_application_rel_zero_descriptor.h"
#include "lc_action_application_relative_input_descriptor.h"
#include "lc_action_application_restriction_descriptor.h"
#include "lc_action_application_snap_descriptor.h"
#include "lc_action_application_snap_extras_descriptor.h"
#include "lc_action_application_visual_snap_descriptor.h"
#include "lc_action_application_edit_descriptor.h"
#include "lc_action_modify_move_adjust_descriptor.h"

void LC_ActionDescriptorRegistry::loadContent() {
    // The documentation tree first: a node maps to descriptors by token, so it is complete
    // before the actions it groups exist.
    registerActionGroups();
    registerDefaultActions();
    registerDrawLineActions();
    registerEditActions();
    registerInfoActions();
    registerMiscActions();
    registerModifyActions();
    registerPolygonActions();
    registerPolylineActions();
    registerRectActions();
    registerSelectionActions();
    registerSplineActions();
    registerZoomActions();
    registerLayerActions();
    registerBlockActions();
    registerEntityInfoActions();
    registerOptionsActions();
    registerRelZeroActions();
    registerUcsListActions();
    registerPenActions();
    registerDimensionsActions();
    registerPointActions();
    registerCurveActions();
    registerLineActions();
    registerPickActions();
    registerArcActions();
    registerCircleActions();
    registerEllipseActions();
    registerHatchActions();
    registerImageActions();
    registerTextActions();
    registerSnapActions();
    registerApplicationFileActions();
    registerApplicationHelpActions();
    registerApplicationInfoCursorActions();
    registerApplicationLayoutActions();
    registerApplicationNamedViewsActions();
    registerApplicationOptionsActions();
    registerApplicationViewActions();
    registerApplicationWorkspacesActions();
    registerApplicationUiActions();
    registerApplicationRelZeroActions();
    registerApplicationRelativeInputActions();
    registerApplicationRestrictionActions();
    registerApplicationSnapActions();
    registerApplicationSnapExtrasActions();
    registerApplicationVisualSnapActions();
    registerApplicationEditActions();
}

void LC_ActionDescriptorRegistry::addDescriptors(const QList<LC_ActionDescriptor*>& descriptors) {
    for (LC_ActionDescriptor* descriptor : descriptors) {
        add(descriptor);
    }
}

void LC_ActionDescriptorRegistry::registerApplicationUiActions() {
    /*
     * The main-window rows no document describes: the menu, sub-menu and widget tokens of
     * the file, view, named views, workspaces, UCS, block, entity layer, pen and snap
     * families, and the built-in shortcut data model. The entries that document themselves
     * - or, without a document, hold a row in APPLICATION_ROWS - are registered by the
     * pairs they belong to, in the order the factory created them.
     */
    addDescriptors(LC_ApplicationUiDescriptors::buildFileDescriptors());
    addDescriptors(LC_ApplicationUiDescriptors::buildViewDescriptors());
    addDescriptors(LC_ApplicationUiDescriptors::buildNamedViewDescriptors());
    addDescriptors(LC_ApplicationUiDescriptors::buildWorkspaceDescriptors());
    addDescriptors(LC_ApplicationUiDescriptors::buildUcsDescriptors());
    addDescriptors(LC_ApplicationUiDescriptors::buildBlockDescriptors());
    addDescriptors(LC_ApplicationUiDescriptors::buildEntityLayerDescriptors());
    addDescriptors(LC_ApplicationUiDescriptors::buildPenDescriptors());
    addDescriptors(LC_ApplicationUiDescriptors::buildSnapDescriptors());
    addDescriptors(LC_ApplicationUiDescriptors::buildSystemShortcutDescriptors());

    // The help inspector was the last application action the factory created, so its entry
    // stays last here instead of moving to registerApplicationHelpActions(): the registration
    // order of the application rows is the order their actions were created in.
    add(ActionApplicationUIInspector::build());
}

void LC_ActionDescriptorRegistry::registerActionGroups() {
    /*
     * The tree is built outside the registry because it is documentation content, not
     * registry machinery: LC_ActionGroupDescriptors owns the fifty-nine rows and the
     * translated text, while ownership, indexing and validation stay here.
     */
    for (LC_ActionGroupDescriptor *group : LC_ActionGroupDescriptors::buildAll()) {
        addGroup(group);
    }
}

void LC_ActionDescriptorRegistry::registerDefaultActions() {
    add({
         ActionDefault::build(),
         ActionModifyMoveAdjust::build()
    });
}

void LC_ActionDescriptorRegistry::registerDrawLineActions() {
    add({
        ActionDrawLine::build(),
    });
}

void LC_ActionDescriptorRegistry::registerEditActions() {
    add({
        ActionEditCopy::build(),
        ActionEditCopyQuick::build(),
        ActionEditCut::build(),
        ActionEditCutQuick::build(),
        ActionEditPaste::build(),
        ActionEditRedo::build(),
        ActionEditUndo::build(),
        ActionEditPasteTransform::build(),
        ActionPasteToPoints::build(),
    });
}

void LC_ActionDescriptorRegistry::registerInfoActions() {
    add({
        ActionInfoPoint::build(),
        ActionInfoTotalLength::build(),
        ActionInfoAngle3Points::build(),
        ActionInfoDistEntity2Point::build(),
        ActionInfoDistPoint2Entity::build(),
        ActionInfoProperties::build(),
        ActionInfoAngle::build(),
        ActionInfoArea::build(),
        ActionInfoDistPoint2Point::build(),
    });
}

void LC_ActionDescriptorRegistry::registerMiscActions() {
    add({
        ActionDrawCenterMark::build(),
        ActionDrawCenterLine::build(),
        ActionDrawBoundingBox::build(),
        ActionDrawLineRadiant::build(),
    });
}

void LC_ActionDescriptorRegistry::registerModifyActions() {
    add({
        ActionModifyAttributes::build(),
        ActionModifyDeleteQuick::build(),
        ActionModifyTrimAmount::build(),
        ActionOrderBottom::build(),
        ActionOrderLower::build(),
        ActionOrderRaise::build(),
        ActionOrderTop::build(),
        ActionModifyRevertDirection::build(),
        ActionBlocksExplode::build(),
        ActionModifyBevel::build(),
        ActionModifyBreakDivide::build(),
        ActionModifyExplodeText::build(),
        ActionModifyRound::build(),
        ActionModifyStretch::build(),
        ActionModifyAlign::build(),
        ActionModifyAlignRef::build(),
        ActionModifyAlignOne::build(),
        ActionModifyDuplicate::build(),
        ActionModifyLineGap::build(),
        ActionModifyLineJoin::build(),
        ActionModifyCopy::build(),
        ActionModifyMove::build(),
        ActionModifyMirror::build(),
        ActionModifyRotate::build(),
        ActionModifyScale::build(),
        ActionModifyDelete::build(),
        ActionModifyCut::build(),
        ActionModifyEntity::build(),
        ActionModifyMoveRotate::build(),
        ActionModifyOffset::build(),
        ActionModifyRotateTwice::build(),
        ActionModifyTrim::build(),
        ActionModifyTrim2::build(),
    });
}

void LC_ActionDescriptorRegistry::registerPolygonActions() {
    add({
        ActionDrawLinePolygonCenCor::build(),
        ActionDrawLinePolygonCenTan::build(),
        ActionDrawLinePolygonCorCor::build(),
        ActionDrawLinePolygonSideSide::build(),
        ActionDrawStar::build(),
    });
}

void LC_ActionDescriptorRegistry::registerPolylineActions() {
    add({
        ActionPolylineArcsToLines::build(),
        ActionPolylineEquidistant::build(),
        ActionDrawPolyline::build(),
        ActionPolylineAdd::build(),
        ActionPolylineAppend::build(),
        ActionPolylineChangeSegmentType::build(),
        ActionPolylineDel::build(),
        ActionPolylineDelBetween::build(),
        ActionPolylineSegment::build(),
        ActionPolylineTrim::build(),
    });
}

void LC_ActionDescriptorRegistry::registerRectActions() {
    add({
        ActionDrawRectangle1Point::build(),
        ActionDrawRectangle2Points::build(),
        ActionDrawRectangle3Points::build(),
        ActionDrawLineRectangle::build(),
    });
}

void LC_ActionDescriptorRegistry::registerSelectionActions() {
    add({
        ActionDeselectAll::build(),
        ActionSelectAll::build(),
        ActionSelectContour::build(),
        ActionSelectGeneric::build(),
        ActionDeselectIntersected::build(),
        ActionSelectIntersected::build(),
        ActionSelectInvert::build(),
        ActionSelectLayer::build(),
        ActionSelectModeToggle::build(),
        ActionSelectPoints::build(),
        ActionSelectQuick::build(),
        ActionDeselectWindow::build(),
        ActionSelectWindow::build(),
        ActionSelectSingle::build(),
    });
}

void LC_ActionDescriptorRegistry::registerSplineActions() {
    add({
        ActionDrawSplineFromPolyline::build(),
        ActionDrawSpline::build(),
        ActionDrawSplinePoints::build(),
        ActionDrawSplinePointRemove::build(),
        ActionDrawSplinePointAdd::build(),
        ActionDrawSplinePointAppend::build(),
        ActionDrawSplineExplode::build(),
        ActionDrawSplinePointDelTwo::build(),
    });
}

void LC_ActionDescriptorRegistry::registerZoomActions() {
    add({
        ActionZoomAuto::build(),
        ActionZoomIn::build(),
        ActionZoomOut::build(),
        ActionZoomPrevious::build(),
        ActionZoomRedraw::build(),
        ActionZoomPan::build(),
        ActionZoomWindow::build(),
    });
}

void LC_ActionDescriptorRegistry::registerLayerActions() {
    add({
        ActionLayersExportSelected::build(),
        ActionLayersExportVisible::build(),
        ActionLayersAdd::build(),
        ActionLayersEdit::build(),
        ActionLayersDefreezeAll::build(),
        ActionLayersFreezeAll::build(),
        ActionLayersLockAll::build(),
        ActionLayersUnlockAll::build(),
        ActionLayersRemove::build(),
        ActionLayersToggleConstruction::build(),
        ActionLayersToggleLock::build(),
        ActionLayersTogglePrint::build(),
        ActionLayersToggleView::build(),
        ActionLayerEntityActivate::build(),
        ActionLayerEntityToggleConstruction::build(),
        ActionLayerEntityHideOthers::build(),
        ActionLayerEntityToggleLock::build(),
        ActionLayerEntityTogglePrint::build(),
        ActionLayerEntityToggleView::build(),
    });
}

void LC_ActionDescriptorRegistry::registerBlockActions() {
    add({
        ActionBlocksInsert::build(),
        ActionBlocksAdd::build(),
        ActionBlocksAttributes::build(),
        ActionBlocksCreate::build(),
        ActionBlocksEdit::build(),
        ActionBlocksDefreezeAll::build(),
        ActionBlocksFreezeAll::build(),
        ActionBlocksRemove::build(),
        ActionBlocksSave::build(),
        ActionBlocksToggleView::build(),
    });
}

void LC_ActionDescriptorRegistry::registerEntityInfoActions() {
    add({
        ActionInfoPickCoordinates::build(),
    });
}

void LC_ActionDescriptorRegistry::registerOptionsActions() {
    add({
        ActionOptionsDrawing::build(),
    });
}

void LC_ActionDescriptorRegistry::registerRelZeroActions() {
    add({
        ActionSetRelativeZero::build(),
    });
}

void LC_ActionDescriptorRegistry::registerUcsListActions() {
    add({
        ActionUCSSetByDimOrdinate::build(),
        ActionUCSSetWCS::build(),
        ActionUCSCreate::build(),
    });
}

void LC_ActionDescriptorRegistry::registerPenActions() {
    add({
        ActionPenApply::build(),
        ActionPenCopy::build(),
        ActionPenPick::build(),
        ActionPenPickResolved::build(),
        ActionPenSyncFromLayer::build(),
    });
}

void LC_ActionDescriptorRegistry::registerDimensionsActions() {
    add({
        ActionDimRegenerate::build(),
        ActionDimArc::build(),
        ActionDimOrdinate::build(),
        ActionDimOrdRebase::build(),
        ActionDimStyleApply::build(),
        ActionDimBaseline::build(),
        ActionDimContinue::build(),
        ActionGTDFCFrame::build(),
        ActionDimOrdByOriginSelect::build(),
        ActionDimAligned::build(),
        ActionDimAngular::build(),
        ActionDimDiametric::build(),
        ActionDimLeader::build(),
        ActionDimLinear::build(),
        ActionDimLinearHor::build(),
        ActionDimLinearVer::build(),
        ActionDimRadial::build(),
        ActionApplicationDimMeasuredValueCopy::build(),
        ActionApplicationDimMeasuredValueCopyFormatted::build(),
        ActionApplicationDimModify::build(),
        ActionApplicationDimStyles::build(),
    });
}

void LC_ActionDescriptorRegistry::registerPointActions() {
    add({
        ActionDrawPoint::build(),
        ActionDrawPointsLattice::build(),
        ActionDrawPointsLine::build(),
        ActionDrawPointsMiddle::build(),
    });
}

void LC_ActionDescriptorRegistry::registerCurveActions() {
    add({
        ActionDrawLineFreehand::build(),
        ActionDrawDual::build(),
        ActionDrawHyperbolaFoci2Points::build(),
        ActionDrawParabola4Points::build(),
        ActionDrawParabolaFocusDiretrix::build(),
    });
}

void LC_ActionDescriptorRegistry::registerLineActions() {
    add({
        ActionDrawSliceDivideLine::build(),
        ActionDrawSliceDivideCircle::build(),
        ActionDrawLineHorizontal::build(),
        ActionDrawLineVertical::build(),
        ActionDrawArcParallel::build(),
        ActionDrawCircleParallel::build(),
        ActionDrawLineParallel::build(),
        ActionDrawLineParallelThrough::build(),
        ActionDrawLineBisector::build(),
        ActionDrawLineTangent1::build(),
        ActionDrawLineTangent2::build(),
        ActionDrawLineOrthTan::build(),
        ActionDrawLineOrthogonal::build(),
        ActionDrawLineRelAngle::build(),
        ActionDrawSnakeLine::build(),
        ActionDrawSnakeLineX::build(),
        ActionDrawSnakeLineY::build(),
        ActionDrawLineFromPointToLine::build(),
        ActionDrawLineAngle::build(),
        ActionDrawLineAngleRel::build(),
        ActionDrawLineOrthogonalRel::build(),
    });
}

void LC_ActionDescriptorRegistry::registerPickActions() {
    add({
        ActionInteractivePickAngle::build(),
        ActionInteractivePickLength::build(),
        ActionInteractivePickPoint::build(),
        ActionInteractivePickPoint_X::build(),
        ActionInteractivePickPoint_Y::build(),
    });
}

void LC_ActionDescriptorRegistry::registerArcActions() {
    add({
        ActionDrawArc2PAngle::build(),
        ActionDrawArc2PHeight::build(),
        ActionDrawArc2PLength::build(),
        ActionDrawArc2PRadius::build(),
        ActionDrawArc3P::build(),
        ActionDrawArc::build(),
        ActionDrawArcAngleLen::build(),
        ActionDrawArcChord::build(),
        ActionDrawArcTangential::build(),
    });
}

void LC_ActionDescriptorRegistry::registerCircleActions() {
    add({
        ActionDrawCircle2Points::build(),
        ActionDrawCircle2PointsRadius::build(),
        ActionDrawCircle3Points::build(),
        ActionDrawCircleByArc::build(),
        ActionDrawCircleCenterPoint::build(),
        ActionDrawCircleCenterRadius::build(),
        ActionDrawCircleInscribe::build(),
        ActionDrawCircleTangental1Entity2Points::build(),
        ActionDrawCircleTangental2Entities1Point::build(),
        ActionDrawCircleTan2EntitiesRadius::build(),
        ActionDrawCircleTan3Entities::build(),
    });
}

void LC_ActionDescriptorRegistry::registerEllipseActions() {
    add({
        ActionDrawEllipse1Point::build(),
        ActionDrawEllipseArc1Point::build(),
        ActionDrawEllipse4Points::build(),
        ActionDrawEllipseArcAxis::build(),
        ActionDrawEllipseAxis::build(),
        ActionDrawEllipseCenter3Points::build(),
        ActionDrawEllipseFociPoint::build(),
        ActionDrawEllipseInscribe::build(),
    });
}

void LC_ActionDescriptorRegistry::registerHatchActions() {
    add({
        ActionDrawHatch::build(),
    });
}

void LC_ActionDescriptorRegistry::registerImageActions() {
    add({
        ActionDrawImage::build(),
    });
}

void LC_ActionDescriptorRegistry::registerTextActions() {
    add({
        ActionDrawMText::build(),
        ActionDrawText::build(),
    });
}

void LC_ActionDescriptorRegistry::registerSnapActions() {
    add({
        ActionSnapMiddleManual::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationFileActions() {
    add({
        ActionApplicationFileSave::build(),
        ActionApplicationBackupExport::build(),
        ActionApplicationBackupRestore::build(),
        ActionApplicationBlocksImport::build(),
        ActionApplicationFileCloseAll::build(),
        ActionApplicationFileExport::build(),
        ActionApplicationFileNew::build(),
        ActionApplicationFileNewTemplate::build(),
        ActionApplicationFileOpen::build(),
        ActionApplicationFilePrint::build(),
        ActionApplicationFilePrintPDF::build(),
        ActionApplicationFilePrintPreview::build(),
        ActionApplicationFileQuit::build(),
        ActionApplicationFileSaveAll::build(),
        ActionApplicationFileSaveAs::build(),
        ActionApplicationFileClose::build(),
        ActionApplicationFileExportMakerCam::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationHelpActions() {
    add({
        ActionApplicationHelpCommands::build(),
        ActionApplicationHelpShortcuts::build(),
        ActionApplicationHelpAbout::build(),
        ActionApplicationHelpDonate::build(),
        ActionApplicationHelpForum::build(),
        ActionApplicationHelpGitHub::build(),
        ActionApplicationHelpHome::build(),
        ActionApplicationHelpLicense::build(),
        ActionApplicationHelpManual::build(),
        ActionApplicationHelpReleases::build(),
        ActionApplicationHelpRequestFeature::build(),
        ActionApplicationHelpStyleSheets::build(),
        ActionApplicationHelpSubmitError::build(),
        ActionApplicationHelpWidgets::build(),
        ActionApplicationHelpWiki::build(),
        ActionApplicationHelpZulip::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationInfoCursorActions() {
    add({
        ActionApplicationEntityDescriptionInfo::build(),
        ActionApplicationInfoCursorAbs::build(),
        ActionApplicationInfoCursorCaughtEntity::build(),
        ActionApplicationInfoCursorEnable::build(),
        ActionApplicationInfoCursorPrompt::build(),
        ActionApplicationInfoCursorRel::build(),
        ActionApplicationInfoCursorSnap::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationLayoutActions() {
    add({
        ActionApplicationBottomDockAreaToggle::build(),
        ActionApplicationBottomTBAreaToggle::build(),
        ActionApplicationFloatingDockwidgetsToggle::build(),
        ActionApplicationLeftDockAreaToggle::build(),
        ActionApplicationLeftTBAreaToggle::build(),
        ActionApplicationRightDockAreaToggle::build(),
        ActionApplicationRightTBAreaToggle::build(),
        ActionApplicationTopDockAreaToggle::build(),
        ActionApplicationTopTBAreaToggle::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationNamedViewsActions() {
    add({
        ActionApplicationZoomViewRestore::build(),
        ActionApplicationZoomViewRestore1::build(),
        ActionApplicationZoomViewRestore2::build(),
        ActionApplicationZoomViewRestore3::build(),
        ActionApplicationZoomViewRestore4::build(),
        ActionApplicationZoomViewRestore5::build(),
        ActionApplicationZoomViewSave::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationOptionsActions() {
    add({
        ActionApplicationDeviceOptions::build(),
        ActionApplicationOptionsCustomization::build(),
        ActionApplicationOptionsDrafting::build(),
        ActionApplicationOptionsGeneral::build(),
        ActionApplicationOptionsStyling::build(),
        ActionApplicationReloadStyleSheet::build(),
        ActionApplicationShortcutsOptions::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationViewActions() {
    add({
        ActionApplicationFocusCommand::build(),
        ActionApplicationFocusOptions::build(),
        ActionApplicationFullscreen::build(),
        ActionApplicationMainMenu::build(),
        ActionApplicationViewAntialiasing::build(),
        ActionApplicationViewDraft::build(),
        ActionApplicationViewGrid::build(),
        ActionApplicationViewGridIsoLeft::build(),
        ActionApplicationViewGridIsoRight::build(),
        ActionApplicationViewGridIsoTop::build(),
        ActionApplicationViewGridOrtho::build(),
        ActionApplicationViewLinesDraft::build(),
        ActionApplicationViewStatusBar::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationWorkspacesActions() {
    add({
        ActionApplicationInvokeMenuCreator::build(),
        ActionApplicationInvokeToolbarCreator::build(),
        ActionApplicationLockWidgetCoordinatesToggle::build(),
        ActionApplicationLockWidgetRelZeroToggle::build(),
        ActionApplicationRedockWidgets::build(),
        ActionApplicationWorkspaceCreate::build(),
        ActionApplicationWorkspaceRemove::build(),
        ActionApplicationWorkspaceRestore::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationRelZeroActions() {
    add({
        ActionApplicationLockRelativeZero::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationRelativeInputActions() {
    add({
        ActionApplicationRelativeAddCircle::build(),
        ActionApplicationRelativeAddLine::build(),
        ActionApplicationRelativeAddPoint::build(),
        ActionApplicationRelativeInputAngle::build(),
        ActionApplicationRelativeInputDX::build(),
        ActionApplicationRelativeInputDY::build(),
        ActionApplicationRelativeInputLength::build(),
        ActionApplicationRelativeInputX::build(),
        ActionApplicationRelativeInputY::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationRestrictionActions() {
    add({
        ActionApplicationRestrictHorizontal::build(),
        ActionApplicationRestrictNothing::build(),
        ActionApplicationRestrictOrthogonal::build(),
        ActionApplicationRestrictVertical::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationSnapActions() {
    add({
        ActionApplicationSnapCenter::build(),
        ActionApplicationSnapDistance::build(),
        ActionApplicationSnapEnd::build(),
        ActionApplicationSnapEntity::build(),
        ActionApplicationSnapGrid::build(),
        ActionApplicationSnapIntersection::build(),
        ActionApplicationSnapMiddle::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationSnapExtrasActions() {
    add({
        ActionApplicationExclusiveSnapMode::build(),
        ActionApplicationSnapAngle::build(),
        ActionApplicationSnapFree::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationVisualSnapActions() {
    add({
        ActionApplicationSnapVisual::build(),
        ActionApplicationSnapVisualAngleSnap::build(),
        ActionApplicationSnapVisualAutoAddSnap::build(),
        ActionApplicationSnapVisualAutoAddSnapLast::build(),
        ActionApplicationSnapVisualDistanceTan::build(),
        ActionApplicationSnapVisualDynDistance::build(),
        ActionApplicationSnapVisualLock::build(),
        ActionApplicationSnapVisualRelAngleSnap::build(),
        ActionApplicationSnapVisualShowFarGuides::build(),
    });
}

void LC_ActionDescriptorRegistry::registerApplicationEditActions() {
    add({
        ActionApplicationEditKillAllActions::build(),
    });
}
