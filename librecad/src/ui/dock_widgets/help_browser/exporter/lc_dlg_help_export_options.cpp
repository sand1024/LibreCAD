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

#include "lc_dlg_help_export_options.h"
#include "ui_lc_dlg_help_export_options.h"

#include <QMessageBox>
#include <QFileInfo>
#include <QFileDialog>
#include <QRegularExpression>
#include <QPushButton>
#include <QStandardPaths>

#include "lc_help_font_picker_helper.h"
#include "lc_help_browser_widget_options.h"
#include "lc_filenameselectionservice.h"

LC_DlgHelpExportOptions::LC_DlgHelpExportOptions(QWidget* parent, LC_HelpExportOptions& options)
    : LC_Dialog(parent, "DocsPdfOptions"), ui(std::make_unique<Ui::LC_DlgHelpExportOptions>()), m_options(options) {
    ui->setupUi(this);

    m_options.load();

    const bool hasCurrentPage = !m_options.m_currentPageLabel.isEmpty();
    ui->rbScopeCurrentPage->setEnabled(hasCurrentPage);
    ui->rbScopeCurrentPage->setText(hasCurrentPage ? tr("Current page (%1)").arg(m_options.m_currentPageLabel) : tr("Current page"));

    const bool hasParentGroup = !m_options.m_parentGroupLabel.isEmpty();
    ui->rbScopeParentGroup->setEnabled(hasParentGroup);
    ui->rbScopeParentGroup->setText(hasParentGroup ? tr("Parent group (%1)").arg(m_options.m_parentGroupLabel) : tr("Parent group"));

    if (m_options.m_scope == LC_HtmlExportScope::CurrentPage && hasCurrentPage) {
        ui->rbScopeCurrentPage->setChecked(true);
    }
    else if (m_options.m_scope == LC_HtmlExportScope::ParentGroup && hasParentGroup) {
        ui->rbScopeParentGroup->setChecked(true);
    }
    else {
        ui->rbScopeWholeManual->setChecked(true);
    }

    const bool isLetter = (m_options.m_paperSize == LC_HelpPrintPaperSize::Letter);
    ui->rbLetter->setChecked(isLetter);
    ui->rbA4->setChecked(!isLetter);

    ui->rbLandscape->setChecked(m_options.m_isLandscape);
    ui->rbPortrait->setChecked(!m_options.m_isLandscape);

    ui->rbPdf->setChecked(m_options.m_destination == LC_HelpExportDestination::PdfFile);
    ui->rbPrinter->setChecked(m_options.m_destination == LC_HelpExportDestination::Printer);
    ui->rbSingleHtml->setChecked(m_options.m_destination == LC_HelpExportDestination::SingleHtmlFile);
    ui->rbMultiHtml->setChecked(m_options.m_destination == LC_HelpExportDestination::MultiPageHtmlDir);

    initializeCustomizedDestinations();

    m_activePathDestination = m_options.m_destination;
    ui->lePdfPath->setText(defaultPathForDestination(m_options.m_destination));

    ui->cbIncludeToc->setChecked(m_options.m_includeToc);
    ui->cbIncludeActionToc->setChecked(m_options.m_includeActionToc);
    ui->cbIncludeLegend->setChecked(m_options.m_includePlaceholderLegend);
    ui->cbIncludeInvocation->setChecked(m_options.m_includeInvocation);
    ui->cbShowRelatedActions->setChecked(m_options.m_showRelatedActions);
    ui->cbOneTopicPerPage->setChecked(m_options.m_oneTopicPerPage);
    ui->cbIncludeNavigationLinks->setChecked(m_options.m_includeNavigationLinks);
    ui->sbFontSize->setValue(m_options.m_bodyFontPt);

    LC_HelpFontPickerHelper::setup(ui->cbOverridePrimaryFont, ui->fcbPrimaryFont, false, m_options.m_primaryFontFamily,
                                   CFG_WidgetHelpBrowser::o_primaryFontFamily);
    LC_HelpFontPickerHelper::setup(ui->cbOverrideMonospaceFont, ui->fcbMonospaceFont, true, m_options.m_monospaceFontFamily,
                                   CFG_WidgetHelpBrowser::o_monospaceFontFamily);

    connect(ui->rbPdf, &QRadioButton::toggled, this, &LC_DlgHelpExportOptions::onDestinationChanged);
    connect(ui->rbPrinter, &QRadioButton::toggled, this, &LC_DlgHelpExportOptions::onDestinationChanged);
    connect(ui->rbSingleHtml, &QRadioButton::toggled, this, &LC_DlgHelpExportOptions::onDestinationChanged);
    connect(ui->rbMultiHtml, &QRadioButton::toggled, this, &LC_DlgHelpExportOptions::onDestinationChanged);
    connect(ui->rbScopeWholeManual, &QRadioButton::toggled, this, &LC_DlgHelpExportOptions::onScopeToggled);
    connect(ui->rbScopeCurrentPage, &QRadioButton::toggled, this, &LC_DlgHelpExportOptions::onScopeToggled);
    connect(ui->rbScopeParentGroup, &QRadioButton::toggled, this, &LC_DlgHelpExportOptions::onScopeToggled);
    connect(ui->lePdfPath, &QLineEdit::textEdited, this, &LC_DlgHelpExportOptions::onPathTextEdited);
    connect(ui->tbBrowsePdf, &QToolButton::clicked, this, &LC_DlgHelpExportOptions::onBrowsePdfClicked);
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &LC_DlgHelpExportOptions::validateAndAccept);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &LC_Dialog::reject);

    onDestinationChanged();
}

LC_DlgHelpExportOptions::~LC_DlgHelpExportOptions() = default;

QString LC_DlgHelpExportOptions::defaultFileName() const {
    return tr("LibreCAD - Reference Manual.pdf");
}

QString LC_DlgHelpExportOptions::defaultHtmlFileName() const {
    return tr("LibreCAD - Reference Manual.html");
}

QString LC_DlgHelpExportOptions::defaultHtmlDirName() const {
    return tr("LibreCAD - Reference Manual HTML");
}

LC_HelpExportDestination LC_DlgHelpExportOptions::selectedDestination() const {
    if (ui->rbPrinter->isChecked()) {
        return LC_HelpExportDestination::Printer;
    }
    if (ui->rbSingleHtml->isChecked()) {
        return LC_HelpExportDestination::SingleHtmlFile;
    }
    if (ui->rbMultiHtml->isChecked()) {
        return LC_HelpExportDestination::MultiPageHtmlDir;
    }
    return LC_HelpExportDestination::PdfFile;
}


void LC_DlgHelpExportOptions::savePathForDestination(LC_HelpExportDestination dest, const QString& path) {
    switch (dest) {
        case LC_HelpExportDestination::PdfFile: {
            m_options.m_pdfFilePath = path;
            break;
        }
        case LC_HelpExportDestination::SingleHtmlFile: {
            m_options.m_htmlFilePath = path;
            break;
        }
        case LC_HelpExportDestination::MultiPageHtmlDir: {
            m_options.m_htmlDirPath = path;
            break;
        }
        case LC_HelpExportDestination::Printer: {
            break;
        }
    }
}

void LC_DlgHelpExportOptions::onDestinationChanged() {
    const LC_HelpExportDestination dest = selectedDestination();
    if (dest != m_activePathDestination) {
        if (m_activePathDestination != LC_HelpExportDestination::Printer) {
            savePathForDestination(m_activePathDestination, ui->lePdfPath->text().trimmed());
        }
        m_activePathDestination = dest;
        if (dest != LC_HelpExportDestination::Printer) {
            ui->lePdfPath->setText(defaultPathForDestination(dest));
        }
    }

    const bool isPrint = (dest == LC_HelpExportDestination::Printer);
    const bool isPdfOrPrint = (dest == LC_HelpExportDestination::PdfFile) || isPrint;

    ui->lblDestPath->setEnabled(!isPrint);
    ui->lePdfPath->setEnabled(!isPrint);
    ui->tbBrowsePdf->setEnabled(!isPrint);

    ui->gbPaperSize->setEnabled(isPdfOrPrint);
    ui->gbOrientation->setEnabled(isPdfOrPrint);
    ui->cbOneTopicPerPage->setEnabled(isPdfOrPrint);
    ui->cbIncludeNavigationLinks->setEnabled(!isPrint);

    auto* okBtn = ui->buttonBox->button(QDialogButtonBox::Ok);
    if (okBtn != nullptr) {
        if (dest == LC_HelpExportDestination::Printer) {
            okBtn->setText(tr("Print..."));
        }
        else if (dest == LC_HelpExportDestination::PdfFile) {
            okBtn->setText(tr("Export PDF"));
        }
        else {
            okBtn->setText(tr("Export HTML"));
        }
    }
}



void LC_DlgHelpExportOptions::onScopeToggled(bool checked) {
    if (!checked) {
        return;
    }

    const LC_HelpExportDestination dest = selectedDestination();
    if (dest == LC_HelpExportDestination::Printer || m_customizedDestinations.contains(dest)) {
        return;
    }

    const QString dirPath = extractDirectory(ui->lePdfPath->text());
    ui->lePdfPath->setText(QDir(dirPath).filePath(scopedLeafName(dest, selectedScope())));
}

void LC_DlgHelpExportOptions::onPathTextEdited(const QString& text) {
    const LC_HelpExportDestination dest = selectedDestination();
    if (dest == LC_HelpExportDestination::Printer) {
        return;
    }

    if (text.trimmed().isEmpty()) {
        m_customizedDestinations.remove(dest);
        return;
    }

    const QString currentLeaf = leafNameForPath(text);
    const QString expectedLeaf = scopedLeafName(dest, selectedScope());
    if (currentLeaf != expectedLeaf) {
        m_customizedDestinations.insert(dest);
    }
    else {
        m_customizedDestinations.remove(dest);
    }
}

void LC_DlgHelpExportOptions::onBrowsePdfClicked() {
    const LC_HelpExportDestination dest = selectedDestination();
    const QString oldLeaf = leafNameForPath(ui->lePdfPath->text());
    QString selectedPath;

    if (dest == LC_HelpExportDestination::MultiPageHtmlDir) {
        const QString startDir = ui->lePdfPath->text().trimmed();
        selectedPath = QFileDialog::getExistingDirectory(this, tr("Select HTML Output Folder"), startDir);
    }
    else if (dest == LC_HelpExportDestination::SingleHtmlFile) {
        const QString filter = tr("HTML Documents (*.html *.htm);;All Files (*.*)");
        QString path = ui->lePdfPath->text();
        const QString fallbackName = scopedLeafName(dest, selectedScope());
        LC_FileNameSelectionService::doObtainFileName(this, path, false, QStringLiteral("html"), fallbackName, QString(),
                                                      tr("Save Reference Manual HTML"), filter);
        selectedPath = path;
    }
    else {
        const QString filter = tr("PDF Documents (*.pdf);;All Files (*.*)");
        QString path = ui->lePdfPath->text();
        const QString fallbackName = scopedLeafName(dest, selectedScope());
        LC_FileNameSelectionService::doObtainFileName(this, path, false, QStringLiteral("pdf"), fallbackName, QString(),
                                                      tr("Save Reference Manual PDF"), filter);
        selectedPath = path;
    }

    if (!selectedPath.isEmpty()) {
        ui->lePdfPath->setText(selectedPath);
        const QString newLeaf = leafNameForPath(selectedPath);
        if (newLeaf != oldLeaf && !isAutoGeneratedLeafName(dest, newLeaf)) {
            m_customizedDestinations.insert(dest);
        }
        else if (newLeaf == oldLeaf && isAutoGeneratedLeafName(dest, newLeaf)) {
            m_customizedDestinations.remove(dest);
        }
    }
}

void LC_DlgHelpExportOptions::validateAndAccept() {
    const LC_HelpExportDestination dest = selectedDestination();
    const QString path = ui->lePdfPath->text().trimmed();
    if (dest != LC_HelpExportDestination::Printer && path.isEmpty()) {
        QMessageBox::warning(this, tr("Invalid Destination"), tr("Please choose a destination path."));
        return;
    }

    m_options.m_scope = selectedScope();

    m_options.m_destination = dest;
    if (dest != LC_HelpExportDestination::Printer) {
        savePathForDestination(dest, path);
    }

    m_options.m_paperSize = ui->rbLetter->isChecked() ? LC_HelpPrintPaperSize::Letter : LC_HelpPrintPaperSize::A4;
    m_options.m_isLandscape = ui->rbLandscape->isChecked();

    m_options.m_includeToc = ui->cbIncludeToc->isChecked();
    m_options.m_includeActionToc = ui->cbIncludeActionToc->isChecked();
    m_options.m_includePlaceholderLegend = ui->cbIncludeLegend->isChecked();
    m_options.m_includeInvocation = ui->cbIncludeInvocation->isChecked();
    m_options.m_showRelatedActions = ui->cbShowRelatedActions->isChecked();
    m_options.m_oneTopicPerPage = ui->cbOneTopicPerPage->isChecked();
    m_options.m_includeNavigationLinks = ui->cbIncludeNavigationLinks->isChecked();
    m_options.m_bodyFontPt = ui->sbFontSize->value();

    m_options.m_primaryFontFamily = LC_HelpFontPickerHelper::selectedFamily(ui->cbOverridePrimaryFont, ui->fcbPrimaryFont);
    m_options.m_monospaceFontFamily = LC_HelpFontPickerHelper::selectedFamily(ui->cbOverrideMonospaceFont, ui->fcbMonospaceFont);

    m_options.save();
    accept();
}

LC_HtmlExportScope LC_DlgHelpExportOptions::selectedScope() const {
    if (ui->rbScopeCurrentPage->isChecked() && ui->rbScopeCurrentPage->isEnabled()) {
        return LC_HtmlExportScope::CurrentPage;
    }
    if (ui->rbScopeParentGroup->isChecked() && ui->rbScopeParentGroup->isEnabled()) {
        return LC_HtmlExportScope::ParentGroup;
    }
    return LC_HtmlExportScope::WholeManual;
}

QString LC_DlgHelpExportOptions::scopedTitle(LC_HtmlExportScope scope) const {
    if (scope == LC_HtmlExportScope::CurrentPage) {
        return m_options.m_currentPageLabel;
    }
    if (scope == LC_HtmlExportScope::ParentGroup) {
        return m_options.m_parentGroupLabel;
    }
    return QString();
}

QString LC_DlgHelpExportOptions::sanitizeFileNamePart(const QString& rawTitle) {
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

QString LC_DlgHelpExportOptions::scopedLeafName(LC_HelpExportDestination dest, LC_HtmlExportScope scope) const {
    const QString cleanTitle = sanitizeFileNamePart(scopedTitle(scope));
    switch (dest) {
        case LC_HelpExportDestination::PdfFile: {
            if (cleanTitle.isEmpty()) {
                return defaultFileName();
            }
            const QFileInfo fi(defaultFileName());
            return QStringLiteral("%1 - %2.%3").arg(fi.completeBaseName(), cleanTitle, fi.suffix());
        }
        case LC_HelpExportDestination::SingleHtmlFile: {
            if (cleanTitle.isEmpty()) {
                return defaultHtmlFileName();
            }
            const QFileInfo fi(defaultHtmlFileName());
            return QStringLiteral("%1 - %2.%3").arg(fi.completeBaseName(), cleanTitle, fi.suffix());
        }
        case LC_HelpExportDestination::MultiPageHtmlDir: {
            if (cleanTitle.isEmpty()) {
                return defaultHtmlDirName();
            }
            return QStringLiteral("%1 - %2").arg(defaultHtmlDirName(), cleanTitle);
        }
        case LC_HelpExportDestination::Printer: {
            break;
        }
    }
    return QString();
}

bool LC_DlgHelpExportOptions::isAutoGeneratedLeafName(LC_HelpExportDestination dest, const QString& leafName) const {
    if (leafName.isEmpty()) {
        return true;
    }

    switch (dest) {
        case LC_HelpExportDestination::PdfFile: {
            const QFileInfo defaultFi(defaultFileName());
            if (leafName.compare(defaultFileName(), Qt::CaseInsensitive) == 0) {
                return true;
            }
            const QFileInfo leafFi(leafName);
            const QString prefix = defaultFi.completeBaseName() + QStringLiteral(" - ");
            return leafFi.suffix().compare(defaultFi.suffix(), Qt::CaseInsensitive) == 0
                   && leafFi.completeBaseName().startsWith(prefix, Qt::CaseInsensitive);
        }
        case LC_HelpExportDestination::SingleHtmlFile: {
            const QFileInfo defaultFi(defaultHtmlFileName());
            if (leafName.compare(defaultHtmlFileName(), Qt::CaseInsensitive) == 0) {
                return true;
            }
            const QFileInfo leafFi(leafName);
            const QString prefix = defaultFi.completeBaseName() + QStringLiteral(" - ");
            return leafFi.suffix().compare(defaultFi.suffix(), Qt::CaseInsensitive) == 0
                   && leafFi.completeBaseName().startsWith(prefix, Qt::CaseInsensitive);
        }
        case LC_HelpExportDestination::MultiPageHtmlDir: {
            const QString baseDir = defaultHtmlDirName();
            return leafName.compare(baseDir, Qt::CaseInsensitive) == 0
                   || leafName.startsWith(baseDir + QStringLiteral(" - "), Qt::CaseInsensitive);
        }
        case LC_HelpExportDestination::Printer: {
            break;
        }
    }
    return false;
}

QString LC_DlgHelpExportOptions::leafNameForPath(const QString& rawPath) {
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

QString LC_DlgHelpExportOptions::extractDirectory(const QString& rawPath) {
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

QString LC_DlgHelpExportOptions::savedPathForDestination(LC_HelpExportDestination dest) const {
    switch (dest) {
        case LC_HelpExportDestination::PdfFile: {
            return m_options.m_pdfFilePath;
        }
        case LC_HelpExportDestination::SingleHtmlFile: {
            return m_options.m_htmlFilePath;
        }
        case LC_HelpExportDestination::MultiPageHtmlDir: {
            return m_options.m_htmlDirPath;
        }
        case LC_HelpExportDestination::Printer: {
            break;
        }
    }
    return QString();
}

void LC_DlgHelpExportOptions::initializeCustomizedDestinations() {
    m_customizedDestinations.clear();
    const LC_HelpExportDestination pathDestinations[] = {
        LC_HelpExportDestination::PdfFile,
        LC_HelpExportDestination::SingleHtmlFile,
        LC_HelpExportDestination::MultiPageHtmlDir
    };

    for (const LC_HelpExportDestination dest : pathDestinations) {
        const QString savedPath = savedPathForDestination(dest);
        if (!savedPath.trimmed().isEmpty()) {
            const QString leafName = leafNameForPath(savedPath);
            if (!isAutoGeneratedLeafName(dest, leafName)) {
                m_customizedDestinations.insert(dest);
            }
        }
    }
}

QString LC_DlgHelpExportOptions::defaultPathForDestination(LC_HelpExportDestination dest) const {
    if (dest == LC_HelpExportDestination::Printer) {
        return QString();
    }

    const QString savedPath = savedPathForDestination(dest);
    if (m_customizedDestinations.contains(dest) && !savedPath.trimmed().isEmpty()) {
        return savedPath;
    }

    const QString dirPath = extractDirectory(savedPath);
    return QDir(dirPath).filePath(scopedLeafName(dest, selectedScope()));
}
