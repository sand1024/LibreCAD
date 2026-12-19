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

#include "lc_print_export_helper.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>


void LC_PrintExportHelper::showCompletionConfirmation(QWidget* parent,
                                                      bool isPdf,
                                                      const QString& filePath,
                                                      const QString& pdfSuccessText,
                                                      const QString& printSuccessText) {
    if (isPdf) {
        const QFileInfo fileInfo(filePath);
        const QString absFile = fileInfo.absoluteFilePath();
        showExportCompletionConfirmation(parent,
                                         pdfSuccessText,
                                         absFile,
                                         fileInfo.absolutePath(),
                                         absFile,
                                         tr("Open PDF"));
    }
    else {
        QMessageBox::information(parent, tr("Print Complete"), printSuccessText);
    }
}

void LC_PrintExportHelper::showExportCompletionConfirmation(QWidget* parent,
                                                            const QString& successText,
                                                            const QString& displayPath,
                                                            const QString& folderPath,
                                                            const QString& filePath,
                                                            const QString& openFileLabel) {
    const QString nativePath = QDir::toNativeSeparators(displayPath);
    QMessageBox msgBox(parent);
    msgBox.setWindowTitle(tr("Export Complete"));
    msgBox.setIcon(QMessageBox::Information);
    msgBox.setText(successText);
    msgBox.setInformativeText(nativePath);

    const auto* btnOpenFolder = !folderPath.isEmpty()
                                    ? msgBox.addButton(tr("Open Folder"), QMessageBox::ActionRole)
                                    : nullptr;
    const auto* btnOpenFile = (!filePath.isEmpty() && !openFileLabel.isEmpty())
                                  ? msgBox.addButton(openFileLabel, QMessageBox::ActionRole)
                                  : nullptr;
    msgBox.addButton(QMessageBox::Close);

    msgBox.exec();

    if (btnOpenFolder != nullptr && msgBox.clickedButton() == btnOpenFolder) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(folderPath));
    }
    else if (btnOpenFile != nullptr && msgBox.clickedButton() == btnOpenFile) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
    }
}
