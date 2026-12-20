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

#include <QApplication>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLineEdit>
#include <QMessageBox>
#include <QPrintDialog>
#include <QPrinter>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QToolButton>
#include <QUrl>

#include "lc_filenameselectionservice.h"
#include "lc_printable_html.h"
#include "lc_progress_dialog.h"

LC_ExportDestinationController::LC_ExportDestinationController(QObject* parent)
    : QObject(parent) {
}

void LC_ExportDestinationController::initialize(QWidget* dialogParent,
                                                const LC_ExportDestinationWidgets& widgets,
                                                LC_ExportDestination initialDest,
                                                const LC_ExportPathSpec& pathSpec) {
    m_dialogParent = dialogParent;
    m_widgets = widgets;
    m_pathSpec = pathSpec;

    if (m_widgets.m_rbPdf != nullptr) {
        m_widgets.m_rbPdf->setChecked(initialDest == LC_ExportDestination::PdfFile);
        connect(m_widgets.m_rbPdf, &QRadioButton::toggled, this, &LC_ExportDestinationController::onDestinationChanged);
    }
    if (m_widgets.m_rbPrinter != nullptr) {
        m_widgets.m_rbPrinter->setChecked(initialDest == LC_ExportDestination::Printer);
        connect(m_widgets.m_rbPrinter, &QRadioButton::toggled, this, &LC_ExportDestinationController::onDestinationChanged);
    }
    if (m_widgets.m_rbSingleHtml != nullptr) {
        m_widgets.m_rbSingleHtml->setChecked(initialDest == LC_ExportDestination::SingleHtmlFile);
        connect(m_widgets.m_rbSingleHtml, &QRadioButton::toggled, this, &LC_ExportDestinationController::onDestinationChanged);
    }
    if (m_widgets.m_rbMultiHtml != nullptr) {
        m_widgets.m_rbMultiHtml->setChecked(initialDest == LC_ExportDestination::MultiPageHtmlDir);
        connect(m_widgets.m_rbMultiHtml, &QRadioButton::toggled, this, &LC_ExportDestinationController::onDestinationChanged);
    }

    initializeCustomizedDestinations();
    m_activePathDestination = initialDest;

    if (m_widgets.m_lePath != nullptr) {
        if (initialDest != LC_ExportDestination::Printer) {
            m_widgets.m_lePath->setText(defaultPathForDestination(initialDest));
        }
        connect(m_widgets.m_lePath, &QLineEdit::textEdited, this, &LC_ExportDestinationController::onPathTextEdited);
    }

    if (m_widgets.m_tbBrowse != nullptr) {
        connect(m_widgets.m_tbBrowse, &QToolButton::clicked, this, &LC_ExportDestinationController::onBrowseClicked);
    }

    onDestinationChanged();
}

LC_ExportDestination LC_ExportDestinationController::selectedDestination() const {
    if (m_widgets.m_rbPrinter != nullptr && m_widgets.m_rbPrinter->isChecked()) {
        return LC_ExportDestination::Printer;
    }
    if (m_widgets.m_rbSingleHtml != nullptr && m_widgets.m_rbSingleHtml->isChecked()) {
        return LC_ExportDestination::SingleHtmlFile;
    }
    if (m_widgets.m_rbMultiHtml != nullptr && m_widgets.m_rbMultiHtml->isChecked()) {
        return LC_ExportDestination::MultiPageHtmlDir;
    }
    return LC_ExportDestination::PdfFile;
}

QString LC_ExportDestinationController::pathForDestination(LC_ExportDestination dest) const {
    return savedPathForDestination(dest);
}

void LC_ExportDestinationController::saveCurrentPath() {
    const LC_ExportDestination dest = selectedDestination();
    if (dest != LC_ExportDestination::Printer && m_widgets.m_lePath != nullptr) {
        savePathForDestination(dest, m_widgets.m_lePath->text().trimmed());
    }
}

void LC_ExportDestinationController::refreshDefaultPath() {
    const LC_ExportDestination dest = selectedDestination();
    if (dest == LC_ExportDestination::Printer || m_customizedDestinations.contains(dest) || m_widgets.m_lePath == nullptr) {
        return;
    }
    if (m_pathSpec.m_defaultLeafBuilder == nullptr) {
        return;
    }
    const QString dirPath = extractDirectory(m_widgets.m_lePath->text());
    m_widgets.m_lePath->setText(QDir(dirPath).filePath(m_pathSpec.m_defaultLeafBuilder(dest)));
}

bool LC_ExportDestinationController::validateDestinationPath() {
    const LC_ExportDestination dest = selectedDestination();
    if (dest == LC_ExportDestination::Printer || m_widgets.m_lePath == nullptr) {
        return true;
    }
    if (m_widgets.m_lePath->text().trimmed().isEmpty()) {
        QMessageBox::warning(m_dialogParent, tr("Invalid Destination"), tr("Please choose a destination path."));
        return false;
    }
    return true;
}

QString LC_ExportDestinationController::sanitizeFileNamePart(const QString& rawTitle) {
    QString sanitized = rawTitle.trimmed();
    if (sanitized.isEmpty()) {
        return QString();
    }

    static const QRegularExpression invalidCharsRe(QStringLiteral("[<>:\"/\\\\|?*\\x00-\\x1F]+"));
    sanitized.replace(invalidCharsRe, QStringLiteral("-"));

    static const QRegularExpression multiSpaceRe(QStringLiteral("\\s+"));
    sanitized.replace(multiSpaceRe, QStringLiteral(" "));

    while (!sanitized.isEmpty() && (sanitized.endsWith(QLatin1Char('.')) || sanitized.endsWith(QLatin1Char(' '))
                                    || sanitized.endsWith(QLatin1Char('-')))) {
        sanitized.chop(1);
    }
    while (!sanitized.isEmpty() && (sanitized.startsWith(QLatin1Char('.')) || sanitized.startsWith(QLatin1Char(' '))
                                    || sanitized.startsWith(QLatin1Char('-')))) {
        sanitized.remove(0, 1);
    }

    return sanitized;
}

QString LC_ExportDestinationController::leafNameForPath(const QString& rawPath) {
    const QString clean = QDir::cleanPath(rawPath.trimmed());
    if (clean.isEmpty()) {
        return QString();
    }
    const QFileInfo fi(clean);
    if (fi.isRoot()) {
        return QString();
    }
    return fi.fileName();
}

QString LC_ExportDestinationController::extractDirectory(const QString& rawPath) {
    const QString trimmed = rawPath.trimmed();
    const QString clean = QDir::cleanPath(trimmed);
    if (!clean.isEmpty()) {
        const QFileInfo fi(clean);
        if (fi.isRoot()) {
            return clean;
        }
        const QString parentPath = fi.path();
        if (!parentPath.isEmpty() && parentPath != QStringLiteral(".")) {
            return parentPath;
        }
        if (trimmed.startsWith(QStringLiteral("./")) || trimmed.startsWith(QStringLiteral(".\\"))) {
            return parentPath;
        }
    }
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

void LC_ExportDestinationController::onDestinationChanged() {
    const LC_ExportDestination dest = selectedDestination();
    if (dest != m_activePathDestination) {
        if (m_activePathDestination != LC_ExportDestination::Printer && m_widgets.m_lePath != nullptr) {
            savePathForDestination(m_activePathDestination, m_widgets.m_lePath->text().trimmed());
        }
        m_activePathDestination = dest;
        if (dest != LC_ExportDestination::Printer && m_widgets.m_lePath != nullptr) {
            m_widgets.m_lePath->setText(defaultPathForDestination(dest));
        }
    }

    const bool isPrint = (dest == LC_ExportDestination::Printer);
    const bool isPdfOrPrint = (dest == LC_ExportDestination::PdfFile) || isPrint;

    if (m_widgets.m_lblDestPath != nullptr) {
        m_widgets.m_lblDestPath->setEnabled(!isPrint);
    }
    if (m_widgets.m_lePath != nullptr) {
        m_widgets.m_lePath->setEnabled(!isPrint);
    }
    if (m_widgets.m_tbBrowse != nullptr) {
        m_widgets.m_tbBrowse->setEnabled(!isPrint);
    }

    for (QWidget* w : m_widgets.m_printOnlyWidgets) {
        if (w != nullptr) {
            w->setEnabled(isPdfOrPrint);
        }
    }
    for (QWidget* w : m_widgets.m_nonPrintWidgets) {
        if (w != nullptr) {
            w->setEnabled(!isPrint);
        }
    }

    if (m_widgets.m_buttonBox != nullptr) {
        auto* okBtn = m_widgets.m_buttonBox->button(QDialogButtonBox::Ok);
        if (okBtn != nullptr) {
            if (dest == LC_ExportDestination::Printer) {
                okBtn->setText(tr("Print..."));
            }
            else if (dest == LC_ExportDestination::PdfFile) {
                okBtn->setText(tr("Export PDF"));
            }
            else {
                okBtn->setText(tr("Export HTML"));
            }
        }
    }
}

void LC_ExportDestinationController::onPathTextEdited(const QString& text) {
    const LC_ExportDestination dest = selectedDestination();
    if (dest == LC_ExportDestination::Printer) {
        return;
    }

    if (text.trimmed().isEmpty()) {
        m_customizedDestinations.remove(dest);
        return;
    }

    const QString currentLeaf = leafNameForPath(text);
    const QString expectedLeaf = (m_pathSpec.m_defaultLeafBuilder != nullptr)
                                     ? m_pathSpec.m_defaultLeafBuilder(dest)
                                     : QString();
    if (currentLeaf != expectedLeaf) {
        m_customizedDestinations.insert(dest);
    }
    else {
        m_customizedDestinations.remove(dest);
    }
}

void LC_ExportDestinationController::onBrowseClicked() {
    if (m_widgets.m_lePath == nullptr) {
        return;
    }

    const LC_ExportDestination dest = selectedDestination();
    const QString currentPath = m_widgets.m_lePath->text();
    const QString oldLeaf = leafNameForPath(currentPath);
    QString selectedPath;

    if (dest == LC_ExportDestination::MultiPageHtmlDir) {
        const QString title = !m_pathSpec.m_htmlDirBrowseTitle.isEmpty()
                                  ? m_pathSpec.m_htmlDirBrowseTitle
                                  : tr("Select HTML Output Folder");
        selectedPath = QFileDialog::getExistingDirectory(m_dialogParent, title, currentPath.trimmed());
    }
    else if (dest == LC_ExportDestination::SingleHtmlFile) {
        const QString filter = tr("HTML Documents (*.html *.htm);;All Files (*.*)");
        QString path = currentPath;
        const QString fallbackName = (m_pathSpec.m_defaultLeafBuilder != nullptr)
                                         ? m_pathSpec.m_defaultLeafBuilder(dest)
                                         : QString();
        const QString title = !m_pathSpec.m_htmlBrowseTitle.isEmpty()
                                  ? m_pathSpec.m_htmlBrowseTitle
                                  : tr("Save HTML");
        LC_FileNameSelectionService::doObtainFileName(m_dialogParent, path, false, QStringLiteral("html"), fallbackName,
                                                      QString(), title, filter);
        selectedPath = path;
    }
    else {
        const QString filter = tr("PDF Documents (*.pdf);;All Files (*.*)");
        QString path = currentPath;
        const QString fallbackName = (m_pathSpec.m_defaultLeafBuilder != nullptr)
                                         ? m_pathSpec.m_defaultLeafBuilder(dest)
                                         : QString();
        const QString title = !m_pathSpec.m_pdfBrowseTitle.isEmpty()
                                  ? m_pathSpec.m_pdfBrowseTitle
                                  : tr("Save PDF");
        LC_FileNameSelectionService::doObtainFileName(m_dialogParent, path, false, QStringLiteral("pdf"), fallbackName,
                                                      QString(), title, filter);
        selectedPath = path;
    }

    if (!selectedPath.isEmpty()) {
        m_widgets.m_lePath->setText(selectedPath);
        const QString newLeaf = leafNameForPath(selectedPath);
        const bool isAutoLeaf = (m_pathSpec.m_isAutoLeafChecker != nullptr)
                                    ? m_pathSpec.m_isAutoLeafChecker(dest, newLeaf)
                                    : false;
        if (newLeaf != oldLeaf && !isAutoLeaf) {
            m_customizedDestinations.insert(dest);
        }
        else if (newLeaf == oldLeaf && isAutoLeaf) {
            m_customizedDestinations.remove(dest);
        }
    }
}

QString LC_ExportDestinationController::savedPathForDestination(LC_ExportDestination dest) const {
    switch (dest) {
        case LC_ExportDestination::PdfFile: {
            return m_pathSpec.m_pdfFilePath;
        }
        case LC_ExportDestination::SingleHtmlFile: {
            return m_pathSpec.m_htmlFilePath;
        }
        case LC_ExportDestination::MultiPageHtmlDir: {
            return m_pathSpec.m_htmlDirPath;
        }
        case LC_ExportDestination::Printer: {
            break;
        }
    }
    return QString();
}

void LC_ExportDestinationController::savePathForDestination(LC_ExportDestination dest, const QString& path) {
    switch (dest) {
        case LC_ExportDestination::PdfFile: {
            m_pathSpec.m_pdfFilePath = path;
            break;
        }
        case LC_ExportDestination::SingleHtmlFile: {
            m_pathSpec.m_htmlFilePath = path;
            break;
        }
        case LC_ExportDestination::MultiPageHtmlDir: {
            m_pathSpec.m_htmlDirPath = path;
            break;
        }
        case LC_ExportDestination::Printer: {
            break;
        }
    }
}

QString LC_ExportDestinationController::defaultPathForDestination(LC_ExportDestination dest) const {
    if (dest == LC_ExportDestination::Printer) {
        return QString();
    }

    const QString savedPath = savedPathForDestination(dest);
    if (m_customizedDestinations.contains(dest) && !savedPath.trimmed().isEmpty()) {
        return savedPath;
    }

    const QString dirPath = extractDirectory(savedPath);
    const QString leaf = (m_pathSpec.m_defaultLeafBuilder != nullptr)
                             ? m_pathSpec.m_defaultLeafBuilder(dest)
                             : QString();
    return QDir(dirPath).filePath(leaf);
}

void LC_ExportDestinationController::initializeCustomizedDestinations() {
    m_customizedDestinations.clear();
    if (m_pathSpec.m_isAutoLeafChecker == nullptr) {
        return;
    }

    const LC_ExportDestination pathDestinations[] = {
        LC_ExportDestination::PdfFile,
        LC_ExportDestination::SingleHtmlFile,
        LC_ExportDestination::MultiPageHtmlDir
    };

    for (const LC_ExportDestination dest : pathDestinations) {
        const QString savedPath = savedPathForDestination(dest);
        if (!savedPath.trimmed().isEmpty()) {
            const QString leafName = leafNameForPath(savedPath);
            if (!m_pathSpec.m_isAutoLeafChecker(dest, leafName)) {
                m_customizedDestinations.insert(dest);
            }
        }
    }
}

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

bool LC_PrintExportHelper::preparePrinter(QWidget* parent,
                                          QPrinter& printer,
                                          const LC_PrintablePageOptions& pageOptions,
                                          bool toPdf,
                                          const QString& pdfFilePath,
                                          const QString& printDialogTitle) {
    LC_PrintableHtmlRenderer::configurePrinter(printer, pageOptions, toPdf, pdfFilePath);

    if (!toPdf) {
        QPrintDialog printDialog(&printer, parent);
        printDialog.setWindowTitle(printDialogTitle);
        if (printDialog.exec() != QDialog::Accepted) {
            return false;
        }
    }

    return true;
}

std::unique_ptr<LC_ProgressDialog> LC_PrintExportHelper::createProgressDialog(QWidget* parent,
                                                                              const QString& dlgName,
                                                                              const QString& windowTitle,
                                                                              const QString& initialLabel,
                                                                              int maximum) {
    auto progress = std::make_unique<LC_ProgressDialog>(parent, dlgName, initialLabel, tr("Cancel"), 0, maximum);
    progress->setWindowTitle(windowTitle);
    progress->setWindowModality(Qt::WindowModal);
    progress->setMinimumDuration(250);
    progress->setCancelButtonVisible(true);
    progress->setValue(0);
    return progress;
}

bool LC_PrintExportHelper::updateProgress(LC_ProgressDialog* progress, int value, const QString& label) {
    if (progress == nullptr) {
        return true;
    }
    if (!label.isEmpty()) {
        progress->setLabelText(label);
    }
    progress->setValue(value);
    QApplication::processEvents();
    return !progress->wasCanceled();
}

bool LC_PrintExportHelper::writeHtmlFile(QWidget* parent,
                                         const QString& filePath,
                                         const QString& content,
                                         QStringList& createdFiles) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(parent, tr("Export Failed"), tr("Could not write HTML file:\n%1").arg(filePath));
        return false;
    }
    const QByteArray bytes = content.toUtf8();
    const qint64 written = file.write(bytes);
    file.close();
    if (written != bytes.size()) {
        QFile::remove(filePath);
        QMessageBox::warning(parent, tr("Export Failed"), tr("Could not write HTML file:\n%1").arg(filePath));
        return false;
    }
    createdFiles.append(filePath);
    return true;
}

void LC_PrintExportHelper::cleanupHtmlExportArtifacts(const QStringList& createdFiles,
                                                      const QString& createdAssetsDir,
                                                      const QString& createdOutDir) {
    for (const QString& filePath : createdFiles) {
        if (!filePath.isEmpty() && QFile::exists(filePath)) {
            QFile::remove(filePath);
        }
    }
    if (!createdAssetsDir.isEmpty()) {
        QDir().rmdir(createdAssetsDir);
    }
    if (!createdOutDir.isEmpty()) {
        QDir().rmdir(createdOutDir);
    }
}
