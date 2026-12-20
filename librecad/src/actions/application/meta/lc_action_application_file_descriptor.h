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

#ifndef LC_ACTION_APPLICATION_FILE_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_FILE_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QAction>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationBackupExport {
    inline constexpr auto NAME = "BackupExport";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/save.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Export Configuration...", NAME), ICON, actions::tr("Creates an archive of application settings and custom presets."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotBackupExport(); });
        return d;
    }
}

namespace ActionApplicationBackupRestore {
    inline constexpr auto NAME = "BackupRestore";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/open.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Import Configuration...", NAME), ICON, actions::tr("Restores application settings and custom presets from an archive."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotBackupRestore(); });
        return d;
    }
}

namespace ActionApplicationBlocksImport {
    inline constexpr auto NAME = "BlocksImport";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/insert_active_block.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Block", NAME), ICON, actions::tr("Imports block geometry from external drawing files."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotImportBlock(); });
        return d;
    }
}

namespace ActionApplicationFileClose {
    inline constexpr auto NAME = "FileClose";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/close.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Close", NAME), ICON, actions::tr("Closes the active drawing window."));
        d->capabilities(ActionAvailableInPrintPreview);

        // closing a drawing is a window shortcut; the initializer connects the trigger to the
        // active sub-window, the context keeps it from firing while a dialog has the focus
        d->actionSetup([](QC_ApplicationWindow*, QAction* action, const QMap<QString, QAction*>&) {
            action->setShortcutContext(Qt::WidgetShortcut);
        });
        return d;
    }
}

namespace ActionApplicationFileCloseAll {
    inline constexpr auto NAME = "FileCloseAll";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/close_all.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Close All", NAME), ICON, actions::tr("Closes all currently opened drawing subwindows."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFileCloseAll(); });
        return d;
    }
}

namespace ActionApplicationFileExport {
    inline constexpr auto NAME = "FileExport";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/export.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Export as image", NAME), ICON, actions::tr("Exports active drawing graphics to bitmap image formats."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFileExport(); });
        return d;
    }
}

namespace ActionApplicationFileExportMakerCam {
    inline constexpr auto NAME = "FileExportMakerCam";
    inline constexpr auto TYPE = RS2::ActionFileExportMakerCam;
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ToolActionDescriptor(GROUP, NAME, TYPE);
        d->ui(actions::tr("Export as CAM/plain SVG...", NAME), ICON, actions::tr("Exports drawing paths to CAM/SVG format for CNC and laser machining."));
        d->capabilities(ActionExcludedFromRecentMenu | ActionAvailableInPrintPreview);
        return d;
    }
}

namespace ActionApplicationFileNew {
    inline constexpr auto NAME = "FileNew";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/new.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("New", NAME), ICON, actions::tr("Creates a blank untitled drawing document."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFileNewFromDefaultTemplate(); });
        return d;
    }
}

namespace ActionApplicationFileNewTemplate {
    inline constexpr auto NAME = "FileNewTemplate";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/new_from_template.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("New From Template", NAME), ICON, actions::tr("Creates a new drawing document based on a selected template."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFileNewFromTemplate(); });
        return d;
    }
}

namespace ActionApplicationFileOpen {
    inline constexpr auto NAME = "FileOpen";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/open.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Open...", NAME), ICON, actions::tr("Opens an existing DXF, DWG, or drawing file from disk."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFileOpen(); });
        return d;
    }
}

namespace ActionApplicationFilePrint {
    inline constexpr auto NAME = "FilePrint";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/print.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Print...", NAME), ICON, actions::tr("Sends active drawing or print preview layout to printer."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFilePrint(); });

        // the check mark follows the preview window: the window reports when one opens or closes
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            if (w != nullptr) {
                QObject::connect(w, &QC_ApplicationWindow::printPreviewChanged, action, &QAction::setChecked);
            }
        });
        return d;
    }
}

namespace ActionApplicationFilePrintPDF {
    inline constexpr auto NAME = "FilePrintPDF";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/export_pdf.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Export as PDF", NAME), ICON, actions::tr("Exports active drawing or preview layout directly to PDF."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFilePrintPDF(); });
        return d;
    }
}

namespace ActionApplicationFilePrintPreview {
    inline constexpr auto NAME = "FilePrintPreview";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/print_preview.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Print Preview", NAME), ICON, actions::tr("Opens interactive paper scale and plot print preview layout."));
        d->capabilities(ActionCheckable | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->slotFilePrintPreview(checked); });

        // the entry stays checked exactly while a preview window is open
        d->actionSetup([](QC_ApplicationWindow* w, QAction* action, const QMap<QString, QAction*>&) {
            if (w != nullptr) {
                QObject::connect(w, &QC_ApplicationWindow::printPreviewChanged, action, &QAction::setChecked);
            }
        });
        return d;
    }
}

namespace ActionApplicationFileQuit {
    inline constexpr auto NAME = "FileQuit";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/quit.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Quit", NAME), ICON, actions::tr("Exits the LibreCAD application."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFileQuit(); });
        return d;
    }
}

namespace ActionApplicationFileSave {
    inline constexpr auto NAME = "FileSave";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/save.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Save", NAME), ICON, actions::tr("Saves modifications in active drawing document to disk."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFileSave(); });
        return d;
    }
}

namespace ActionApplicationFileSaveAll {
    inline constexpr auto NAME = "FileSaveAll";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/save_all.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Save All...", NAME), ICON, actions::tr("Saves all currently opened drawing documents to disk."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFileSaveAll(); });
        return d;
    }
}

namespace ActionApplicationFileSaveAs {
    inline constexpr auto NAME = "FileSaveAs";
    inline constexpr auto GROUP = LC_GroupNames::FILES;
    inline constexpr auto ICON = ":/icons/save_as.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Save as...", NAME), ICON, actions::tr("Saves active drawing document under a new file path."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotFileSaveAs(); });
        return d;
    }
}


#endif
