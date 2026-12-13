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

#include "lc_structured_doc_descriptor.h"

#include <algorithm>
#include <utility>

LC_StructuredDocBlock::LC_StructuredDocBlock(Kind kind)
    : m_kind(kind) {
}

LC_StructuredDocSection::LC_StructuredDocSection(QString id, QString title, int level)
    : m_id(std::move(id))
    , m_title(std::move(title))
    , m_level(std::clamp(level, 2, 3)) {
}

void LC_StructuredDocSection::setLevel(int level) {
    m_level = std::clamp(level, 2, 3);
}

LC_StructuredDocGroup::LC_StructuredDocGroup(QString id, QString title)
    : m_id(std::move(id))
    , m_title(std::move(title)) {
}

LC_StructuredDocDescriptor::LC_StructuredDocDescriptor(QString id, QString title)
    : m_id(std::move(id))
    , m_title(std::move(title)) {
}
