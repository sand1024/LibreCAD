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

#ifndef LC_HELP_FONT_PICKER_HELPER_H
#define LC_HELP_FONT_PICKER_HELPER_H

#include <QApplication>
#include <QCheckBox>
#include <QFont>
#include <QFontComboBox>
#include <QFontDatabase>
#include <QObject>
#include <QString>

class LC_HelpFontPickerHelper {
public:
    static void setup(QCheckBox* toggle,
                      QFontComboBox* combo,
                      bool monospaceOnly,
                      const QString& configuredFamily,
                      const QString& fallbackFamily = QString()) {
        if (toggle == nullptr || combo == nullptr) {
            return;
        }

        combo->setFontFilters(monospaceOnly ? QFontComboBox::MonospacedFonts : QFontComboBox::AllFonts);

        const QString trimmed = configuredFamily.trimmed();
        const bool hasCustom = !trimmed.isEmpty();

        QString previewFamily = trimmed;
        if (previewFamily.isEmpty()) {
            previewFamily = fallbackFamily.trimmed();
        }
        if (previewFamily.isEmpty()) {
            previewFamily = monospaceOnly
                                ? QFontDatabase::systemFont(QFontDatabase::FixedFont).family()
                                : QApplication::font().family();
        }
        if (!previewFamily.isEmpty()) {
            combo->setCurrentFont(QFont(previewFamily));
        }

        toggle->setChecked(hasCustom);
        combo->setEnabled(hasCustom);
        QObject::connect(toggle, &QCheckBox::toggled, combo, &QWidget::setEnabled);
    }

    static QString selectedFamily(const QCheckBox* toggle, const QFontComboBox* combo) {
        if (toggle == nullptr || combo == nullptr || !toggle->isChecked()) {
            return QString();
        }
        return combo->currentFont().family().trimmed();
    }
};

using LC_FontPickerHelper = LC_HelpFontPickerHelper;

#endif
