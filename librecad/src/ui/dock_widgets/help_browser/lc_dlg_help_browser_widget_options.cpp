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

#include "lc_dlg_help_browser_widget_options.h"

#include "lc_help_font_picker_helper.h"
#include "lc_help_browser_widget_options.h"
#include "ui_lc_dlg_help_browser_widget_options.h"

LC_DlgHelpBrowserWidetOptions::LC_DlgHelpBrowserWidetOptions(QWidget* parent, LC_HelpBrowserWidgetOptions* options)
    : LC_Dialog(parent, "DocsOptions")
    , ui(std::make_unique<Ui::LC_DlgHelpBrowserWidetOptions>())
    , m_options(options) {
    ui->setupUi(this);

    ui->cbStatusCollapseMode->addItem(tr("All Collapsed"),
                                      static_cast<int>(LC_DocsStatusCollapseMode::AllCollapsed));
    ui->cbStatusCollapseMode->addItem(tr("First Expanded"),
                                      static_cast<int>(LC_DocsStatusCollapseMode::FirstExpanded));
    ui->cbStatusCollapseMode->addItem(tr("All Expanded"),
                                      static_cast<int>(LC_DocsStatusCollapseMode::AllExpanded));

    if (m_options != nullptr) {
        const int modeIdx = ui->cbStatusCollapseMode->findData(
            static_cast<int>(m_options->m_initialStatusCollapseMode));
        if (modeIdx >= 0) {
            ui->cbStatusCollapseMode->setCurrentIndex(modeIdx);
        }
        ui->cbIncludeToc->setChecked(m_options->m_includeToc);
        ui->cbShowRelatedActions->setChecked(m_options->m_showRelatedActions);
        ui->cbIncludeInvocation->setChecked(m_options->m_includeInvocation);
        ui->cbShowRunToolLink->setChecked(m_options->m_showRunToolLink);
        ui->cbSearchFullContent->setChecked(m_options->m_searchFullContent);
        ui->sbFontSize->setValue(m_options->m_bodyFontPt);
        ui->sbCompactThreshold->setValue(m_options->m_compactWidthThreshold);
        LC_HelpFontPickerHelper::setup(ui->cbCustomPrimaryFont,
                                       ui->fcbPrimaryFont,
                                       false,
                                       m_options->m_primaryFontFamily);
        LC_HelpFontPickerHelper::setup(ui->cbCustomMonospaceFont,
                                       ui->fcbMonospaceFont,
                                       true,
                                       m_options->m_monospaceFontFamily);
    }
    else {
        LC_HelpFontPickerHelper::setup(ui->cbCustomPrimaryFont, ui->fcbPrimaryFont, false, QString());
        LC_HelpFontPickerHelper::setup(ui->cbCustomMonospaceFont, ui->fcbMonospaceFont, true, QString());
    }
    connect(ui->buttonBox, &QDialogButtonBox::accepted,
            this, &LC_DlgHelpBrowserWidetOptions::accept);
    connect(ui->buttonBox, &QDialogButtonBox::rejected,
            this, &LC_Dialog::reject);
}

LC_DlgHelpBrowserWidetOptions::~LC_DlgHelpBrowserWidetOptions() = default;

void LC_DlgHelpBrowserWidetOptions::accept() {
    if (m_options != nullptr) {
        const int modeValue = ui->cbStatusCollapseMode->currentData().toInt();
        m_options->m_initialStatusCollapseMode = static_cast<LC_DocsStatusCollapseMode>(modeValue);
        m_options->m_includeToc = ui->cbIncludeToc->isChecked();
        m_options->m_showRelatedActions = ui->cbShowRelatedActions->isChecked();
        m_options->m_includeInvocation = ui->cbIncludeInvocation->isChecked();
        m_options->m_showRunToolLink = ui->cbShowRunToolLink->isChecked();
        m_options->m_searchFullContent = ui->cbSearchFullContent->isChecked();
        m_options->m_bodyFontPt = ui->sbFontSize->value();
        m_options->m_primaryFontFamily = LC_HelpFontPickerHelper::selectedFamily(ui->cbCustomPrimaryFont, ui->fcbPrimaryFont);
        m_options->m_monospaceFontFamily = LC_HelpFontPickerHelper::selectedFamily(ui->cbCustomMonospaceFont, ui->fcbMonospaceFont);
        m_options->m_compactWidthThreshold = ui->sbCompactThreshold->value();
        m_options->save();
    }
    LC_Dialog::accept();
}
