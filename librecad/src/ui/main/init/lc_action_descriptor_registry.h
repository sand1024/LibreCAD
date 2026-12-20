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

#ifndef LC_ACTIONDESCRIPTOR_REGISTRY_H
#define LC_ACTIONDESCRIPTOR_REGISTRY_H

#include "lc_action_descriptor_registry_base.h"

/*
 * Concrete registry of the core (application) action descriptors. This is the
 * single place where the set of core actions is wired into the registry; each
 * category has its own private registerXxx() method for readability.
 */
class LC_ActionDescriptorRegistry : public LC_ActionDescriptorRegistryBase {
public:

protected:
    void loadContent() override;

private:
    /*
     * The documentation tree is registered before any action, because a consumer asks
     * actionsOfGroupTree() for a node and everything below it: the tree has to be complete
     * before the first descriptor arrives, not only by the time the last one has.
     */
    void registerActionGroups();
    void registerDefaultActions();
    void registerApplicationUiActions();
    // Takes ownership of the descriptors a family builder hands over; the builders of the
    // window family create the rows, add() owns them from here.
    void addDescriptors(const QList<LC_ActionDescriptor*>& descriptors);
    void registerDrawLineActions();
    void registerEditActions();
    void registerInfoActions();
    void registerMiscActions();
    void registerModifyActions();
    void registerPolygonActions();
    void registerPolylineActions();
    void registerRectActions();
    void registerSelectionActions();
    void registerSplineActions();
    void registerZoomActions();
    void registerLayerActions();
    void registerBlockActions();
    void registerEntityInfoActions();
    void registerOptionsActions();
    void registerRelZeroActions();
    void registerUcsListActions();
    void registerPenActions();
    void registerDimensionsActions();
    void registerPointActions();
    void registerCurveActions();
    void registerLineActions();
    void registerPickActions();
    void registerArcActions();
    void registerCircleActions();
    void registerEllipseActions();
    void registerHatchActions();
    void registerImageActions();
    void registerTextActions();
    void registerSnapActions();
    void registerApplicationFileActions();
    void registerApplicationHelpActions();
    void registerApplicationInfoCursorActions();
    void registerApplicationLayoutActions();
    void registerApplicationNamedViewsActions();
    void registerApplicationOptionsActions();
    void registerApplicationViewActions();
    void registerApplicationWorkspacesActions();
    void registerApplicationRelZeroActions();
    void registerApplicationRelativeInputActions();
    void registerApplicationRestrictionActions();
    void registerApplicationSnapActions();
    void registerApplicationSnapExtrasActions();
    void registerApplicationVisualSnapActions();
    void registerApplicationEditActions();
};

#endif
