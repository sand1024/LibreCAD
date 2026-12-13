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

#ifndef LC_DLG_HELP_EXPORT_OPTIONS_H
#define LC_DLG_HELP_EXPORT_OPTIONS_H

#include <memory>

#include "lc_dialog.h"
#include "lc_help_export_options.h"

namespace Ui {
    class LC_DlgHelpExportOptions;
}

class LC_DlgHelpExportOptions : public LC_Dialog {
    Q_OBJECT public:
    explicit LC_DlgHelpExportOptions(QWidget* parent, LC_HelpExportOptions& options);
    ~LC_DlgHelpExportOptions() override;

private slots:
    void onDestinationChanged();
    void onBrowsePdfClicked();
    void validateAndAccept();

private:
    QString defaultFileName() const;
    QString defaultHtmlFileName() const;
    QString defaultHtmlDirName() const;
    LC_HelpExportDestination selectedDestination() const;
    QString defaultPathForDestination(LC_HelpExportDestination dest) const;
    void savePathForDestination(LC_HelpExportDestination dest, const QString& path);

    std::unique_ptr<Ui::LC_DlgHelpExportOptions> ui;
    LC_HelpExportOptions& m_options;
    LC_HelpExportDestination m_activePathDestination{LC_HelpExportDestination::PdfFile};
};

#endif
