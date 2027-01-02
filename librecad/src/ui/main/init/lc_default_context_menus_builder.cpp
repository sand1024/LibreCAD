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

#include "lc_default_context_menus_builder.h"

#include "lc_action_application_dimension_descriptor.h"
#include "lc_action_application_edit_descriptor.h"
#include "lc_action_application_file_descriptor.h"
#include "lc_action_application_info_cursor_descriptor.h"
#include "lc_action_application_named_views_descriptor.h"
#include "lc_action_application_options_descriptor.h"
#include "lc_action_application_view_descriptor.h"
#include "lc_action_blocks_explode_descriptor.h"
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
#include "lc_action_draw_arc3_points_descriptor.h"
#include "lc_action_draw_arc_center_point_param_descriptor.h"
#include "lc_action_draw_arc_tangential_descriptor.h"
#include "lc_action_draw_bounding_box_descriptor.h"
#include "lc_action_draw_center_line_descriptor.h"
#include "lc_action_draw_center_mark_descriptor.h"
#include "lc_action_draw_circle2_points_descriptor.h"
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
#include "lc_action_draw_ellipse_inscribe_descriptor.h"
#include "lc_action_draw_hatch_descriptor.h"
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
#include "lc_action_draw_line_radiant_descriptor.h"
#include "lc_action_draw_line_rectangle_descriptor.h"
#include "lc_action_draw_line_rel_angle_descriptor.h"
#include "lc_action_draw_line_snake_descriptor.h"
#include "lc_action_draw_line_tangent1_descriptor.h"
#include "lc_action_draw_line_tangent2_descriptor.h"
#include "lc_action_draw_m_text_descriptor.h"
#include "lc_action_draw_points_lattice_descriptor.h"
#include "lc_action_draw_points_line_descriptor.h"
#include "lc_action_draw_polyline_descriptor.h"
#include "lc_action_draw_slice_divide_descriptor.h"
#include "lc_action_draw_spline_descriptor.h"
#include "lc_action_draw_spline_points_descriptor.h"
#include "lc_action_draw_text_descriptor.h"
#include "lc_action_edit_copy_paste_descriptor.h"
#include "lc_action_edit_paste_transform_descriptor.h"
#include "lc_action_edit_undo_redo_descriptor.h"
#include "lc_action_factory.h"
#include "lc_action_group_manager.h"
#include "lc_action_info3_points_angle_descriptor.h"
#include "lc_action_info_angle_descriptor.h"
#include "lc_action_info_area_descriptor.h"
#include "lc_action_info_dist_descriptor.h"
#include "lc_action_info_dist_point_to_entity_descriptor.h"
#include "lc_action_info_pick_coordinates_descriptor.h"
#include "lc_action_info_point_descriptor.h"
#include "lc_action_info_properties_descriptor.h"
#include "lc_action_info_total_length_descriptor.h"
#include "lc_action_layer_toggle_descriptor.h"
#include "lc_action_layers_freeze_all_descriptor.h"
#include "lc_action_modify_align_descriptor.h"
#include "lc_action_modify_align_ref_descriptor.h"
#include "lc_action_modify_align_single_descriptor.h"
#include "lc_action_modify_bevel_descriptor.h"
#include "lc_action_modify_break_divide_descriptor.h"
#include "lc_action_modify_cut_descriptor.h"
#include "lc_action_modify_delete_descriptor.h"
#include "lc_action_modify_duplicate_descriptor.h"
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
#include "lc_action_select_mode_toggle_descriptor.h"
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
#include "lc_action_ucs_by_dim_ordinate_descriptor.h"
#include "lc_action_ucs_create_descriptor.h"
#include "lc_action_zoom_auto_descriptor.h"
#include "lc_action_zoom_in_descriptor.h"
#include "lc_action_zoom_pan_descriptor.h"
#include "lc_action_zoom_previous_descriptor.h"
#include "lc_action_zoom_redraw_descriptor.h"
#include "lc_action_zoom_window_descriptor.h"
#include "lc_default_navigation_layout_builder.h"
#include "lc_group_names.h"

namespace {
    QList<ActionNode> toNodes(const QList<QString>& names) {
        QList<ActionNode> nodes;
        nodes.reserve(names.size());
        for (const auto& name : names) {
            nodes.append(ActionNode(name));
        }
        return nodes;
    }
}

ActionNode LC_DefaultContextMenusBuilder::makeSubMenu(const QString& title, const QString& groupNameForIcon,
                                                      const QList<ActionNode>& children, const LC_ActionGroupManager* agm) {
    const QString icon = (agm != nullptr) ? agm->iconPath(groupNameForIcon) : QString();
    return ActionNode(title, icon, children);
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonEntityHeader() {
    return {
        ActionNode(LC_ActionNames::MenuRecentActions),
        ActionNode(ActionApplicationEditKillAllActions::NAME),
        ActionNode(LC_GroupNames::Menu::EDIT, ":/icons/rename_active_block.lci", commonEditActions())
    };
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonGeometryTail(const LC_ActionGroupManager* agm) {
    return {
        makeSubMenu(tr("Modify Generic"), LC_GroupNames::MODIFY, commonModifyActions(), agm),
        makeSubMenu(tr("Align"), LC_GroupNames::ALIGN, commonAlignActions(), agm),
        makeSubMenu(tr("Order"), LC_GroupNames::ORDER, commonOrderActions(), agm),
        makeSubMenu(tr("Layers"), LC_GroupNames::LAYER, commonLayerActions(), agm),
        makeSubMenu(tr("Info"), LC_GroupNames::INFO, commonInfoActions(), agm),
        ActionNode(ActionInfoProperties::NAME)
    };
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonDimensionTail(const LC_ActionGroupManager* agm) {
    return {
        makeSubMenu(tr("Align"), LC_GroupNames::ALIGN, commonAlignActions(), agm),
        makeSubMenu(tr("Order"), LC_GroupNames::ORDER, commonOrderActions(), agm),
        makeSubMenu(tr("Layers"), LC_GroupNames::LAYER, commonLayerActions(), agm),
        makeSubMenu(tr("Info"), LC_GroupNames::INFO, commonInfoActions(), agm),
        ActionNode(ActionInfoProperties::NAME)
    };
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonExtendedFooter() {
    return {
        ActionNode("-"),
        ActionNode(LC_GroupNames::Menu::VIEW, ":/icons/zoom_in.lci", commonViewActions()),
        ActionNode(LC_GroupNames::Menu::FILES, ":/icons/save.lci", commonFileActions()),
        ActionNode(LC_ActionNames::MenuWorkspacesRescue),
        ActionNode(LC_GroupNames::Menu::OPTIONS, ":/icons/settings.lci", commonOptionActions())
    };
}

ContextMenuDef LC_DefaultContextMenusBuilder::assembleGeometryMenu(const QString& title, const LC_MenuActivator& activator,
                                                                   const QList<ActionNode>& specificNodes,
                                                                   const LC_ActionGroupManager* agm) {
    QList<ActionNode> nodes = commonEntityHeader();
    nodes.append(specificNodes);
    nodes.append(commonGeometryTail(agm));
    return ContextMenuDef(title, activator, nodes, true);
}

ContextMenuDef LC_DefaultContextMenusBuilder::assembleDimensionMenu(const QString& title, const LC_MenuActivator& activator,
                                                                    const QList<ActionNode>& specificNodes,
                                                                    const LC_ActionGroupManager* agm) {
    QList<ActionNode> nodes = commonEntityHeader();
    nodes.append(specificNodes);
    nodes.append(commonDimensionTail(agm));
    return ContextMenuDef(title, activator, nodes, true);
}

ContextMenuDef LC_DefaultContextMenusBuilder::extendEntityMenu(const ContextMenuDef& compactDef) {
    ContextMenuDef ext = compactDef;
    ext.nodes.clear();

    ext.nodes.append(ActionNode(LC_ActionNames::MenuRecentActions));
    ext.nodes.append(ActionNode(ActionApplicationEditKillAllActions::NAME));
    ext.nodes.append(ActionNode(LC_GroupNames::Menu::SELECT, ":/icons/select.lci", commonSelectActions()));
    ext.nodes.append(ActionNode(LC_GroupNames::Menu::EDIT, ":/icons/rename_active_block.lci", commonEditActions()));

    for (const auto& node : compactDef.nodes) {
        if (node.actionName == LC_ActionNames::MenuRecentActions || node.actionName == ActionApplicationEditKillAllActions::NAME || node.actionName == LC_GroupNames::Menu::EDIT ||
            node.groupTitle == LC_GroupNames::Menu::EDIT) {
            continue;
        }
        ext.nodes.append(node);
    }

    ext.nodes.append(commonExtendedFooter());
    return ext;
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuEmptySpace(const LC_ActionFactory* af, const LC_ActionGroupManager* agm) {
    Q_UNUSED(af);
    return {
        tr("Empty Space (Right-Click)"),
        {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, false, RS2::EntityUnknown},
        {
            LC_ActionNames::MenuRecentActions,
            ActionApplicationEditKillAllActions::NAME,
            makeSubMenu(tr("Select"), LC_GroupNames::SELECT, commonSelectActions(), agm),
            makeSubMenu(tr("Edit"), LC_GroupNames::EDIT, commonEditActions(), agm),
            {
                LC_GroupNames::Menu::DRAW,
                ":/icons/line_2p.lci",
                {
                    makeSubMenu(tr("Line"), LC_GroupNames::LINE, {
                                    ActionDrawLine::NAME,
                                    ActionDrawLineAngle::NAME,
                                    ActionDrawLineHorizontal::NAME,
                                    ActionDrawLineVertical::NAME,
                                    ActionDrawLineParallel::NAME
                                }, agm),
                    makeSubMenu(tr("Circle"), LC_GroupNames::CIRCLE, {
                        ActionDrawCircleCenterPoint::NAME,
                        ActionDrawCircle2Points::NAME,
                        ActionDrawCircleCenterRadius::NAME,
                        ActionDrawCircle3Points::NAME
                    }, agm),
                    makeSubMenu(tr("Arc"), LC_GroupNames::CURVE, {
                        ActionDrawArc::NAME,
                        ActionDrawArc3P::NAME,
                        ActionDrawArcTangential::NAME
                        }, agm),
                    makeSubMenu(tr("Polyline"), LC_GroupNames::POLYLINE, {
                        ActionDrawPolyline::NAME,
                        ActionPolylineAdd::NAME,
                        ActionPolylineAppend::NAME,
                        ActionPolylineTrim::NAME
                    }, agm),
                    makeSubMenu(tr("Spline"), LC_GroupNames::SPLINE,{
                        ActionDrawSpline::NAME,
                        ActionDrawSplinePoints::NAME
                    }, agm),
                    makeSubMenu(tr("Polygon"), LC_GroupNames::SHAPE, {
                        ActionDrawLineRectangle::NAME,
                        ActionDrawLinePolygonCenCor::NAME
                    }, agm),
                    makeSubMenu(tr("Other"), LC_GroupNames::OTHER, {
                         ActionDrawText::NAME,
                         ActionDrawMText::NAME,
                         ActionDrawHatch::NAME,
                         ActionDrawImage::NAME
                    }, agm)
                }
            },
            makeSubMenu(tr("Modify"), LC_GroupNames::MODIFY, commonModifyActions(), agm),
            makeSubMenu(tr("Align"), LC_GroupNames::ALIGN, commonAlignActions(), agm),
            makeSubMenu(tr("Order"), LC_GroupNames::ORDER, commonOrderActions(), agm),
            makeSubMenu(tr("Layers"), LC_GroupNames::LAYER, {
                ActionLayersDefreezeAll::NAME
            }, agm),
            makeSubMenu(tr("Info"), LC_GroupNames::INFO, commonInfoActions(), agm),
            "-",
            makeSubMenu(tr("View"), LC_GroupNames::VIEW, commonViewActions(), agm),
            makeSubMenu(tr("File"), LC_GroupNames::FILES, commonFileActions(), agm),
            LC_ActionNames::MenuWorkspacesRescue,
            makeSubMenu(tr("Options"), LC_GroupNames::OPTIONS, commonOptionActions(), agm)
        }
    };
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuEmptySpaceExtended(const LC_ActionFactory* af, const LC_ActionGroupManager* agm) {
    QList<ActionNode> lineNodes =  toNodes(af->lineActions);
    QList<ActionNode> polyNodes = toNodes(af->polylineActions);
    QList<ActionNode> pointNodes = toNodes(af->pointActions);
    QList<ActionNode> circleNodes =  toNodes(af->circleActions);
    QList<ActionNode> curveNodes =  toNodes(af->curveActions);
    QList<ActionNode> shapeNodes = toNodes(af->shapeActions);
    QList<ActionNode> splineNodes = toNodes(af->splineActions);
    QList<ActionNode> ellipseNodes = toNodes(af->ellipseActions);
    QList<ActionNode> otherNodes = toNodes(af->otherDrawingActions);
    QList<ActionNode> modifyNodes = toNodes(af->modifyActions);
    QList<ActionNode> dimNodes = toNodes(af->dimensionActions);

    return {
        tr("Empty Space (Right-Click)"),
        {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, false, RS2::EntityUnknown},
        {
            LC_ActionNames::MenuRecentActions,
            ActionApplicationEditKillAllActions::NAME,
            makeSubMenu(tr("Select"), LC_GroupNames::SELECT, commonSelectActions(), agm),
            makeSubMenu(tr("Edit"), LC_GroupNames::EDIT, commonEditActions(), agm),
            {
                LC_GroupNames::Menu::DRAW,
                ":/icons/line_2p.lci",
                {
                    makeSubMenu(tr("Line"), LC_GroupNames::LINE, lineNodes, agm),
                    makeSubMenu(tr("Polyline"), LC_GroupNames::POLYLINE, polyNodes, agm),
                    makeSubMenu(tr("Point"), LC_GroupNames::POINT, pointNodes, agm),
                    makeSubMenu(tr("Circle"), LC_GroupNames::CIRCLE, circleNodes, agm),
                    makeSubMenu(tr("Arc"), LC_GroupNames::CURVE, curveNodes, agm),
                    makeSubMenu(tr("Polygon"), LC_GroupNames::SHAPE, shapeNodes, agm),
                    makeSubMenu(tr("Spline"), LC_GroupNames::SPLINE, splineNodes, agm),
                    makeSubMenu(tr("Ellipse"), LC_GroupNames::ELLIPSE, ellipseNodes, agm),
                    makeSubMenu(tr("Other"), LC_GroupNames::OTHER, otherNodes, agm)
                }
            },
            makeSubMenu(tr("Modify"), LC_GroupNames::MODIFY, modifyNodes, agm),
            makeSubMenu(tr("Dimensions"), LC_GroupNames::DIMENSION, dimNodes, agm),
            makeSubMenu(tr("Align"), LC_GroupNames::ALIGN, commonAlignActions(), agm),
            makeSubMenu(tr("Order"), LC_GroupNames::ORDER, commonOrderActions(), agm),
            makeSubMenu(tr("Layers"), LC_GroupNames::LAYER, {{ActionLayersDefreezeAll::NAME}}, agm),
            makeSubMenu(tr("Info"), LC_GroupNames::INFO, commonInfoActions(), agm),
            "-",
            makeSubMenu(tr("View"), LC_GroupNames::VIEW, commonViewActions(), agm),
            makeSubMenu(tr("File"), LC_GroupNames::FILES, commonFileActions(), agm),
            LC_ActionNames::MenuWorkspacesRescue,
            makeSubMenu(tr("Options"), LC_GroupNames::OPTIONS, commonOptionActions(), agm)
        }
    };
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuAnyEntity(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Any Entity Fallback (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityUnknown}, {}, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuArc(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Arc (Right-Click)"), {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityArc}, {
                                    makeSubMenu(tr("Modify Arc"), LC_GroupNames::MODIFY, {
                                                    ActionDrawSliceDivideCircle::NAME,
                                                    ActionModifyBreakDivide::NAME,
                                                    ActionModifyCut::NAME,
                                                    ActionModifyTrimAmount::NAME,
                                                    ActionModifyTrim::NAME,
                                                    ActionModifyTrim2::NAME,
                                                    ActionModifyOffset::NAME,
                                                    ActionModifyRevertDirection::NAME,
                                                    "-",
                                                    ActionModifyRound::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Circle"), LC_GroupNames::CIRCLE, {
                                                    ActionDrawCircleByArc::NAME,
                                                    ActionDrawCircleTangental1Entity2Points::NAME,
                                                    ActionDrawCircleTan2EntitiesRadius::NAME,
                                                    ActionDrawCircleTangental2Entities1Point::NAME,
                                                    ActionDrawCircleTan3Entities::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Line"), LC_GroupNames::LINE, {
                                                    ActionDrawLineOrthTan::NAME,
                                                    ActionDrawLineTangent1::NAME,
                                                    ActionDrawLineTangent2::NAME,
                                                    ActionDrawLineOrthogonal::NAME,
                                                    ActionDrawLineRelAngle::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Other"), LC_GroupNames::OTHER, {
                                                    ActionDrawArcTangential::NAME,
                                                    ActionDrawCenterMark::NAME,
                                                    ActionDrawCircleParallel::NAME,
                                                    ActionDrawLineParallelThrough::NAME,
                                                    ActionDrawBoundingBox::NAME,
                                                    ActionPolylineSegment::NAME
                                                }, agm),
                                    makeSubMenu(tr("Dimensions"), LC_GroupNames::DIMENSION, {
                                                    ActionDimRadial::NAME,
                                                    ActionDimDiametric::NAME,
                                                    ActionDimArc::NAME,
                                                    ActionDimLeader::NAME,
                                                    ActionDimOrdinate::NAME,
                                                    "-",
                                                    ActionApplicationDimStyles::NAME
                                                }, agm)
                                }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuPolyline(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Polyline (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityPolyline}, {
                                    makeSubMenu(tr("Modify Polyline"), LC_GroupNames::MODIFY, {
                                                    ActionPolylineAdd::NAME,
                                                    ActionPolylineAppend::NAME,
                                                    ActionPolylineDel::NAME,
                                                    ActionPolylineDelBetween::NAME,
                                                    ActionPolylineTrim::NAME,
                                                    ActionPolylineChangeSegmentType::NAME,
                                                    ActionPolylineArcsToLines::NAME,
                                                    ActionPolylineSegment::NAME,
                                                    ActionPolylineEquidistant::NAME,
                                                    ActionBlocksExplode::NAME,
                                                    ActionModifyRevertDirection::NAME,
                                                    ActionModifyOffset::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Line"), LC_GroupNames::LINE, {
                                                    ActionDrawLineBisector::NAME,
                                                    ActionDrawLineOrthTan::NAME,
                                                    ActionDrawLineTangent1::NAME,
                                                    ActionDrawLineTangent2::NAME,
                                                    ActionDrawLineOrthogonal::NAME,
                                                    ActionDrawLineRelAngle::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Other"), LC_GroupNames::OTHER, {
                                                    ActionPolylineEquidistant::NAME,
                                                    ActionDrawLineParallelThrough::NAME,
                                                    ActionDrawSplineFromPolyline::NAME,
                                                    ActionDrawBoundingBox::NAME
                                                }, agm),
                                    makeSubMenu(tr("Dimensions"), LC_GroupNames::DIMENSION, {
                                                    ActionDimAligned::NAME,
                                                    ActionDimLinear::NAME,
                                                    ActionDimLinearHor::NAME,
                                                    ActionDimLinearVer::NAME,
                                                    ActionDimAngular::NAME,
                                                    ActionDimLeader::NAME,
                                                    ActionDimOrdinate::NAME,
                                                    "-",
                                                    ActionApplicationDimStyles::NAME
                                                }, agm)
                                }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuSpline(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Spline (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntitySpline}, {
                                    makeSubMenu(tr("Modify Spline"), LC_GroupNames::MODIFY, {
                                                    ActionDrawSplinePointAdd::NAME,
                                                    ActionDrawSplinePointAppend::NAME,
                                                    ActionDrawSplinePointRemove::NAME,
                                                    ActionDrawSplineExplode::NAME,
                                                    ActionDrawSplinePointDelTwo::NAME,
                                                    ActionBlocksExplode::NAME,
                                                    ActionModifyRevertDirection::NAME
                                                }, agm)
                                }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuSplinePoints(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Spline by Points (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntitySplinePoints}, {
                                    makeSubMenu(tr("Modify Spline Points"), LC_GroupNames::MODIFY, {
                                                    ActionDrawSplinePointAdd::NAME,
                                                    ActionDrawSplinePointAppend::NAME,
                                                    ActionDrawSplinePointRemove::NAME,
                                                    ActionDrawSplineExplode::NAME,
                                                    ActionDrawSplinePointDelTwo::NAME,
                                                    ActionModifyCut::NAME,
                                                    ActionModifyRevertDirection::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Other"), LC_GroupNames::OTHER, {{ActionDrawLineTangent1::NAME}, {ActionDrawBoundingBox::NAME}}, agm)
                                }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuEllipse(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Ellipse (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityEllipse}, {
                                    ActionModifyCut::NAME,
                                    ActionModifyRound::NAME,
                                    makeSubMenu(tr("Draw Line"), LC_GroupNames::LINE, {
                                                    ActionDrawLineOrthTan::NAME,
                                                    ActionDrawLineOrthogonal::NAME,
                                                    ActionDrawLineTangent1::NAME,
                                                    ActionDrawLineTangent2::NAME,
                                                    ActionDrawLineRelAngle::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Other"), LC_GroupNames::OTHER, {
                                                    ActionDrawCenterMark::NAME,
                                                    ActionDrawBoundingBox::NAME,
                                                    ActionDrawArcTangential::NAME,
                                                    ActionModifyRevertDirection::NAME
                                                }, agm)
                                }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuPoint(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Point (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityPoint}, {
                                    ActionSelectPoints::NAME,
                                    ActionPasteToPoints::NAME,
                                    ActionDrawPointsMiddle::NAME,
                                    ActionDrawPointsLine::NAME,
                                    ActionDrawPointsLattice::NAME
                                }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuParabola(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Parabola (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityParabola}, {
                                    ActionDrawLineOrthTan::NAME,
                                    ActionDrawLineTangent1::NAME,
                                    ActionDrawLineTangent2::NAME,
                                    ActionModifyCut::NAME,
                                    ActionDrawBoundingBox::NAME
                                }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuText(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Text (Right-Click)"), {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityText},
                                {ActionNode(ActionModifyExplodeText::NAME), ActionNode(ActionBlocksExplode::NAME), ActionNode(ActionDrawBoundingBox::NAME)}, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuMText(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("MText (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityMText}, {
                                    ActionModifyExplodeText::NAME,
                                    ActionBlocksExplode::NAME,
                                    ActionDrawBoundingBox::NAME
                                }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuInsert(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Block Insert (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityInsert}, {
                                    LC_ActionNames::ActionEditBlock,
                                    ActionInfoProperties::NAME,
                                    ActionBlocksExplode::NAME
                                }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuImage(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Image (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityImage}, {}, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuHatch(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Hatch (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityHatch}, {}, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuDimAligned(const LC_ActionGroupManager* agm) {
    return assembleDimensionMenu(tr("Dimension Aligned (Right-Click)"),
                                 {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityDimAligned}, {
                                     ActionDimStyleApply::NAME,
                                     ActionDimBaseline::NAME,
                                     ActionDimContinue::NAME,
                                     ActionDimRegenerate::NAME,
                                     "-",
                                     ActionApplicationDimMeasuredValueCopy::NAME,
                                     ActionApplicationDimMeasuredValueCopyFormatted::NAME,
                                     "-",
                                     ActionApplicationDimStyles::NAME,
                                     "-",
                                     ActionInfoProperties::NAME
                                 }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuDimRadial(const LC_ActionGroupManager* agm) {
    return assembleDimensionMenu(tr("Dimension Radial (Right-Click)"),
                                 {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityDimRadial}, {
                                     ActionDimStyleApply::NAME,
                                     ActionDimRegenerate::NAME,
                                     "-",
                                     ActionApplicationDimMeasuredValueCopy::NAME,
                                     ActionApplicationDimMeasuredValueCopyFormatted::NAME,
                                     "-",
                                     ActionApplicationDimStyles::NAME,
                                     "-",
                                     ActionInfoProperties::NAME
                                 }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuDimDiametric(const LC_ActionGroupManager* agm) {
    return assembleDimensionMenu(tr("Dimension Diametric (Right-Click)"),
                                 {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityDimDiametric}, {
                                     ActionDimStyleApply::NAME,
                                     ActionDimRegenerate::NAME,
                                     "-",
                                     ActionApplicationDimMeasuredValueCopy::NAME,
                                     ActionApplicationDimMeasuredValueCopyFormatted::NAME,
                                     "-",
                                     ActionApplicationDimStyles::NAME,
                                     "-",
                                     ActionInfoProperties::NAME
                                 }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuDimArc(const LC_ActionGroupManager* agm) {
    return assembleDimensionMenu(tr("Dimension Arc (Right-Click)"),
                                 {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityDimArc}, {
                                     ActionDimStyleApply::NAME,
                                     ActionDimRegenerate::NAME,
                                     "-",
                                     ActionApplicationDimMeasuredValueCopy::NAME,
                                     ActionApplicationDimMeasuredValueCopyFormatted::NAME,
                                     "-",
                                     ActionApplicationDimStyles::NAME,
                                     "-",
                                     ActionInfoProperties::NAME
                                 }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuDimOrdinate(const LC_ActionGroupManager* agm) {
    return assembleDimensionMenu(tr("Dimension Ordinate (Right-Click)"),
                                 {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityDimOrdinate}, {
                                     ActionDimStyleApply::NAME,
                                     ActionDimOrdByOriginSelect::NAME,
                                     ActionDimOrdRebase::NAME,
                                     ActionUCSSetByDimOrdinate::NAME,
                                     ActionDimRegenerate::NAME,
                                     "-",
                                     ActionApplicationDimMeasuredValueCopy::NAME,
                                     ActionApplicationDimMeasuredValueCopyFormatted::NAME,
                                     "-",
                                     ActionApplicationDimStyles::NAME,
                                     "-",
                                     ActionInfoProperties::NAME
                                 }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuDimLeader(const LC_ActionGroupManager* agm) {
    return assembleDimensionMenu(tr("Dimension Leader (Right-Click)"),
                                 {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityDimLeader}, {
                                     ActionDimStyleApply::NAME,
                                     ActionDimRegenerate::NAME,
                                     "-",
                                     ActionApplicationDimStyles::NAME,
                                     "-",
                                     ActionInfoProperties::NAME
                                 }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuAutoZoom() {
    return {
        tr("AutoZoom (Middle Double-Click)"),
        {LC_MenuActivator::MIDDLE, LC_MenuActivator::DBL_CLICK, false, RS2::EntityUnknown},
        {ActionNode(ActionZoomAuto::NAME)}
    };
}

bool LC_DefaultContextMenusBuilder::isBuiltInContextMenu(const ContextMenuDef& menuDef) {
    return menuDef.isBuiltIn;
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuLine(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Line (Right-Click)"), {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityLine},
                                {
                                    makeSubMenu(tr("Modify Line"), LC_GroupNames::MODIFY, {
                                                    ActionDrawSliceDivideLine::NAME,
                                                    ActionModifyCut::NAME,
                                                    ActionModifyBreakDivide::NAME,
                                                    ActionModifyTrimAmount::NAME,
                                                    ActionModifyLineJoin::NAME,
                                                    ActionModifyTrim::NAME,
                                                    ActionModifyTrim2::NAME,
                                                    ActionModifyLineGap::NAME,
                                                    ActionModifyOffset::NAME,
                                                    ActionModifyRevertDirection::NAME,
                                                    "-",
                                                    ActionModifyRound::NAME,
                                                    ActionModifyBevel::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Line"), LC_GroupNames::LINE, {
                                                    ActionDrawLineParallelThrough::NAME,
                                                    ActionDrawLineOrthogonalRel::NAME,
                                                    ActionDrawLineOrthogonal::NAME,
                                                    ActionDrawLineParallel::NAME,
                                                    ActionDrawSnakeLine::NAME,
                                                    ActionDrawLineRelAngle::NAME,
                                                    ActionDrawLineAngleRel::NAME,
                                                    ActionDrawLineOrthTan::NAME,
                                                    ActionDrawLineBisector::NAME,
                                                    ActionDrawLineFreehand::NAME,
                                                    ActionDrawCenterLine::NAME,
                                                    ActionDrawLineFromPointToLine::NAME,
                                                    ActionDrawLineRadiant::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Circle"), LC_GroupNames::CIRCLE, {
                                                    ActionDrawCircleTangental1Entity2Points::NAME,
                                                    ActionDrawCircleTan2EntitiesRadius::NAME,
                                                    ActionDrawCircleTangental2Entities1Point::NAME,
                                                    ActionDrawCircleTan3Entities::NAME,
                                                    ActionDrawCircleInscribe::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Other"), LC_GroupNames::OTHER, {
                                                    ActionDrawArcTangential::NAME,
                                                    ActionDrawEllipseInscribe::NAME,
                                                    ActionDrawBoundingBox::NAME,
                                                    ActionPolylineSegment::NAME
                                                }, agm),
                                    makeSubMenu(tr("Dimensions"), LC_GroupNames::DIMENSION, {
                                                    ActionDimAligned::NAME,
                                                    ActionDimLinear::NAME,
                                                    ActionDimLinearHor::NAME,
                                                    ActionDimLinearVer::NAME,
                                                    ActionDimAngular::NAME,
                                                    ActionDimLeader::NAME,
                                                    ActionDimOrdinate::NAME,
                                                    "-",
                                                    ActionApplicationDimStyles::NAME
                                                }, agm)
                                }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuCircle(const LC_ActionGroupManager* agm) {
    return assembleGeometryMenu(tr("Circle (Right-Click)"),
                                {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityCircle}, {
                                    makeSubMenu(tr("Modify Circle"), LC_GroupNames::MODIFY, {
                                                    ActionDrawSliceDivideCircle::NAME,
                                                    ActionModifyBreakDivide::NAME,
                                                    ActionModifyCut::NAME,
                                                    ActionModifyTrim::NAME,
                                                    ActionModifyTrim2::NAME,
                                                    ActionModifyOffset::NAME,
                                                    "-",
                                                    ActionModifyRound::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Circle"), LC_GroupNames::CIRCLE, {
                                                    ActionDrawCircleTangental1Entity2Points::NAME,
                                                    ActionDrawCircleTan2EntitiesRadius::NAME,
                                                    ActionDrawCircleTangental2Entities1Point::NAME,
                                                    ActionDrawCircleTan3Entities::NAME,
                                                    ActionDrawCircleParallel::NAME,
                                                    ActionDrawLineParallelThrough::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Line"), LC_GroupNames::LINE, {
                                                    ActionDrawLineOrthTan::NAME,
                                                    ActionDrawLineTangent1::NAME,
                                                    ActionDrawLineTangent2::NAME,
                                                    ActionDrawLineRelAngle::NAME,
                                                    ActionDrawLineOrthogonal::NAME
                                                }, agm),
                                    makeSubMenu(tr("Draw Other"), LC_GroupNames::OTHER, {
                                                    ActionDrawCenterMark::NAME,
                                                    ActionDrawBoundingBox::NAME
                                                },agm),
                                    makeSubMenu(tr("Dimensions"), LC_GroupNames::DIMENSION, {
                                                    ActionDimRadial::NAME,
                                                    ActionDimDiametric::NAME,
                                                    ActionDimLeader::NAME,
                                                    ActionDimOrdinate::NAME,
                                                    "-",
                                                    ActionApplicationDimStyles::NAME
                                                }, agm)
                                }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuDimLinear(const LC_ActionGroupManager* agm) {
    return assembleDimensionMenu(tr("Dimension Linear (Right-Click)"),
                                 {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityDimLinear}, {
                                     ActionDimStyleApply::NAME,
                                     ActionDimBaseline::NAME,
                                     ActionDimContinue::NAME,
                                     ActionDimRegenerate::NAME,
                                     "-",
                                     ActionApplicationDimStyles::NAME,
                                     "-",
                                     ActionApplicationDimMeasuredValueCopy::NAME,
                                     ActionApplicationDimMeasuredValueCopyFormatted::NAME,
                                     "-",
                                     ActionInfoProperties::NAME
                                 }, agm);
}

ContextMenuDef LC_DefaultContextMenusBuilder::menuDimAngular(const LC_ActionGroupManager* agm) {
    return assembleDimensionMenu(tr("Dimension Angular (Right-Click)"),
                                 {LC_MenuActivator::RIGHT, LC_MenuActivator::CLICK_RELEASE, true, RS2::EntityDimAngular}, {
                                     ActionDimStyleApply::NAME,
                                     ActionDimBaseline::NAME,
                                     ActionDimContinue::NAME,
                                     ActionDimRegenerate::NAME,
                                     "-",
                                     ActionApplicationDimMeasuredValueCopy::NAME,
                                     ActionApplicationDimMeasuredValueCopyFormatted::NAME,
                                     "-",
                                     ActionApplicationDimStyles::NAME,
                                     "-",
                                     ActionInfoProperties::NAME
                                 }, agm);
}

ContextMenusConfig LC_DefaultContextMenusBuilder::createDefaultConfig(const LC_ActionFactory* af, const LC_ActionGroupManager* agm) {
    ContextMenusConfig config;
    config.name = tr("Default - Compact");
    config.menus = {
        menuEmptySpace(af, agm),
        menuAnyEntity(agm),
        menuLine(agm),
        menuCircle(agm),
        menuArc(agm),
        menuPolyline(agm),
        menuSpline(agm),
        menuSplinePoints(agm),
        menuEllipse(agm),
        menuPoint(agm),
        menuParabola(agm),
        menuText(agm),
        menuMText(agm),
        menuInsert(agm),
        menuImage(agm),
        menuHatch(agm),
        menuDimLinear(agm),
        menuDimAligned(agm),
        menuDimRadial(agm),
        menuDimDiametric(agm),
        menuDimArc(agm),
        menuDimOrdinate(agm),
        menuDimLeader(agm),
        menuDimAngular(agm),
        menuAutoZoom()
    };
    for (auto& m : config.menus) {
        if (m.name != tr("AutoZoom (Middle Double-Click)")) {
            m.isBuiltIn = true;
        }
    }
    return config;
}

ContextMenusConfig LC_DefaultContextMenusBuilder::createExtendedConfig(const LC_ActionFactory* af, const LC_ActionGroupManager* agm) {
    ContextMenusConfig config;
    config.name = tr("Default - Extended");
    config.menus = {
        menuEmptySpaceExtended(af, agm),
        extendEntityMenu(menuAnyEntity(agm)),
        extendEntityMenu(menuLine(agm)),
        extendEntityMenu(menuCircle(agm)),
        extendEntityMenu(menuArc(agm)),
        extendEntityMenu(menuPolyline(agm)),
        extendEntityMenu(menuSpline(agm)),
        extendEntityMenu(menuSplinePoints(agm)),
        extendEntityMenu(menuEllipse(agm)),
        extendEntityMenu(menuPoint(agm)),
        extendEntityMenu(menuParabola(agm)),
        extendEntityMenu(menuText(agm)),
        extendEntityMenu(menuMText(agm)),
        extendEntityMenu(menuInsert(agm)),
        extendEntityMenu(menuImage(agm)),
        extendEntityMenu(menuHatch(agm)),
        extendEntityMenu(menuDimLinear(agm)),
        extendEntityMenu(menuDimAligned(agm)),
        extendEntityMenu(menuDimRadial(agm)),
        extendEntityMenu(menuDimDiametric(agm)),
        extendEntityMenu(menuDimArc(agm)),
        extendEntityMenu(menuDimOrdinate(agm)),
        extendEntityMenu(menuDimLeader(agm)),
        extendEntityMenu(menuDimAngular(agm)),
        menuAutoZoom()
    };
    for (auto& m : config.menus) {
        if (m.name != tr("AutoZoom (Middle Double-Click)")) {
            m.isBuiltIn = true;
        }
    }
    return config;
}

// ------

QList<ActionNode> LC_DefaultContextMenusBuilder::commonEditActions() {
    return {
        ActionEditUndo::NAME,
        ActionEditRedo::NAME,
        "-",
        ActionEditCopy::NAME,
        ActionEditCopyQuick::NAME,
        "-",
        ActionEditPaste::NAME,
        ActionEditPasteTransform::NAME,
        ActionPasteToPoints::NAME,
        "-",
        ActionEditCut::NAME,
        ActionEditCutQuick::NAME,
        "-",
        ActionPenPick::NAME,
        ActionPenPickResolved::NAME,
        ActionPenApply::NAME,
        ActionPenCopy::NAME
    };
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonSelectActions() {
    return {
        ActionSelectSingle::NAME,
        ActionSelectContour::NAME,
        ActionSelectIntersected::NAME,
        ActionDeselectIntersected::NAME,
        ActionSelectLayer::NAME,
        ActionSelectPoints::NAME,
        ActionSelectWindow::NAME,
        ActionDeselectWindow::NAME,
        ActionSelectAll::NAME,
        ActionDeselectAll::NAME,
        ActionSelectInvert::NAME,
        ActionSelectQuick::NAME,
        ActionSelectModeToggle::NAME
    };
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonModifyActions() {
    return {
        ActionModifyMove::NAME,
        ActionModifyCopy::NAME,
        ActionModifyDuplicate::NAME,
        ActionModifyRotate::NAME,
        ActionModifyMirror::NAME,
        ActionModifyScale::NAME,
        ActionModifyStretch::NAME,
        ActionModifyMoveRotate::NAME,
        ActionModifyRotateTwice::NAME,
        "-",
        ActionModifyDelete::NAME,
        ActionInfoProperties::NAME
    };
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonAlignActions() {
    return {{ActionModifyAlign::NAME}, {ActionModifyAlignOne::NAME}, {ActionModifyAlignRef::NAME}};
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonOrderActions() {
    return {
        ActionOrderBottom::NAME,
        ActionOrderLower::NAME,
        "-",
        ActionOrderTop::NAME,
        ActionOrderRaise::NAME
    };
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonLayerActions() {
    return {
        LC_ActionNames::ActionEntityLayerActivate,
        ActionLayerEntityToggleView::NAME,
        ActionLayerEntityToggleLock::NAME,
        ActionLayerEntityTogglePrint::NAME,
        ActionLayerEntityToggleConstruction::NAME,
        ActionLayerEntityHideOthers::NAME,
        ActionLayersDefreezeAll::NAME
    };
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonInfoActions() {
    return {
        ActionInfoProperties::NAME,
        ActionInfoPoint::NAME,
        ActionInfoDistEntity2Point::NAME,
        ActionInfoDistPoint2Point::NAME,
        ActionInfoDistPoint2Entity::NAME,
        ActionInfoAngle::NAME,
        ActionInfoAngle3Points::NAME,
        ActionInfoTotalLength::NAME,
        ActionInfoArea::NAME,
        ActionInfoPickCoordinates::NAME,
        "-",
        ActionApplicationEntityDescriptionInfo::NAME
    };
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonViewActions() {
    return {
        ActionApplicationFullscreen::NAME,
        ActionApplicationViewGrid::NAME,
        ActionApplicationViewDraft::NAME,
        ActionApplicationViewLinesDraft::NAME,
        ActionApplicationViewAntialiasing::NAME,
        "-",
        ActionApplicationViewGridOrtho::NAME,
        ActionApplicationViewGridIsoLeft::NAME,
        ActionApplicationViewGridIsoTop::NAME,
        ActionApplicationViewGridIsoRight::NAME,
        "-",
        ActionZoomRedraw::NAME,
        ActionZoomIn::NAME,
        ActionZoomOut::NAME,
        ActionZoomAuto::NAME,
        ActionZoomPrevious::NAME,
        ActionZoomWindow::NAME,
        ActionZoomPan::NAME,
        "-",
        ActionApplicationZoomViewSave::NAME,
        {
            LC_GroupNames::Menu::VIEWS_RESTORE,
            ":/icons/nview_visible.lci",
            {{ActionApplicationZoomViewRestore1::NAME}, {ActionApplicationZoomViewRestore2::NAME}, {ActionApplicationZoomViewRestore3::NAME}, {ActionApplicationZoomViewRestore4::NAME}, {ActionApplicationZoomViewRestore5::NAME}}
        },
        "-",
        ActionUCSCreate::NAME,
        ActionUCSSetWCS::NAME,
        ActionUCSSetByDimOrdinate::NAME,
        LC_ActionNames::MenuUCSList
    };
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonFileActions() {
    return {
        ActionApplicationFileNew::NAME,
        ActionApplicationFileNewTemplate::NAME,
        ActionApplicationFileOpen::NAME,
        LC_ActionNames::MenuRecentFiles,
        "-",
        ActionApplicationFileSave::NAME,
        ActionApplicationFileSaveAs::NAME,
        ActionApplicationFileSaveAll::NAME,
        "-",
        {LC_GroupNames::Menu::IMPORT, ":/icons/import.lci", {{ActionDrawImage::NAME}, {ActionApplicationBlocksImport::NAME}}},
        {LC_GroupNames::Menu::EXPORT, ":/icons/export.lci", {{ActionApplicationFileExportMakerCam::NAME}, {ActionApplicationFilePrintPDF::NAME}, {ActionApplicationFileExport::NAME}}},
        "-",
        ActionApplicationFilePrint::NAME,
        ActionApplicationFilePrintPreview::NAME,
        "-",
        ActionApplicationFileClose::NAME,
        ActionApplicationFileCloseAll::NAME,
        ActionApplicationFileQuit::NAME
    };
}

QList<ActionNode> LC_DefaultContextMenusBuilder::commonOptionActions() {
    return {
        ActionOptionsDrawing::NAME,
        ActionApplicationOptionsGeneral::NAME,
        ActionApplicationOptionsDrafting::NAME,
        ActionApplicationOptionsStyling::NAME, 
        ActionApplicationOptionsCustomization::NAME
    };
}
