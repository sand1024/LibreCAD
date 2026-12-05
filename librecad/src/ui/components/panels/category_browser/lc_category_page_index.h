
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

#ifndef LC_CATEGORY_PAGE_INDEX_H
#define LC_CATEGORY_PAGE_INDEX_H

#include <QLabel>
#include <QObject>
#include <QVBoxLayout>
#include <functional>

#include "lc_category_page_interface.h"

class LC_SettingsLinksWidget;

class LC_CategoryPageIndex : public QObject, public virtual LC_CategoryPageInterface {
    Q_OBJECT
public:
    LC_CategoryPageIndex(const QString& displayName,
                         const QString& description,
                         QWidget* parentWidget = nullptr);
    ~LC_CategoryPageIndex() override = default;

    QString id() const override { return m_id; }
    void setId(const QString& id) override { m_id = id; }

    QString parentId() const override { return m_parentId; }
    void setParentId(const QString& parentId) override { m_parentId = parentId; }

    QString displayName() const override { return m_displayName; }

    QWidget* contentWidget() override { return m_mainWidget; }

    QList<LC_SearchTarget> searchTargets() const override;
    void registerSearchTarget(QWidget* target, const QString& text) override { Q_UNUSED(target); Q_UNUSED(text); }
    void highlightSearchPattern(const QString& pattern) override;
    void clearSearchHighlight() override;
    void setChildPages(const QList<LC_CategoryPageInterface*>& children) override;
    void setNavigationHandler(std::function<void(const QString&)> handler) override;

    // --- Gating Methods ---
    void setGating(std::function<bool()> isGatedFunc,
                   std::function<QString()> messageFunc,
                   const QString& actionText = QString(),
                   std::function<void()> actionCallback = nullptr);

    bool isPageGated() const override;
    bool disablesWidgetOnGating() const override { return false; }
    QString gatedMessage() const override;
    bool requiresScrollArea() const override;
    QString gatedActionText() const override { return m_gatedActionText; }
    std::function<void()> gatedActionCallback() const override { return m_gatedActionCallback; }
    bool acceptsSharedPreview() override { return m_acceptsSharedPreview; }
    void setAcceptsSharedPreview(bool value) { m_acceptsSharedPreview = value; }

signals:
    void navigateToPage(const QString& pageId);

private:
    QString m_id;
    QString m_parentId;
    QString m_displayName;
    QString m_description;

    std::function<bool()> m_isGatedFunc;
    std::function<QString()> m_gatedMessageFunc;
    QString m_gatedActionText;
    std::function<void()> m_gatedActionCallback;
    std::function<void(const QString&)> m_navigationHandler;

    QWidget* m_mainWidget = nullptr;
    QVBoxLayout* m_mainLayout = nullptr;
    QLabel* m_descLabel = nullptr;
    LC_SettingsLinksWidget* m_linksWidget = nullptr;
    bool m_acceptsSharedPreview = true;
};

#endif
