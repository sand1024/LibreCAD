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

#ifndef LC_CATEGORY_SCOPE_INTERFACE_H
#define LC_CATEGORY_SCOPE_INTERFACE_H

#include <QString>
#include <functional>

class QWidget;

class LC_CategoryScopeInterface {
public:
    virtual ~LC_CategoryScopeInterface() = default;

    // --- Shared UI Slots ---
    virtual QWidget* getSharedTopBarWidget() { return nullptr; }
    virtual QWidget* getSharedHeaderWidget() { return nullptr; }
    virtual QWidget* getSharedPreviewWidget() { return nullptr; }
    virtual QWidget* getSharedBottomWidget() { return nullptr; }

    // --- Scope-level Read-Only & Gating ---
    virtual bool isGated() const { return false; }
    virtual bool isReadOnly() const { return false; }
    virtual bool disablesHeaderOnReadOnly() const { return true; }

    virtual QString gatedMessage() const { return QString(); }
    virtual QString gatedIcon() const { return QString(); }
    virtual QString gatedActionText() const { return QString(); }
    virtual std::function<void()> gatedActionCallback() const { return nullptr; }
};

#endif
