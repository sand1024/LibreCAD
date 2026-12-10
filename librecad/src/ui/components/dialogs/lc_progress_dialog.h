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

#ifndef LC_PROGRESS_DIALOG_H
#define LC_PROGRESS_DIALOG_H

#include <memory>
#include <QElapsedTimer>
#include <QString>
#include "lc_dialog.h"

class QCloseEvent;
class QShowEvent;

namespace Ui {
    class LC_ProgressDialog;
}

class LC_ProgressDialog : public LC_Dialog {
    Q_OBJECT

public:
    explicit LC_ProgressDialog(QWidget* parent, const QString& dlgName);
    LC_ProgressDialog(QWidget* parent,
                      const QString& dlgName,
                      const QString& labelText,
                      const QString& cancelButtonText,
                      int minimum,
                      int maximum);
    ~LC_ProgressDialog() override;

    int minimum() const;
    int maximum() const;
    int value() const;

    QString labelText() const;
    QString cancelButtonText() const;

    int minimumDuration() const;
    bool autoClose() const;
    bool autoReset() const;
    bool wasCanceled() const;
    bool isCancelButtonVisible() const;

public slots:
    void setMinimum(int minimum);
    void setMaximum(int maximum);
    void setRange(int minimum, int maximum);
    void setValue(int progress);
    void setLabelText(const QString& text);
    void setCancelButtonText(const QString& text);
    void setMinimumDuration(int ms);
    void setCancelButtonVisible(bool visible);
    void setAutoClose(bool close);
    void setAutoReset(bool reset);
    void cancel();
    void reset();

signals:
    void canceled();

protected:
    void reject() override;
    void closeEvent(QCloseEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    void initUi();

    std::unique_ptr<Ui::LC_ProgressDialog> m_ui;
    QElapsedTimer m_elapsedTimer;
    int m_minimumDurationMs{4000};
    bool m_autoClose{true};
    bool m_autoReset{true};
    bool m_cancelVisible{false};
    bool m_canceled{false};
    bool m_timerStarted{false};
};

#endif
