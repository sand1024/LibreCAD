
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

#ifndef LC_DOCS_PAGE_H
#define LC_DOCS_PAGE_H

#include <QIcon>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTextBrowser>
#include <QTextCursor>
#include <functional>

#include "lc_category_page_interface.h"

class LC_HelpPage : public QObject, public virtual LC_CategoryPageInterface {
    Q_OBJECT
public:
    using ActivationCallback = std::function<void(LC_HelpPage*)>;
    using HighlightMatchFilter = std::function<bool(const QTextCursor& match)>;

    LC_HelpPage(const QString& id,
                const QString& parentId,
                const QString& displayName,
                QTextBrowser* sharedBrowser,
                QObject* parent = nullptr);
    ~LC_HelpPage() override = default;

    QString id() const override;
    void setId(const QString& id) override;

    QString parentId() const override;
    void setParentId(const QString& parentId) override;

    QString displayName() const override;

    QIcon icon() const override;
    void setIcon(const QIcon& icon);

    QString toolTip() const override;
    void setToolTip(const QString& toolTip);

    bool isMuted() const override;
    void setMuted(bool muted);

    void setSearchKeywords(const QStringList& keywords);
    void setActivationCallback(ActivationCallback callback);

    QWidget* contentWidget() override;
    bool acceptsSharedPreview() override;
    bool requiresScrollArea() const override;

    void onAboutToShow() override;

    QList<LC_SearchTarget> searchTargets() const override;
    void registerSearchTarget(QWidget* target, const QString& text) override;
    void highlightSearchPattern(const QString& pattern) override;
    void clearSearchHighlight() override;
    void setHighlightMatchFilter(HighlightMatchFilter filter);
    
    QStringList searchKeywords() const override;
    void setPrimarySearchKeywords(const QStringList& keywords);
    int searchScore(const QString& pattern) const override;
private:
    QString m_id;
    QString m_parentId;
    QString m_displayName;
    QString m_toolTip;
    QIcon m_icon;
    bool m_isMuted{false};
    QStringList m_primarySearchKeywords;
    QStringList m_searchKeywords;
    QPointer<QTextBrowser> m_browser;
    ActivationCallback m_activationCallback {nullptr};
    HighlightMatchFilter m_highlightMatchFilter {nullptr};
};

#endif
