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

#include "lc_action_group_descriptors.h"

#include <algorithm>
#include <cstring>
#include <initializer_list>

#include "lc_action_group_descriptor.h"
#include "lc_group_names.h"

/*
 * The fifty-two group rows of buildAll() are the ActionGroupInfo rows of
 * LC_ActionFactory::initActionGroupManager(), field for field and in the same order: title,
 * description, icon and the capabilities are copied verbatim - accelerators included,
 * so that "&Tools" stays "&Tools" and the menus keep their mnemonics once the factory is cut
 * over - and a menu key is spelled out exactly where the factory spells it out. The factory's
 * three policy booleans become the LC_ActionGroupCapabilities flag set of the row, whose named
 * zero is ActionGroupNone - what a row that sets no policy states.
 *
 * A row states only what a runtime LC_ActionGroup needs, never its parent: container() takes the
 * rows that follow their node and attach() the rows that the factory lists elsewhere, and both
 * write the parent's own id into the copy they create. So a parent id is repeated nowhere and can
 * never disagree with the node it names. There is no sibling position to state either - a node's
 * place among its siblings is where it is declared, which is also the order the runtime groups
 * are created in, which is why a row the factory lists far from its parent is attached at the
 * factory's position instead of being moved next to the node.
 *
 * tools/validate_action_docs.py --groups compares every one of those fields against the
 * factory table while both tables exist, which is why the field order is fixed.
 */

namespace {
    using namespace LC_GroupNames;
    using namespace Containers;

    // The value of an LC_GroupNames constant, or nullptr when the token is not one. The round
    // trip matters, not just the presence: valueOf() returning a value means the name is a real
    // constant, which is what every reader of the tree relies on.
    const char *valueOfToken(const QString &token) {
        const QByteArray latin = token.toLatin1();
        const char *name = nameOf(latin.constData());
        if (name == nullptr) {
            return nullptr;
        }
        const char *value = valueOf(name);
        return value != nullptr && std::strcmp(value, latin.constData()) == 0 ? value : nullptr;
    }

    /**
     * One group row, written exactly as an ActionGroupInfo row of the factory table: token,
     * title, description, icon, the capability flags, then the menu key. The descriptor's
     * six-argument constructor takes the same fields in the same order, so a row here and its
     * counterpart in LC_ActionFactory::initActionGroupManager() differ only in the tr() context.
     *
     * The rows of one node: every row is copied to the heap, the parent's id becomes the copy's
     * parentId, and the copy is appended to the caller's flat list - that list is the declaration
     * order the registry keeps. The copying happens here because a row arrives as a value inside
     * an initializer_list; the copy is the node the registry ends up owning.
     */
    void appendRows(QList<LC_ActionGroupDescriptor *> &nodes, const QString &parentId,
                    std::initializer_list<LC_ActionGroupDescriptor> rows) {
        for (const LC_ActionGroupDescriptor &row : rows) {
            Q_ASSERT(!row.isContainer());   // a child row always takes the six-argument constructor
            auto *node = new LC_ActionGroupDescriptor(row);
            node->setParentId(parentId);
            nodes << node;
        }
    }

    /**
     * A container and the rows that follow it: a node without a token, so no descriptor can
     * belong to it and no runtime group is created for it. The id can only be written as an
     * LC_GroupNames::Containers value - both id spaces hold plain string literals and the
     * compiler accepts only the constants that exist - so there is no second list of container
     * ids to keep in step with the header. What is left to rule out is a group token in the
     * container slot, which the asserts do. Tree-wide faults - a repeated id, a parent that does
     * not resolve - belong to LC_ActionDescriptorRegistryBase::validateGroups().
     *
     * The node is appended before its rows, so a container always reads before its children.
     * `rows` may be empty: the container is then a root whose rows are attached later, at the
     * position where the factory lists them.
     */
    void container(QList<LC_ActionGroupDescriptor *> &nodes, const char *id, const QString &title,
                   const QString &description, QString icon, std::initializer_list<LC_ActionGroupDescriptor> rows) {
        Q_ASSERT(id != nullptr);
        const QString parentId = QString::fromLatin1(id);
        Q_ASSERT(valueOfToken(parentId) == nullptr);   // a token is not a container id
        auto *node = new LC_ActionGroupDescriptor(parentId, title, description, icon);
        Q_ASSERT(node->isContainer());
        nodes << node;
        appendRows(nodes, parentId, rows);
    }

    /**
     * Rows of a node declared earlier, created where the factory lists them: the factory's table
     * is flat, so a row can sit far from the declaration of the node it belongs to, and the
     * declaration order - the insertion order of the runtime groups - is the factory's. The
     * parent is named the way container() names it, so the content file keeps no variable that a
     * later call would have to reach back to.
     *
     * A parent that no node carries is caught by the assert in a debug build and by
     * validateGroups() in any build: the two id spaces are plain strings, so the compiler cannot
     * check an id the way it checked a receiver.
     */
    void attach(QList<LC_ActionGroupDescriptor *> &nodes, const char *parentId,
                std::initializer_list<LC_ActionGroupDescriptor> rows) {
        Q_ASSERT(parentId != nullptr);
        const QString id = QString::fromLatin1(parentId);
        Q_ASSERT(std::any_of(nodes.cbegin(), nodes.cend(),
                             [&id](const LC_ActionGroupDescriptor *node) { return node->id() == id; }));
        appendRows(nodes, id, rows);
    }
}

QList<LC_ActionGroupDescriptor *> LC_ActionGroupDescriptors::buildAll() {
    /*
     * Every node, in the order of the factory's ActionGroupInfo table: a caller that creates
     * one runtime group per leaf gets that insertion order, and the menus and the
     * customization tree read it back. Nesting therefore does not follow the reading order - a
     * container is declared before its first child, and a row that the factory lists in one of
     * its own flat sections (the application rows under the application container, Import and
     * Export under File, Categories and Creators under Tools, Views Restore under View, Online
     * Docs under Help, Named Views and Workspaces under the document container, Interactive Pick
     * under Precision) is attached to the node the documentation gives it wherever the factory
     * happens to list it. Each of those places says so.
     */
    QList<LC_ActionGroupDescriptor *> all;
    all.reserve(60);    // eight containers plus the fifty-two LC_GroupNames tokens

    // ---------------------------------------------------------------- built-in
    // The container's single row, Selection Pointer, is the factory's last row, so it is attached
    // at the end of this file rather than here - that is what keeps the declaration order.
    container(all, BUILTIN, tr("Built-in"),
              tr("The tools that are always present and are driven by the pointer rather than by a running drawing tool."),":/icons/cursor.lci", {});

    // ---------------------------------------------------------------- drafting
    container(all, DRAFTING, tr("Drafting"),
              tr("Everything that creates geometry: lines, points, polygons, circles, arcs, splines, ellipses and polylines."), ":/icons/line_polygon_star.lci", {
        {LINE,     tr("Line"),     tr("Line drawing commands"),        ":/icons/line.lci",                   ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Line"},
        {POINT,    tr("Point"),    tr("Point drawing commands"),       ":/icons/points.lci",                 ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Point"},
        {SHAPE,    tr("Polygon"),  tr("Polygon drawing commands"),     ":/icons/rectangle_2_points.lci",     ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Polygon"},
        {CIRCLE,   tr("Circle"),   tr("Circle drawing commands"),      ":/icons/circle.lci",                 ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Circle"},
        {CURVE,    tr("Arc"),      tr("Arc drawing commands"),         ":/icons/arc_center_point_angle.lci", ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Arc"},
        {SPLINE,   tr("Spline"),   tr("Spline drawing commands"),      ":/icons/spline_points.lci",          ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Spline"},
        {ELLIPSE,  tr("Ellipse"),  tr("Ellipse drawing commands"),     ":/icons/ellipses.lci",               ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Ellipse"},
        {POLYLINE, tr("Polyline"), tr("Polyline drawing commands"),    ":/icons/polylines_polyline.lci",     ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Polyline"},
        {TEXT,     tr("Text"),     tr("Text and annotation commands"), ":/icons/text.lci",                   ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Text"},
        {OTHER,    tr("Other"),    tr("Other operations"),             ":/icons/camera.lci",                 ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Other"},
    });

    // ---------------------------------------------------------------- editing
    container(all, EDITING, tr("Selection & Editing"),
              tr("Selecting existing entities and changing them: transforms, alignment, draw order and the edit commands."), ":/icons/rename_active_block.lci",{
        {SELECT, tr("Select"), tr("Entity selection operations"), ":/icons/select.lci",              ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Select"},
        {MODIFY, tr("Modify"), tr("Modification operations"),     ":/icons/move_rotate.lci",         ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Modify"},
        {ALIGN,  tr("Align"),  tr("Alignment operations"),        ":/icons/align_one.lci",           ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Align"},
        {ORDER,  tr("Order"),  tr("Draw order operations"),       ":/icons/order.lci",               ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Order"},
        {EDIT,   tr("Edit"),   tr("Editing operations"),          ":/icons/rename_active_block.lci", ActionGroupShortcutConfigurable, "Menu:Edit"},
    });

    // ---------------------------------------------------------------- annotations
    container(all, ANNOTATIONS, tr("Annotations & Measurement"),
              tr("Dimensioning the drawing and measuring what is already in it."),":/icons/dim_aligned.lci", {
        {DIMENSION, tr("Dimension"), tr("Dimension creation commands"), ":/icons/dim_horizontal.lci", ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Dimension"},
        {INFO,      tr("Info"),      tr("Informational commands"),      ":/icons/measure.lci",        ActionGroupToolGroup | ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Info"},
    });

    // ---------------------------------------------------------------- precision
    container(all, PRECISION, tr("Precision & Input"),
              tr("Snapping, restrictions and the assistants that keep point input exact."),":/icons/interactive_pick_point.lci", {
        {SNAP,           tr("Snap"),                     tr("Snapping operations"),      ":/icons/snap_intersection.lci",  ActionGroupShortcutConfigurable, "Menu:Snap"},
        {VISUAL_SNAP,    tr("Visual Snap"),              tr("Visual snap guides and options"), ":/icons/snap_visual.lci", ActionGroupShortcutConfigurable, {}},
        {SNAP_EXTRAS,    tr("Snap Extras"),              tr("Additional Snaps"),         ":/icons/snap_free.lci",          ActionGroupShortcutConfigurable, {}},
        {RESTRICTION,    tr("Restriction"),              tr("Snap restrictions"),        ":/icons/restr_ortho.lci",        ActionGroupShortcutConfigurable, {}},
        {RELATIVE_INPUT, tr("Relative Point Assistant"), tr("Relative Point Assistant"), ":/icons/snap_visual.lci",        ActionGroupShortcutConfigurable, {}},
        {REL_ZERO,       tr("Relative Zero"),            tr("Relative Zero"),            ":/icons/set_rel_zero.lci",       ActionGroupShortcutConfigurable, {}},
        {INFO_CURSOR,    tr("InfoCursor"),               tr("Informational Cursor"),     ":/icons/info_cursor_enable.lci", ActionGroupShortcutConfigurable, {}},
    });

    // ---------------------------------------------------------------- document
    // Named Views and Workspaces belong here as well; the factory lists them further down, so
    // they are attached there, not moved into this list - see below.
    container(all, DOCUMENT, tr("Drawing Document"),
              tr("The drawing as a document: layers, entity layers, blocks, coordinate systems, pens, named views and workspaces."), ":/icons/layer_list.lci", {
        {LAYER,        tr("Layer"),        tr("Layer operations"),         ":/icons/deselect_layer.lci", ActionGroupShortcutConfigurable, "Menu:Layer"},
        {ENTITY_LAYER, tr("Entity Layer"), tr("Entity's Layer"),           ":/icons/layer_list.lci",     ActionGroupShortcutConfigurable, {}},
        {BLOCK,        tr("Block"),        tr("Block related operations"), ":/icons/create_block.lci",   ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Block"},
        {UCS,          tr("UCS"),          tr("UCS operations"),           ":/icons/set_ucs.lci",        ActionGroupToolGroup | ActionGroupShortcutConfigurable, "Menu:UCS"},
        {PEN,          tr("Pen"),          tr("Pen related operations"),   ":/icons/pen_apply.lci",      ActionGroupShortcutConfigurable, {}},
    });

    // ---------------------------------------------------------------- application
    container(all, APPLICATION, tr("Application & Workspace"),
              tr("Commands that act on the application rather than on a drawing: files, views, draw and tool menus, options, plugins and help."), ":/icons/workspace.lci",{});
    /*
     * The factory lists these rows flat, in its own section, and this is the container they belong
     * to: attaching them here keeps their place in the sequence, which is the order the runtime
     * groups are created in.
     */
    attach(all, APPLICATION,{
        {FILES,   tr("File"),     tr("File Operations"),         ":/icons/save.lci",              ActionGroupNone, "Menu:File"},
        {VIEW,    tr("View"),     tr("View related operations"), ":/icons/zoom_in.lci",           ActionGroupShortcutConfigurable, "Menu:View"},
        {PLUGINS, tr("&Plugins"), tr("External plugins"),        ":/icons/plugin.lci",            ActionGroupNone, "Menu:Plugins"},
        {DRAW,    tr("&Draw"),    tr("CAD drafting commands"),   ":/icons/line.lci",              ActionGroupToolbarMenuConfigurable, "Menu:Draw"},
        {TOOLS,   tr("&Tools"),   tr("CAD tools"),               ":/icons/line_polygon_star.lci", ActionGroupToolbarMenuConfigurable, "Menu:Tools"},
        {WORKSPACES,  tr("Workspaces"),  tr("Workspaces operations"),       ":/icons/workspace.lci", ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:Workspace"},
    });
    // Named Views and Workspaces keep the factory's place in the sequence, but the
    // documentation nests them under the drawing document, so they hang off it here.
    attach(all, DOCUMENT, {
        {NAMED_VIEWS, tr("Named Views"), tr("Persistent Views operations"), ":/icons/visible.lci",   ActionGroupShortcutConfigurable, {}},
    });
    // Categories and Creators are two more of the factory's rows that nest deeper: under Tools.
    attach(all, TOOLS, {
        {CATEGORIES, tr("Categories"), tr("CAD tool categories"),               ":/icons/line_polygon_star.lci", ActionGroupNone, {}},
        {CREATORS,   tr("Creators"),   tr("Custom toolbars and menus creator"), ":/icons/create_toolbar.lci",    ActionGroupNone, {}},
    });
    attach(all, APPLICATION, {
        {OPTIONS, tr("Options"), tr("Options management"), ":/icons/settings.lci", ActionGroupShortcutConfigurable, "Menu:Options"},
    });
    // Interactive Pick belongs to the precision container, though the factory lists it here.
    attach(all, PRECISION, {
        {INTERACTIVE_PICK, tr("Interactive"), tr("Interactive Pick"), ":/icons/interactive_pick_point.lci", ActionGroupToolGroup, {}},
    });
    attach(all, APPLICATION, {
        {HELP, tr("Help"), tr("Help and Online Documentation"), ":/icons/help.lci", ActionGroupShortcutConfigurable, "Menu:Help"},
    });

    // ---------------------------------------------------------------- structural submenus
    // Import and Export are submenus of File here, though the factory gives them a section of
    // their own: a node may carry actions and still own children.
    attach(all, FILES, {
        {IMPORT, tr("Import"), tr("Import operations"), ":/icons/import.lci", ActionGroupNone, "Menu:Import"},
        {EXPORT, tr("Export"), tr("Export operations"), ":/icons/export.lci", ActionGroupNone, "Menu:Export"},
    });
    attach(all, VIEW, {
        {VIEWS_RESTORE, tr("&Views Restore"), tr("Restore saved views"), ":/icons/nview_visible.lci", ActionGroupNone, "Menu:ViewsRestore"},
    });

    // ---------------------------------------------------------------- interface
    container(all, INTERFACE, tr("Interface"),
              tr("Visibility toggles for the window itself: tool windows, CAD tool windows, the tool options bar, dock and toolbar areas."),
   ":/icons/workspace.lci",{
        // The two toggle collections carry no icon in the factory, so they carry none here.
        {DOCK_AREAS, tr("Dock Areas"),    tr("Toggle dock areas"),    {}, ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:DockAreas"},
        {TB_AREAS,   tr("Toolbar Areas"), tr("Toggle toolbar areas"), {}, ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:ToolbarAreas"},
    });
    // Online Docs is listed under the widget toggles in the factory; here it is a child of Help.
    // It keeps that position, which is why the remaining toggles follow it in their own list
    // instead of closing the container above.
    attach(all, HELP, {
        {ONLINE_DOCS, tr("On&line Docs"), tr("Online documentation links"), ":/icons/help.lci", ActionGroupNone, "Menu:OnlineDocs"},
    });
    attach(all, INTERFACE, {
        {DOCK_WIDGETS,     tr("Tool Windows"),     tr("Tool Windows visibility toggles"),     ":/icons/tool_windows_palette.lci", ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:DockWidgets"},
        {CAD_DOCK_WIDGETS, tr("CAD Tool Windows"), tr("CAD Tool Windows visibility toggles"), ":/icons/dockwidgets_left.lci",     ActionGroupShortcutConfigurable | ActionGroupToolbarMenuConfigurable, "Menu:CadDockWidgets"},
        {TOOL_OPTIONS,     tr("Tool Options"),     tr("Active Tool Options bar"),             ":/icons/tool_options.lci",         ActionGroupShortcutConfigurable, {}},
        {BUILTIN_SYSTEM,   tr("System Built-in"),  tr("Built-in System & Canvas Shortcuts"),  ":/icons/info_cursor_enable.lci",   ActionGroupShortcutConfigurable, {}},
    });

    /*
     * The selection pointer is documented although it owns no menu entry: it is the action the
     * drawing area rests in whenever no tool runs. The row is added last because its factory row
     * is the last row of the ActionGroupInfo table as well, and the two lists have to agree.
     */
    attach(all, BUILTIN, {
        {POINTER, tr("No Tool Behavior"), tr("Default behaviour of the graphic view when no tool is active - the pointer that picks, moves and reshapes what the drawing already holds"), ":/icons/cursor.lci", ActionGroupNone, {}},
    });

    /*
     * One check over what was actually built, in place of a check per call: every node names
     * exactly one id space. A group's id doubles as its token and that token has to be an
     * LC_GroupNames value; a container's id must be a Containers value and not a token. Both id
     * spaces hold plain strings, so a constant in the wrong slot is caught here rather than by
     * the compiler. Eight containers and the fifty-two tokens;
     * registry.validateGroups() re-checks the same numbers from the outside, and so does
     * tools/validate_action_docs.py --groups.
     */
    for (const LC_ActionGroupDescriptor *node : all) {
        if (node->isContainer()) {
            Q_ASSERT(valueOfToken(node->id()) == nullptr);   // a group token is not a container id
        } else {
            Q_ASSERT(node->id() == node->token());
            Q_ASSERT(valueOfToken(node->token()) != nullptr);
        }
    }
    Q_ASSERT(all.size() == 60);
    return all;
}
