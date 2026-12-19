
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

#ifndef LC_BREADCRUMB_BAR_H
#define LC_BREADCRUMB_BAR_H

#include <QList>
#include <QString>
#include <QToolBar>

class QAction;
class QEvent;
class QToolButton;

class LC_BreadcrumbBar : public QToolBar {
    Q_OBJECT
public:
    struct BreadcrumbItem {
        QString pageId;
        QString displayName;
    };

    explicit LC_BreadcrumbBar(QWidget* parent = nullptr);
    ~LC_BreadcrumbBar() override = default;

    void setBreadcrumbs(const QList<BreadcrumbItem>& items);
    void clearBreadcrumbs();

    signals:
        void breadcrumbClicked(const QString& pageId);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void ensurePoolSize(int segmentCount);
    QAction* createSegmentAction();
    QAction* createSeparatorAction();
    void configureSegmentAction(int index, const BreadcrumbItem& item, bool clickable);
    void setButtonUnderline(QToolButton* button, bool underline) const;
    static QString escapeMnemonic(const QString& text);

    QList<QAction*> m_segmentActions;
    QList<QAction*> m_separatorActions;
    int m_activeCount = 0;
};

#endif
