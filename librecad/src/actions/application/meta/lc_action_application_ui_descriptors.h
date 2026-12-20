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

#ifndef LC_ACTION_APPLICATION_UI_DESCRIPTORS_H
#define LC_ACTION_APPLICATION_UI_DESCRIPTORS_H

#include <QCoreApplication>
#include <QList>

#include "lc_action_descriptor.h"

/*
 * Descriptors of the application actions that build and operate the window around the
 * drawing and have no action document of their own: the menu, sub-menu and widget tokens
 * of the file, view, named views, workspaces, UCS, block, entity layer, pen and snap
 * families, and the data-model entries of the built-in keyboard shortcuts. The window
 * entries that document themselves are generated, each from its own document or from the
 * APPLICATION_ROWS table of tools/generate_action_descriptors.py.
 *
 * Every builder creates the descriptors of the group family it names and returns them to
 * the registry, which takes ownership in add(). The entries that are menu, sub-menu or
 * widget tokens carry ActionShortcutNonEditable: they stand for a control that the menus
 * and toolbars build, not for a shortcut the user could assign.
 */
class LC_ApplicationUiDescriptors {
    Q_DECLARE_TR_FUNCTIONS(LC_ApplicationUiDescriptors)
public:
    LC_ApplicationUiDescriptors() = delete;

    static QList<LC_ActionDescriptor*> buildFileDescriptors();
    static QList<LC_ActionDescriptor*> buildViewDescriptors();
    static QList<LC_ActionDescriptor*> buildNamedViewDescriptors();
    static QList<LC_ActionDescriptor*> buildWorkspaceDescriptors();
    static QList<LC_ActionDescriptor*> buildUcsDescriptors();
    static QList<LC_ActionDescriptor*> buildBlockDescriptors();
    static QList<LC_ActionDescriptor*> buildEntityLayerDescriptors();
    static QList<LC_ActionDescriptor*> buildPenDescriptors();
    static QList<LC_ActionDescriptor*> buildSnapDescriptors();
    static QList<LC_ActionDescriptor*> buildSystemShortcutDescriptors();
};

#endif
