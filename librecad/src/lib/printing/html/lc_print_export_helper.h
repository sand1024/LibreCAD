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

#ifndef LC_PRINT_EXPORT_HELPER_H
#define LC_PRINT_EXPORT_HELPER_H

#include <QCoreApplication>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <functional>
#include <memory>

class QDialogButtonBox;
class QLineEdit;
class QPrinter;
class QRadioButton;
class QToolButton;
class QWidget;
class LC_ProgressDialog;
struct LC_PrintablePageOptions;

enum class LC_ExportDestination {
    PdfFile,
    Printer,
    SingleHtmlFile,
    MultiPageHtmlDir
};

struct LC_ExportDestinationWidgets {
    QRadioButton* m_rbPdf{nullptr};
    QRadioButton* m_rbPrinter{nullptr};
    QRadioButton* m_rbSingleHtml{nullptr};
    QRadioButton* m_rbMultiHtml{nullptr};
    QWidget* m_lblDestPath{nullptr};
    QLineEdit* m_lePath{nullptr};
    QToolButton* m_tbBrowse{nullptr};
    QDialogButtonBox* m_buttonBox{nullptr};
    QList<QWidget*> m_printOnlyWidgets;
    QList<QWidget*> m_nonPrintWidgets;
};

struct LC_ExportPathSpec {
    QString m_pdfFilePath;
    QString m_htmlFilePath;
    QString m_htmlDirPath;
    QString m_pdfBrowseTitle;
    QString m_htmlBrowseTitle;
    QString m_htmlDirBrowseTitle;
    std::function<QString(LC_ExportDestination)> m_defaultLeafBuilder;
    std::function<bool(LC_ExportDestination, const QString& leafName)> m_isAutoLeafChecker;
};

class LC_ExportDestinationController : public QObject {
    Q_OBJECT
public:
    explicit LC_ExportDestinationController(QObject* parent = nullptr);

    void initialize(QWidget* dialogParent,
                    const LC_ExportDestinationWidgets& widgets,
                    LC_ExportDestination initialDest,
                    const LC_ExportPathSpec& pathSpec);

    LC_ExportDestination selectedDestination() const;
    QString pathForDestination(LC_ExportDestination dest) const;
    void saveCurrentPath();
    void refreshDefaultPath();
    bool validateDestinationPath();

    static QString sanitizeFileNamePart(const QString& rawTitle);
    static QString leafNameForPath(const QString& rawPath);
    static QString extractDirectory(const QString& rawPath);

private slots:
    void onDestinationChanged();
    void onPathTextEdited(const QString& text);
    void onBrowseClicked();

private:
    QString savedPathForDestination(LC_ExportDestination dest) const;
    void savePathForDestination(LC_ExportDestination dest, const QString& path);
    QString defaultPathForDestination(LC_ExportDestination dest) const;
    void initializeCustomizedDestinations();

    QWidget* m_dialogParent{nullptr};
    LC_ExportDestinationWidgets m_widgets;
    LC_ExportPathSpec m_pathSpec;
    LC_ExportDestination m_activePathDestination{LC_ExportDestination::PdfFile};
    QSet<LC_ExportDestination> m_customizedDestinations;
};

class LC_PrintExportHelper {
    Q_DECLARE_TR_FUNCTIONS(LC_PrintExportHelper)
public:
    static void showCompletionConfirmation(QWidget* parent,
                                           bool isPdf,
                                           const QString& filePath,
                                           const QString& pdfSuccessText,
                                           const QString& printSuccessText);

    static void showExportCompletionConfirmation(QWidget* parent,
                                                 const QString& successText,
                                                 const QString& displayPath,
                                                 const QString& folderPath,
                                                 const QString& filePath,
                                                 const QString& openFileLabel);

    static bool preparePrinter(QWidget* parent,
                               QPrinter& printer,
                               const LC_PrintablePageOptions& pageOptions,
                               bool toPdf,
                               const QString& pdfFilePath,
                               const QString& printDialogTitle);

    static std::unique_ptr<LC_ProgressDialog> createProgressDialog(QWidget* parent,
                                                                   const QString& dlgName,
                                                                   const QString& windowTitle,
                                                                   const QString& initialLabel,
                                                                   int maximum);

    static bool updateProgress(LC_ProgressDialog* progress,
                               int value,
                               const QString& label = QString());

    static bool writeHtmlFile(QWidget* parent,
                              const QString& filePath,
                              const QString& content,
                              QStringList& createdFiles);

    static void cleanupHtmlExportArtifacts(const QStringList& createdFiles,
                                           const QString& createdAssetsDir,
                                           const QString& createdOutDir);
};

#endif
