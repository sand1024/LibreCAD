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

#include "lc_default_navigation_layout_builder.h"

#include "lc_action_application_edit_descriptor.h"
#include "lc_action_application_file_descriptor.h"
#include "lc_action_application_help_descriptor.h"
#include "lc_action_application_info_cursor_descriptor.h"
#include "lc_action_application_layout_descriptor.h"
#include "lc_action_application_named_views_descriptor.h"
#include "lc_action_application_options_descriptor.h"
#include "lc_action_application_view_descriptor.h"
#include "lc_action_application_workspaces_descriptor.h"
#include "lc_action_draw_image_descriptor.h"
#include "lc_action_edit_copy_paste_descriptor.h"
#include "lc_action_edit_paste_transform_descriptor.h"
#include "lc_action_edit_undo_redo_descriptor.h"
#include "lc_action_factory.h"
#include "lc_action_group_manager.h"
#include "lc_action_layer_toggle_descriptor.h"
#include "lc_action_modify_delete_descriptor.h"
#include "lc_action_options_drawing_descriptor.h"
#include "lc_action_paste_to_points_descriptor.h"
#include "lc_action_select_mode_toggle_descriptor.h"
#include "lc_action_ucs_by_dim_ordinate_descriptor.h"
#include "lc_action_ucs_create_descriptor.h"
#include "lc_action_zoom_auto_descriptor.h"
#include "lc_action_zoom_in_descriptor.h"
#include "lc_action_zoom_pan_descriptor.h"
#include "lc_action_zoom_previous_descriptor.h"
#include "lc_action_zoom_redraw_descriptor.h"
#include "lc_action_zoom_window_descriptor.h"
#include "lc_dock_names.h"
#include "lc_group_names.h"
#include "lc_toolbar_names.h"
#include "rs_debug.h"

namespace {
    /*
     * Keys of submenus that are not action groups, so LC_GroupNames::Menu has nothing to
     * name them. The values are persisted in customized layouts and must not change.
     */
    constexpr auto NODE_KEY_DRAWINGS          = "Menu:Drawings";
    constexpr auto NODE_KEY_WORKSPACE_ACTIONS = "Menu:WorkspaceActions";
    constexpr auto NODE_KEY_ENTITY_LAYERS     = "Menu:EntityLayers";

    QList<ActionNode> toNodes(const QList<QString>& names) {
        QList<ActionNode> nodes;
        nodes.reserve(names.size());
        for (const auto& name : names) {
            nodes.append(ActionNode(name));
        }
        return nodes;
    }

    ActionNode makeCategoryNode(const QString& groupName, const LC_ActionGroupManager* agm, const QList<ActionNode>& actions,
                                ToolButtonPopupMode popupMode = ToolButtonPopupMode::InstantPopup) {
        const auto* group = (agm != nullptr) ? agm->getActionGroup(groupName) : nullptr;
        QString token;
        QString icon;
        if (group != nullptr) {
            token = group->token();
            icon = group->getIconPath();
            if (icon.isEmpty()) {
                LC_ERR << "Icon empty: " << groupName;
            }
        }
        else {
            token = (QString("Menu:") + groupName);
            icon = QString();
            LC_ERR << "Icon empty no group: " << groupName;
        }
        ActionNode node(token, icon, actions);
        node.popupMode = popupMode;
        return node;
    }

    ActionNode makeCategoryNode(const QString& groupName, const LC_ActionGroupManager* agm,  const QList<QString>& names,
                                ToolButtonPopupMode popupMode = ToolButtonPopupMode::InstantPopup) {
        auto actionNodes = toNodes(names);
        return makeCategoryNode(groupName, agm, actionNodes, popupMode);
    }

    ToolbarDef makeStandardToolbar(const QString& name, const QString& icon, Qt::ToolBarArea area, const QList<ActionNode>& nodes,
                                   bool visible = true, bool lineBreak = false) {
        ToolbarDef tb;
        tb.name = LC_ToolbarNames::standardToolBarName(name);
        tb.icon = icon;
        tb.area = area;
        tb.visible = visible;
        tb.kind = ToolbarKind::Standard;
        tb.nodes = nodes;
        tb.lineBreak = lineBreak;
        return tb;
    }

    ToolbarDef makeHostToolbar(const QString& name, const QString& icon, Qt::ToolBarArea area,
                               bool visible = true, bool lineBreak = false) {
        ToolbarDef tb;
        tb.name = LC_ToolbarNames::standardToolBarName(name);
        tb.icon = icon;
        tb.area = area;
        tb.visible = visible;
        tb.lineBreak = lineBreak;
        tb.kind = ToolbarKind::Host;
        return tb;
    }

    ToolbarDef makeCadToolbar(const QString& groupName, const LC_ActionGroupManager* agm,
                              const QList<ActionNode>& actions, bool visible = false) {
        const QString cleanGroup = LC_ToolbarNames::cleanName(groupName);
        const auto* group = (agm != nullptr) ? agm->getActionGroup(cleanGroup) : nullptr;

        ToolbarDef tb;
        tb.name = LC_ToolbarNames::cadToolBarName(cleanGroup);
        tb.icon = (group != nullptr) ? group->getIconPath() : QString();
        tb.area = Qt::BottomToolBarArea;
        tb.visible = visible;
        tb.kind = ToolbarKind::Cad;
        tb.nodes = actions;
        return tb;
    }

    ToolbarDef makeCadToolbar(const QString& groupName, const LC_ActionGroupManager* agm,
                              const QList<QString>& names, bool visible = false) {
        auto actionNodes = toNodes(names);
        return makeCadToolbar(groupName, agm, actionNodes, visible);
    }

    ToolbarDef makeCadDockWidget(const QString& groupName, const LC_ActionGroupManager* agm,
                                 const QList<ActionNode>& actions, bool visible = false) {
        const QString cleanGroup = LC_DockNames::cleanName(groupName);
        const auto* group = (agm != nullptr) ? agm->getActionGroup(cleanGroup) : nullptr;

        ToolbarDef tb;
        tb.name = LC_DockNames::cadDockName(cleanGroup);
        tb.icon = (group != nullptr) ? group->getIconPath() : QString();
        tb.area = Qt::LeftToolBarArea;
        tb.visible = visible;
        tb.kind = ToolbarKind::CadDockWidget;
        tb.nodes = actions;
        return tb;
    }

    ToolbarDef makeCadDockWidget(const QString& groupName, const LC_ActionGroupManager* agm,
                                 const QList<QString>& names, bool visible = false) {
        auto actionNodes = toNodes(names);
        return makeCadDockWidget(groupName, agm, actionNodes, visible);
    }

    ToolbarDef makeCadMatrix([[maybe_unused]] const QString& name, const QString& icon, const QList<ActionNode>& groups) {
        ToolbarDef tb;
        tb.name = LC_DockNames::cadDockName(LC_DockNames::CAD_MEGA);
        tb.icon = icon;
        tb.area = Qt::LeftToolBarArea;
        tb.visible = false;
        tb.kind = ToolbarKind::CadMatrix;
        tb.nodes = groups;
        return tb;
    }
}


QList<ToolbarDef> LC_DefaultNavigationLayoutBuilder::buildCadDockWidgets(const LC_ActionFactory* af, const LC_ActionGroupManager* agm) {
    if (af == nullptr) {
        return {};
    }

    QList<ActionNode> matrixCategories = {
        makeCategoryNode(LC_GroupNames::LINE,      agm, af->lineActions),
        makeCategoryNode(LC_GroupNames::POINT,     agm, af->pointActions),
        makeCategoryNode(LC_GroupNames::SHAPE,     agm, af->shapeActions),
        makeCategoryNode(LC_GroupNames::CIRCLE,    agm, af->circleActions),
        makeCategoryNode(LC_GroupNames::CURVE,     agm, af->curveActions),
        makeCategoryNode(LC_GroupNames::SPLINE,    agm, af->splineActions),
        makeCategoryNode(LC_GroupNames::ELLIPSE,   agm, af->ellipseActions),
        makeCategoryNode(LC_GroupNames::POLYLINE,  agm, af->polylineActions),
        makeCategoryNode(LC_GroupNames::TEXT,      agm, af->textActions),
        makeCategoryNode(LC_GroupNames::SELECT,    agm, af->selectActions),
        makeCategoryNode(LC_GroupNames::MODIFY,    agm, af->modifyActions),
        makeCategoryNode(LC_GroupNames::DIMENSION, agm, af->dimensionActions),
        makeCategoryNode(LC_GroupNames::INFO,      agm, af->infoActions),
        makeCategoryNode(LC_GroupNames::OTHER,     agm, af->otherDrawingActions),
        makeCategoryNode(LC_GroupNames::ORDER,     agm, af->orderActions)
    };

    QList<ToolbarDef> dockWidgets;
    dockWidgets.append(makeCadMatrix(tr("CAD Tools Matrix"), ":/icons/line_polygon_star.lci", matrixCategories));

    dockWidgets.append({
       makeCadDockWidget(LC_DockNames::CAD_LINE,      agm, af->lineActions),
       makeCadDockWidget(LC_DockNames::CAD_POINT,     agm, af->pointActions),
       makeCadDockWidget(LC_DockNames::CAD_SHAPE,     agm, af->shapeActions),
       makeCadDockWidget(LC_DockNames::CAD_CIRCLE,    agm, af->circleActions),
       makeCadDockWidget(LC_DockNames::CAD_CURVE,     agm, af->curveActions),
       makeCadDockWidget(LC_DockNames::CAD_SPLINE,    agm, af->splineActions),
       makeCadDockWidget(LC_DockNames::CAD_ELLIPSE,   agm, af->ellipseActions),
       makeCadDockWidget(LC_DockNames::CAD_POLYLINE,  agm, af->polylineActions),
       makeCadDockWidget(LC_DockNames::CAD_TEXT,      agm, af->textActions),
       makeCadDockWidget(LC_DockNames::CAD_SELECT,    agm, af->selectActions),
       makeCadDockWidget(LC_DockNames::CAD_DIMENSION, agm, af->dimensionActions),
       makeCadDockWidget(LC_DockNames::CAD_OTHER,     agm, af->otherDrawingActions),
       makeCadDockWidget(LC_DockNames::CAD_MODIFY,    agm, af->modifyActions),
       makeCadDockWidget(LC_DockNames::CAD_INFO,      agm, af->infoActions),
       makeCadDockWidget(LC_DockNames::CAD_ORDER,     agm, af->orderActions)
    });

    return dockWidgets;
}

QList<ActionNode> LC_DefaultNavigationLayoutBuilder::buildDefaultMenuMinimal(const LC_ActionFactory* af,
                                                                             const LC_ActionGroupManager* agm) {
    if (af == nullptr || agm == nullptr) {
        return {};
    }

    QList<ActionNode> menus = {
        // File
        {
            LC_GroupNames::Menu::FILES,
            ":/icons/save.lci",
            {
                ActionApplicationFileNew::NAME,
                ActionApplicationFileNewTemplate::NAME,
                ActionApplicationFileOpen::NAME,
                LC_ActionNames::MenuRecentFiles,
                "-",
                ActionApplicationFileSave::NAME,
                ActionApplicationFileSaveAs::NAME,
                ActionApplicationFileSaveAll::NAME,
                "-",
                ActionNode{LC_GroupNames::Menu::IMPORT, ":/icons/import.lci", {
                    ActionDrawImage::NAME,
                    ActionApplicationBlocksImport::NAME,
                    "-",
                    ActionApplicationBackupRestore::NAME
                }},
                ActionNode{LC_GroupNames::Menu::EXPORT, ":/icons/export.lci", {
                    ActionApplicationFileExportMakerCam::NAME,
                    ActionApplicationFilePrintPDF::NAME,
                    ActionApplicationFileExport::NAME,
                    "-",
                    ActionApplicationBackupExport::NAME
                }},
                "-",
                ActionApplicationFilePrint::NAME,
                ActionApplicationFilePrintPreview::NAME,
                "-",
                ActionApplicationFileClose::NAME,
                ActionApplicationFileCloseAll::NAME,
                ActionApplicationFileQuit::NAME
            }
        },

        // Options
        {
            LC_GroupNames::Menu::OPTIONS,
            ":/icons/settings.lci",
            {
                ActionApplicationOptionsGeneral::NAME,
                ActionApplicationOptionsDrafting::NAME,
                ActionApplicationOptionsCustomization::NAME,
                ActionApplicationOptionsStyling::NAME,
                // "ShortcutsOptions",
                ActionApplicationDeviceOptions::NAME,
                ActionApplicationReloadStyleSheet::NAME,
                "-",
                ActionOptionsDrawing::NAME}
        },

        // Edit
        {
            LC_GroupNames::Menu::EDIT,
            ":/icons/rename_active_block.lci",
            {
                ActionApplicationEditKillAllActions::NAME,
                "-",
                ActionEditUndo::NAME,
                ActionEditRedo::NAME,
                "-",
                ActionEditCut::NAME,
                ActionEditCopy::NAME,
                ActionEditPaste::NAME,
                ActionEditPasteTransform::NAME,
                ActionPasteToPoints::NAME,
                "-",
                ActionEditCutQuick::NAME,
                ActionEditCopyQuick::NAME,
                ActionModifyDeleteQuick::NAME
            }
        },

        // View
        {
            LC_GroupNames::Menu::VIEW,
            ":/icons/zoom_in.lci",
            {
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
                LC_ActionNames::MenuNamedViewsList,
                "-",
                ActionUCSCreate::NAME,
                ActionUCSSetWCS::NAME,
                ActionUCSSetByDimOrdinate::NAME,
                LC_ActionNames::MenuUCSList
            }
        },

        // Plugins
        LC_ActionNames::MenuPlugins,

        // Tools (Combined minimal form)
        {
            LC_GroupNames::Menu::TOOLS,
            ":/icons/line_polygon_star.lci",
            {
                makeCategoryNode(LC_GroupNames::LINE,      agm, af->lineActions),
                makeCategoryNode(LC_GroupNames::POINT,     agm, af->pointActions),
                makeCategoryNode(LC_GroupNames::CIRCLE,    agm, af->circleActions),
                makeCategoryNode(LC_GroupNames::CURVE,     agm, af->curveActions),
                makeCategoryNode(LC_GroupNames::SHAPE,     agm, af->shapeActions),
                makeCategoryNode(LC_GroupNames::SPLINE,    agm, af->splineActions),
                makeCategoryNode(LC_GroupNames::ELLIPSE,   agm, af->ellipseActions),
                makeCategoryNode(LC_GroupNames::POLYLINE,  agm, af->polylineActions),
                makeCategoryNode(LC_GroupNames::TEXT,      agm, af->textActions),
                makeCategoryNode(LC_GroupNames::SELECT,    agm, af->selectActions),
                makeCategoryNode(LC_GroupNames::DIMENSION, agm, af->dimensionActions),
                makeCategoryNode(LC_GroupNames::OTHER,     agm, af->otherDrawingActions),
                makeCategoryNode(LC_GroupNames::MODIFY,    agm, af->modifyActions),
                makeCategoryNode(LC_GroupNames::INFO,      agm, af->infoActions),
                makeCategoryNode(LC_GroupNames::ORDER,     agm, af->orderActions)
            }
        },

        // Workspace
        {
            LC_GroupNames::Menu::WORKSPACES, ":/icons/workspace.lci",
            {
                ActionApplicationFullscreen::NAME,
                ActionApplicationMainMenu::NAME,
                ActionApplicationViewStatusBar::NAME,
                "-",
                {LC_GroupNames::Menu::DOCK_AREAS, "", {
                    ActionApplicationLeftDockAreaToggle::NAME,
                    ActionApplicationRightDockAreaToggle::NAME,
                    ActionApplicationTopDockAreaToggle::NAME,
                    ActionApplicationBottomDockAreaToggle::NAME,
                    ActionApplicationFloatingDockwidgetsToggle::NAME
                }},
                {LC_GroupNames::Menu::TB_AREAS, "", {
                    ActionApplicationLeftTBAreaToggle::NAME,
                    ActionApplicationRightTBAreaToggle::NAME,
                    ActionApplicationTopTBAreaToggle::NAME,
                    ActionApplicationBottomTBAreaToggle::NAME
                }},
                "-",
                LC_ActionNames::MenuDockWidgets,
                LC_ActionNames::MenuCadDockWidgets,
                "-",
                LC_ActionNames::MenuToolbars,
                LC_ActionNames::MenuCadToolbars,
                "-",
                ActionApplicationRedockWidgets::NAME,
                "-",
                ActionApplicationWorkspaceCreate::NAME,
                LC_ActionNames::MenuWorkspacesList,
                "-",
                "-",
                ActionApplicationInvokeMenuCreator::NAME,
                ActionApplicationInvokeToolbarCreator::NAME,
                "-",
                LC_ActionNames::MenuDrawings
            }
        },

        // Help
        {
            LC_GroupNames::Menu::HELP,
            ":/icons/help.lci",
            {
                ActionApplicationUIInspector::NAME,
                LC_ActionNames::ToggleHelpBrowser,
                ActionApplicationHelpCommands::NAME,
                ActionApplicationHelpShortcuts::NAME,
                "-",
                ActionNode{
                    LC_GroupNames::Menu::ONLINE_DOCS,
                    ":/icons/help.lci",
                    {
                        ActionApplicationHelpWiki::NAME,
                        ActionApplicationHelpManual::NAME,
                        ActionApplicationHelpStyleSheets::NAME,
                        ActionApplicationHelpWidgets::NAME
                    }
                },
                "-",
                ActionApplicationHelpForum::NAME,
                ActionApplicationHelpZulip::NAME,
                "-",
                ActionApplicationHelpSubmitError::NAME,
                ActionApplicationHelpRequestFeature::NAME,
                ActionApplicationHelpReleases::NAME,
                "-",
                ActionApplicationHelpAbout::NAME,
                ActionApplicationHelpLicense::NAME,
                "-",
                ActionApplicationHelpDonate::NAME
            }
        }
    };

    return menus;
}


QList<ActionNode> LC_DefaultNavigationLayoutBuilder::buildDefaultMenuCompact(const LC_ActionFactory* af,
                                                                             const LC_ActionGroupManager* agm) {
    QList<ActionNode> menus = buildDefaultMenuMinimal(af, agm);

    int toolsIdx = -1;
    for (int i = 0; i < menus.size(); ++i) {
        if (menus[i].actionName == LC_GroupNames::Menu::TOOLS || menus[i].groupTitle == LC_GroupNames::Menu::TOOLS) {
            toolsIdx = i;
            break;
        }
    }

    if (toolsIdx >= 0) {
        menus.removeAt(toolsIdx);
    }
    else {
        toolsIdx = menus.size();
    }

    QList<ActionNode> modifyWithOrder = toNodes(af->modifyActions);
    modifyWithOrder.append(ActionNode("-"));
    modifyWithOrder.append(makeCategoryNode(LC_GroupNames::ORDER, agm, toNodes(af->orderActions)));

    QList<ActionNode> drawSubmenus = {
        makeCategoryNode(LC_GroupNames::LINE,     agm, af->lineActions),
        makeCategoryNode(LC_GroupNames::POINT,    agm, af->pointActions),
        makeCategoryNode(LC_GroupNames::CIRCLE,   agm, af->circleActions),
        makeCategoryNode(LC_GroupNames::CURVE,    agm, af->curveActions),
        makeCategoryNode(LC_GroupNames::SHAPE,    agm, af->shapeActions),
        makeCategoryNode(LC_GroupNames::SPLINE,   agm, af->splineActions),
        makeCategoryNode(LC_GroupNames::ELLIPSE,  agm, af->ellipseActions),
        makeCategoryNode(LC_GroupNames::POLYLINE, agm, af->polylineActions),
        makeCategoryNode(LC_GroupNames::TEXT,     agm, af->textActions),
        makeCategoryNode(LC_GroupNames::OTHER,    agm, af->otherDrawingActions)
    };

    int insertIdx = toolsIdx;
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::SELECT, agm, af->selectActions));
    menus.insert(insertIdx++, ActionNode{LC_GroupNames::Menu::DRAW, ":/icons/line.lci", drawSubmenus});
    menus.insert(insertIdx++, ActionNode{LC_GroupNames::Menu::MODIFY, ":/icons/move_rotate.lci", modifyWithOrder});
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::DIMENSION, agm, af->dimensionActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::INFO, agm, af->infoActions));

    return menus;
}


QList<ActionNode> LC_DefaultNavigationLayoutBuilder::buildDefaultMenuExtended(const LC_ActionFactory* af,
                                                                              const LC_ActionGroupManager* agm) {
    QList<ActionNode> menus = buildDefaultMenuMinimal(af, agm);

    int toolsIdx = -1;
    for (int i = 0; i < menus.size(); ++i) {
        if (menus[i].actionName == LC_GroupNames::Menu::TOOLS || menus[i].groupTitle == LC_GroupNames::Menu::TOOLS) {
            toolsIdx = i;
            break;
        }
    }

    if (toolsIdx >= 0) {
        menus.removeAt(toolsIdx);
    }
    else {
        toolsIdx = menus.size();
    }

    QList<ActionNode> modifyWithOrder = toNodes(af->modifyActions);
    modifyWithOrder.append(ActionNode("-"));
    modifyWithOrder.append(makeCategoryNode(LC_GroupNames::ORDER, agm, af->orderActions));

    int insertIdx = toolsIdx;
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::SELECT,    agm, af->selectActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::LINE,      agm, af->lineActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::POINT,     agm, af->pointActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::CIRCLE,    agm, af->circleActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::CURVE,     agm, af->curveActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::SHAPE,     agm, af->shapeActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::SPLINE,    agm, af->splineActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::ELLIPSE,   agm, af->ellipseActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::POLYLINE,  agm, af->polylineActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::TEXT,      agm, af->textActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::OTHER,     agm, af->otherDrawingActions));
    menus.insert(insertIdx++, {LC_GroupNames::Menu::MODIFY, ":/icons/move_rotate.lci", modifyWithOrder});
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::DIMENSION, agm, af->dimensionActions));
    menus.insert(insertIdx++, makeCategoryNode(LC_GroupNames::INFO,      agm, af->infoActions));

    // Remove MenuDrawings from Workspace menu in Extended mode
    for (auto& topNode : menus) {
        if (topNode.groupTitle == LC_GroupNames::Menu::WORKSPACES || topNode.actionName == LC_GroupNames::Menu::WORKSPACES) {
            for (int i = 0; i < topNode.children.size(); ++i) {
                if (topNode.children[i].actionName == LC_ActionNames::MenuDrawings) {
                    topNode.children.removeAt(i);
                    // Remove trailing separator if present
                    if (i > 0 && topNode.children[i - 1].type == ActionNodeType::Separator) {
                        topNode.children.removeAt(i - 1);
                    }
                    break;
                }
            }
            break;
        }
    }

    // Insert dedicated top-level Drawings/Windows menu right before Help
    int helpIdx = menus.size();
    for (int i = 0; i < menus.size(); ++i) {
        if (menus[i].groupTitle == LC_GroupNames::Menu::HELP || menus[i].actionName == LC_GroupNames::Menu::HELP) {
            helpIdx = i;
            break;
        }
    }

    menus.insert(helpIdx, ActionNode{NODE_KEY_DRAWINGS, ":/icons/document.lci", {
        LC_ActionNames::MenuDrawings
    }});


    return menus;
}

QList<ToolbarDef> LC_DefaultNavigationLayoutBuilder::buildStandardToolbars(const LC_ActionFactory* af,
                                                                          const LC_ActionGroupManager* agm) {
    if (af == nullptr || agm == nullptr) {
        return {};
    }

    return {
        // --- Top Area: Row 1 ---
        makeStandardToolbar(LC_ToolbarNames::INFO_CURSOR, ":/icons/info_cursor_enable.lci", Qt::TopToolBarArea, {
            {LC_GroupNames::Menu::INFO_CURSOR, ":/icons/info_cursor_enable.lci", {
                ActionApplicationInfoCursorEnable::NAME,
                ActionApplicationInfoCursorAbs::NAME,
                ActionApplicationInfoCursorSnap::NAME,
                ActionApplicationInfoCursorRel::NAME,
                ActionApplicationInfoCursorPrompt::NAME,
                ActionApplicationInfoCursorCaughtEntity::NAME,
                ActionApplicationEntityDescriptionInfo::NAME
            }, ToolButtonPopupMode::SplitFirstAction}
        }),

        makeStandardToolbar(LC_ToolbarNames::FILE, ":/icons/fileopen.lci", Qt::TopToolBarArea, toNodes(af->file_Actions)),

        makeStandardToolbar(LC_ToolbarNames::EDIT, ":/icons/copy.lci", Qt::TopToolBarArea, {
            {LC_GroupNames::SELECT, ":/icons/cursor.lci", toNodes(af->selectActions), ToolButtonPopupMode::SplitFirstAction},
            ActionSelectModeToggle::NAME,
            ActionApplicationEntityDescriptionInfo::NAME,
            "-",
            ActionEditUndo::NAME,
            ActionEditRedo::NAME,
            "-",
            ActionEditCut::NAME,
            ActionEditCopy::NAME,
            ActionEditPaste::NAME,
            ActionEditPasteTransform::NAME
        }),

        makeStandardToolbar(LC_ToolbarNames::VIEW, ":/icons/draft.lci", Qt::TopToolBarArea, {
            ActionApplicationViewGrid::NAME,
            ActionApplicationViewDraft::NAME,
            ActionApplicationViewLinesDraft::NAME,
            ActionApplicationViewAntialiasing::NAME,
            "-",
            ActionZoomRedraw::NAME,
            ActionZoomIn::NAME,
            ActionZoomOut::NAME,
            ActionZoomAuto::NAME,
            ActionZoomPrevious::NAME,
            ActionZoomWindow::NAME,
            ActionZoomPan::NAME
        }),

        makeStandardToolbar(LC_ToolbarNames::WORKSPACES, ":/icons/workspace.lci", Qt::TopToolBarArea, {
            {NODE_KEY_WORKSPACE_ACTIONS, ":/icons/workspace.lci", {
                ActionApplicationWorkspaceCreate::NAME,
                ActionApplicationWorkspaceRemove::NAME
            }, ToolButtonPopupMode::SplitFirstAction},
            LC_ActionNames::WidgetWorkspaceSelector
        }),

        makeStandardToolbar(LC_ToolbarNames::NAMED_VIEWS, ":/icons/nview_visible.lci", Qt::TopToolBarArea, {
            ActionApplicationZoomViewSave::NAME,
            LC_ActionNames::WidgetNamedViewsSelector
        }),

        makeStandardToolbar(LC_ToolbarNames::UCS, ":/icons/ucs_set_wcs.lci", Qt::TopToolBarArea, {
            ActionUCSCreate::NAME,
            LC_ActionNames::WidgetUCSSelector
        }),

        makeStandardToolbar(LC_ToolbarNames::OPTIONS, ":/icons/settings.lci", Qt::TopToolBarArea, {
            ActionApplicationOptionsGeneral::NAME,
            ActionApplicationOptionsDrafting::NAME,
            ActionApplicationOptionsStyling::NAME,
            ActionApplicationOptionsCustomization::NAME,
            ActionOptionsDrawing::NAME
        }),

        // --- Top Area: Row 2 (lineBreak = true on pen starts the second row) ---
        makeStandardToolbar(LC_ToolbarNames::PEN, ":/icons/pen_apply.lci", Qt::TopToolBarArea, toNodes(af->penActions), true, true),

        makeStandardToolbar(LC_ToolbarNames::ENTITY_LAYER, ":/icons/select_entity.lci", Qt::TopToolBarArea, {
            ActionLayerEntityActivate::NAME,
            {NODE_KEY_ENTITY_LAYERS, ":/icons/not_visible.lci", toNodes(af->entityLayerActions), ToolButtonPopupMode::SplitFirstAction}
        }),

        makeHostToolbar(LC_ToolbarNames::TOOL_OPTIONS, ":/icons/drawing_settings.lci", Qt::TopToolBarArea, true),

        // --- Left Area ---
        makeStandardToolbar(LC_ToolbarNames::CATEGORIES, ":/icons/line_polygon_star.lci", Qt::LeftToolBarArea, {
            makeCategoryNode(LC_GroupNames::LINE,      agm, af->lineActions),
            makeCategoryNode(LC_GroupNames::POINT,     agm, af->pointActions),
            makeCategoryNode(LC_GroupNames::CIRCLE,    agm, af->circleActions),
            makeCategoryNode(LC_GroupNames::CURVE,     agm, af->curveActions),
            makeCategoryNode(LC_GroupNames::SPLINE,    agm, af->splineActions),
            makeCategoryNode(LC_GroupNames::SHAPE,     agm, af->shapeActions),
            makeCategoryNode(LC_GroupNames::ELLIPSE,   agm, af->ellipseActions),
            makeCategoryNode(LC_GroupNames::POLYLINE,  agm, af->polylineActions),
            makeCategoryNode(LC_GroupNames::TEXT,      agm, af->textActions),
            makeCategoryNode(LC_GroupNames::SELECT,    agm, af->selectActions),
            makeCategoryNode(LC_GroupNames::DIMENSION, agm, af->dimensionActions),
            makeCategoryNode(LC_GroupNames::OTHER,     agm, af->otherDrawingActions),
            makeCategoryNode(LC_GroupNames::MODIFY,    agm, af->modifyActions),
            makeCategoryNode(LC_GroupNames::INFO,      agm, af->infoActions),
            makeCategoryNode(LC_GroupNames::ORDER,     agm, af->orderActions)
        }),

        // --- Bottom Area ---
        makeHostToolbar(LC_ToolbarNames::SNAP, ":/icons/snap_visual.lci", Qt::BottomToolBarArea, true),

        makeStandardToolbar(LC_ToolbarNames::DOCK_AREAS, ":/icons/dockwidgets_left.lci", Qt::BottomToolBarArea, {
            ActionApplicationLeftDockAreaToggle::NAME,
            ActionApplicationRightDockAreaToggle::NAME,
            ActionApplicationTopDockAreaToggle::NAME,
            ActionApplicationBottomDockAreaToggle::NAME,
            ActionApplicationFloatingDockwidgetsToggle::NAME
        }),

        makeStandardToolbar(LC_ToolbarNames::CREATORS, ":/icons/create_toolbar.lci", Qt::BottomToolBarArea, {
            ActionApplicationInvokeMenuCreator::NAME,
            ActionApplicationInvokeToolbarCreator::NAME
        })
    };
}


QList<ToolbarDef> LC_DefaultNavigationLayoutBuilder::buildCadToolbars(const LC_ActionFactory* af, const LC_ActionGroupManager* agm) {
    if (af == nullptr) {
        return {};
    }
    return {
        makeCadToolbar(LC_ToolbarNames::CAD_LINE, agm, af->lineActions),
        makeCadToolbar(LC_ToolbarNames::CAD_POINT, agm, af->pointActions),
        makeCadToolbar(LC_ToolbarNames::CAD_SHAPE, agm, af->shapeActions),
        makeCadToolbar(LC_ToolbarNames::CAD_CIRCLE, agm, af->circleActions),
        makeCadToolbar(LC_ToolbarNames::CAD_CURVE, agm, af->curveActions),
        makeCadToolbar(LC_ToolbarNames::CAD_SPLINE, agm, af->splineActions),
        makeCadToolbar(LC_ToolbarNames::CAD_ELLIPSE, agm, af->ellipseActions),
        makeCadToolbar(LC_ToolbarNames::CAD_POLYLINE, agm, af->polylineActions),
        makeCadToolbar(LC_ToolbarNames::CAD_TEXT, agm, af->textActions),
        makeCadToolbar(LC_ToolbarNames::CAD_DIMENSION, agm, af->dimensionActions),
        makeCadToolbar(LC_ToolbarNames::CAD_OTHER, agm, af->otherDrawingActions),
        makeCadToolbar(LC_ToolbarNames::CAD_MODIFY, agm, af->modifyActions),
        makeCadToolbar(LC_ToolbarNames::CAD_INFO, agm, af->infoActions),
        makeCadToolbar(LC_ToolbarNames::CAD_SELECT, agm, af->selectActions),
        makeCadToolbar(LC_ToolbarNames::CAD_ORDER, agm, af->orderActions)
    };
}

NavigationLayoutConfig LC_DefaultNavigationLayoutBuilder::createDefaultConfig(const LC_ActionFactory* af, const LC_ActionGroupManager* agm) {
    NavigationLayoutConfig config;
    config.name = tr("Default Workspace");
    config.menuMinimal = buildDefaultMenuMinimal(af, agm);
    config.menuCompact = buildDefaultMenuCompact(af, agm);
    config.menuExtended = buildDefaultMenuExtended(af, agm);

    config.toolbars.clear();
    config.toolbars.append(buildStandardToolbars(af, agm));
    config.toolbars.append(buildCadToolbars(af, agm));
    config.toolbars.append(buildCadDockWidgets(af, agm));

    return config;
}
