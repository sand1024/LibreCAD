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

#include "lc_progress_dialog.h"

#include <QCloseEvent>
#include <QProgressBar>
#include <QPushButton>
#include <QShowEvent>
#include "ui_lc_progress_dialog.h"

LC_ProgressDialog::LC_ProgressDialog(QWidget* parent, const QString& dlgName)
    : LC_Dialog(parent, dlgName)
    , m_ui(std::make_unique<Ui::LC_ProgressDialog>()) {
    initUi();
}

LC_ProgressDialog::LC_ProgressDialog(QWidget* parent,
                                     const QString& dlgName,
                                     const QString& labelText,
                                     const QString& cancelButtonText,
                                     int minimum,
                                     int maximum)
    : LC_Dialog(parent, dlgName)
    , m_ui(std::make_unique<Ui::LC_ProgressDialog>()) {
    initUi();
    setLabelText(labelText);
    setCancelButtonText(cancelButtonText);
    setRange(minimum, maximum);
}

LC_ProgressDialog::~LC_ProgressDialog() = default;

bool LC_ProgressDialog::wasCanceled() const {
    return m_canceled;
}

bool LC_ProgressDialog::isCancelButtonVisible() const {
    return m_cancelVisible;
}

void LC_ProgressDialog::setCancelButtonText(const QString& text) {
    m_ui->pbCancel->setText(text);
    setCancelButtonVisible(!text.isEmpty());
}

void LC_ProgressDialog::setCancelButtonVisible(bool visible) {
    m_cancelVisible = visible;
    if (visible && m_ui->pbCancel->text().isEmpty()) {
        m_ui->pbCancel->setText(tr("Cancel"));
    }
    m_ui->pbCancel->setVisible(visible);
    if (!isVisible()) {
        setWindowFlag(Qt::WindowCloseButtonHint, visible);
    }
}

void LC_ProgressDialog::reject() {
    if (!m_cancelVisible) {
        return;
    }
    cancel();
}

void LC_ProgressDialog::closeEvent(QCloseEvent* event) {
    if (event != nullptr) {
        event->ignore();
    }
    if (m_cancelVisible) {
        cancel();
    }
}

void LC_ProgressDialog::initUi() {
    m_ui->setupUi(this);
    connect(m_ui->pbCancel, &QPushButton::clicked, this, &LC_ProgressDialog::cancel);
    setCancelButtonVisible(false);
}

int LC_ProgressDialog::minimum() const {
    return m_ui->progressBar->minimum();
}

int LC_ProgressDialog::maximum() const {
    return m_ui->progressBar->maximum();
}

int LC_ProgressDialog::value() const {
    return m_ui->progressBar->value();
}

QString LC_ProgressDialog::labelText() const {
    return m_ui->lblMessage->text();
}

QString LC_ProgressDialog::cancelButtonText() const {
    return m_ui->pbCancel->text();
}

int LC_ProgressDialog::minimumDuration() const {
    return m_minimumDurationMs;
}

bool LC_ProgressDialog::autoClose() const {
    return m_autoClose;
}

bool LC_ProgressDialog::autoReset() const {
    return m_autoReset;
}


void LC_ProgressDialog::setMinimum(int minimum) {
    m_ui->progressBar->setMinimum(minimum);
}

void LC_ProgressDialog::setMaximum(int maximum) {
    m_ui->progressBar->setMaximum(maximum);
}

void LC_ProgressDialog::setRange(int minimum, int maximum) {
    m_ui->progressBar->setRange(minimum, maximum);
}

void LC_ProgressDialog::setValue(int progress) {
    if (m_canceled) {
        return;
    }

    m_ui->progressBar->setValue(progress);

    const int maxVal = m_ui->progressBar->maximum();
    const int minVal = m_ui->progressBar->minimum();
    if (maxVal > minVal && progress >= maxVal) {
        if (m_autoClose && isVisible()) {
            LC_Dialog::accept();
        }
        if (m_autoReset) {
            reset();
        }
        return;
    }

    if (!isVisible()) {
        if (!m_timerStarted) {
            m_elapsedTimer.start();
            m_timerStarted = true;
        }
        if (m_minimumDurationMs <= 0 || m_elapsedTimer.elapsed() >= m_minimumDurationMs) {
            show();
            raise();
        }
    }
}

void LC_ProgressDialog::setLabelText(const QString& text) {
    m_ui->lblMessage->setText(text);
}



void LC_ProgressDialog::setMinimumDuration(int ms) {
    m_minimumDurationMs = qMax(0, ms);
}

void LC_ProgressDialog::setAutoClose(bool close) {
    m_autoClose = close;
}

void LC_ProgressDialog::setAutoReset(bool reset) {
    m_autoReset = reset;
}

void LC_ProgressDialog::cancel() {
    if (!m_canceled) {
        m_canceled = true;
        emit canceled();
    }
    if (isVisible()) {
        LC_Dialog::reject();
    }
    else {
        setResult(QDialog::Rejected);
    }
}

void LC_ProgressDialog::reset() {
    m_canceled = false;
    m_timerStarted = false;
    m_ui->progressBar->reset();
    if (isVisible()) {
        hide();
    }
}

void LC_ProgressDialog::showEvent(QShowEvent* event) {
    LC_Dialog::showEvent(event);
}
