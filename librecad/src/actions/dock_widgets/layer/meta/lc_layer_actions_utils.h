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

#ifndef LC_ACTIONCREATION_H
#define LC_ACTIONCREATION_H

#include "lc_actioncontext.h"
#include "rs_document.h"
#include "rs_layer.h"
#include "rs_layerlist.h"

/*
 * Constructor arguments that a factory case cannot spell as `new Class(args)` because
 * they are read at creation time from the caller's payload or from the drawing the
 * action context points at. The descriptor of such an action creates it in its
 * doCreateInstance() override, and reaches the rules here instead of repeating them:
 * one place to read, one place to change.
 */
namespace LC_LayerActionsUtils {
    /*
     * The layer a layer-toggling action works on: the layer handed over in the payload
     * when the caller passes one (a click in the layer list), the active layer of the
     * document otherwise. nullptr when there is no such layer, so the caller can decline
     * to create the action.
     */
    inline RS_Layer *requestedLayer(LC_ActionContext *ctx, void *data) {
        if (data != nullptr) {
            return static_cast<RS_Layer *>(data);
        }
        if (ctx == nullptr) {
            return nullptr;
        }
        RS_Document *document = ctx->getDocument();
        if (document == nullptr) {
            return nullptr;
        }
        // An entity reports the document that owns it; take that, not the container it
        // was reached through, exactly as the factory always did.
        document = document->getDocument();
        if (document == nullptr || document->getLayerList() == nullptr) {
            return nullptr;
        }
        return document->getLayerList()->getActive();
    }
}

#endif
