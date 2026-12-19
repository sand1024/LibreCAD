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

#include "lc_action_descriptor_help_loader.h"

#include "lc_action_descriptor.h"
#include "lc_action_descriptor_md_parser.h"
#include "rs_debug.h"

#include "lc_action_descriptor_help_loader.h"

#include "lc_action_descriptor.h"
#include "lc_action_descriptor_md_parser.h"
#include "rs_debug.h"
#include "rs_system.h"

LC_ActionDescriptorHelpLoader::LC_ActionDescriptorHelpLoader()
    : LC_HelpLoaderBase(RS_SYSTEM->helpResourcePrefixes(QStringLiteral("reference/actions"))) {
}

LC_ActionDescriptorHelpLoader::LC_ActionDescriptorHelpLoader(const QString& resourcePrefix,
                                                             const QString& fallbackPrefix)
    : LC_HelpLoaderBase(resourcePrefix, fallbackPrefix) {
}

LC_ActionDescriptorHelpLoader::LC_ActionDescriptorHelpLoader(const QStringList& resourcePrefixes)
    : LC_HelpLoaderBase(resourcePrefixes) {
}

LC_HelpLoadResult LC_ActionDescriptorHelpLoader::fillHelp(LC_ActionDescriptor& descriptor, bool allowPartialHelp) const {
    LC_HelpLoadResult result;
    result.m_actionId = descriptor.id();

    if (descriptor.id().isEmpty()) {
        const QString msg = QStringLiteral("Cannot load help for action descriptor with empty id");
        LC_ERR << msg;
        result.m_status = LC_HelpLoadStatus::ParseError;
        result.m_errors.append(msg);
        return result;
    }

    const QString resourcePath = resolveExistingResourcePath(descriptor.id());
    if (resourcePath.isEmpty()) {
        result.m_status = LC_HelpLoadStatus::NotFound;
        return result;
    }

    QByteArray content;
    QString readError;
    if (!loadResource(resourcePath, content, &readError)) {
        LC_ERR << descriptor.id() << ":" << readError;
        result.m_status = LC_HelpLoadStatus::ParseError;
        result.m_errors.append(readError);
        return result;
    }

    if (content.trimmed().isEmpty()) {
        const QString msg = QStringLiteral("Help resource '%1' is empty").arg(resourcePath);
        LC_ERR << descriptor.id() << ":" << msg;
        result.m_status = LC_HelpLoadStatus::ParseError;
        result.m_errors.append(msg);
        return result;
    }

    descriptor.clearHelp();

    const QString logContext = QStringLiteral("%1 (%2)").arg(descriptor.id(), resourcePath);

    QStringList parseErrors;
    if (!LC_ActionDescriptorMdParser::parse(content, descriptor, &parseErrors, allowPartialHelp)) {
        logErrors(logContext, parseErrors);
        result.m_status = LC_HelpLoadStatus::ParseError;
        result.m_errors = parseErrors;
        return result;
    }

    const QStringList validationErrors = descriptor.validate();
    if (!validationErrors.isEmpty()) {
        logErrors(logContext, validationErrors);
        if (!allowPartialHelp) {
            descriptor.clearHelp();
        }
        result.m_status = LC_HelpLoadStatus::ValidationError;
        result.m_errors = validationErrors;
        return result;
    }

    result.m_status = LC_HelpLoadStatus::Success;
    return result;
}
