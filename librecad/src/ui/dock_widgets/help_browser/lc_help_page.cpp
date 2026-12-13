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

#include "lc_help_page.h"

#include <QApplication>
#include <QPalette>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>

LC_HelpPage::LC_HelpPage(const QString& id,
                         const QString& parentId,
                         const QString& displayName,
                         QTextBrowser* sharedBrowser,
                         QObject* parent)
    : QObject(parent)
    , m_id(id)
    , m_parentId(parentId)
    , m_displayName(displayName)
    , m_browser(sharedBrowser) {
}

QString LC_HelpPage::id() const {
    return m_id;
}

void LC_HelpPage::setId(const QString& id) {
    m_id = id;
}

QString LC_HelpPage::parentId() const {
    return m_parentId;
}

void LC_HelpPage::setParentId(const QString& parentId) {
    m_parentId = parentId;
}

QString LC_HelpPage::displayName() const {
    return m_displayName;
}

QIcon LC_HelpPage::icon() const {
    return m_icon;
}

void LC_HelpPage::setIcon(const QIcon& icon) {
    m_icon = icon;
}

QString LC_HelpPage::toolTip() const {
    return m_toolTip;
}

void LC_HelpPage::setToolTip(const QString& toolTip) {
    m_toolTip = toolTip;
}

bool LC_HelpPage::isMuted() const {
    return m_isMuted;
}

void LC_HelpPage::setMuted(bool muted) {
    m_isMuted = muted;
}

void LC_HelpPage::setSearchKeywords(const QStringList& keywords) {
    m_searchKeywords = keywords;
}

void LC_HelpPage::setPrimarySearchKeywords(const QStringList& keywords) {
    m_primarySearchKeywords = keywords;
}

void LC_HelpPage::setActivationCallback(ActivationCallback callback) {
    m_activationCallback = std::move(callback);
}

QWidget* LC_HelpPage::contentWidget() {
    return m_browser.data();
}

bool LC_HelpPage::acceptsSharedPreview() {
    return false;
}

bool LC_HelpPage::requiresScrollArea() const {
    return false;
}

void LC_HelpPage::onAboutToShow() {
    if (m_activationCallback != nullptr) {
        m_activationCallback(this);
    }
}

QList<LC_SearchTarget> LC_HelpPage::searchTargets() const {
    return {};
}

void LC_HelpPage::registerSearchTarget(QWidget* target, const QString& text) {
    Q_UNUSED(target);
    Q_UNUSED(text);
}

void LC_HelpPage::clearSearchHighlight() {
    if (m_browser != nullptr && !m_browser->extraSelections().isEmpty()) {
        m_browser->setExtraSelections({});
    }
}

QStringList LC_HelpPage::searchKeywords() const {
    return m_searchKeywords;
}

int LC_HelpPage::searchScore(const QString& pattern) const {
    const QString trimmed = pattern.trimmed();
    if (trimmed.isEmpty()) {
        return 0;
    }

    if (m_displayName.compare(trimmed, Qt::CaseInsensitive) == 0) {
        return 1000;
    }
    for (const QString& kw : m_primarySearchKeywords) {
        if (kw.compare(trimmed, Qt::CaseInsensitive) == 0) {
            return 950;
        }
    }

    if (m_displayName.startsWith(trimmed, Qt::CaseInsensitive)) {
        return 750;
    }
    for (const QString& kw : m_primarySearchKeywords) {
        if (kw.startsWith(trimmed, Qt::CaseInsensitive)) {
            return 700;
        }
    }

    const QStringList tokens = LC_CategoryPageInterface::tokenizeSearchQuery(trimmed);
    if (!tokens.isEmpty()) {
        bool allInDisplayName = true;
        for (const QString& token : tokens) {
            if (!matchesSearchToken(m_displayName, token)) {
                allInDisplayName = false;
                break;
            }
        }
        if (allInDisplayName) {
            return 500;
        }

        if (matchesSearchTokens(m_displayName, m_primarySearchKeywords, tokens)) {
            return 450;
        }

        for (const QString& token : tokens) {
            if (matchesSearchToken(m_displayName, token)) {
                return 350;
            }
            for (const QString& kw : m_primarySearchKeywords) {
                if (matchesSearchToken(kw, token)) {
                    return 350;
                }
            }
        }
    }

    return 100;
}

void LC_HelpPage::setHighlightMatchFilter(HighlightMatchFilter filter) {
    m_highlightMatchFilter = std::move(filter);
}

void LC_HelpPage::highlightSearchPattern(const QString& pattern) {
    if (m_browser == nullptr || m_browser->document() == nullptr) {
        return;
    }

    const QString trimmed = pattern.trimmed();
    if (trimmed.isEmpty()) {
        clearSearchHighlight();
        return;
    }

    QTextDocument* doc = m_browser->document();
    QList<QTextEdit::ExtraSelection> selections;
    const QPalette& pal = m_browser->palette();
    const QColor bgColor = pal.color(QPalette::Highlight);
    const QColor fgColor = pal.color(QPalette::HighlightedText);

    QTextCursor firstMatch;
    auto collectMatches = [&](const QString& needle) {
        QTextCursor cursor(doc);
        while (true) {
            cursor = doc->find(needle, cursor);
            if (cursor.isNull()) {
                break;
            }
            if (m_highlightMatchFilter != nullptr && !m_highlightMatchFilter(cursor)) {
                continue;
            }
            if (firstMatch.isNull()) {
                firstMatch = cursor;
            }
            QTextEdit::ExtraSelection selection;
            selection.cursor = cursor;
            selection.format.setBackground(bgColor);
            selection.format.setForeground(fgColor);
            selections.append(selection);
        }
    };

    collectMatches(trimmed);
    if (selections.isEmpty()) {
        const QStringList tokens = LC_CategoryPageInterface::tokenizeSearchQuery(trimmed);
        if (tokens.size() > 1) {
            for (const QString& token : tokens) {
                collectMatches(token);
            }
        }
    }

    m_browser->setExtraSelections(selections);
    if (!firstMatch.isNull()) {
        QTextCursor scrollCursor = firstMatch;
        scrollCursor.clearSelection();
        m_browser->setTextCursor(scrollCursor);
        m_browser->ensureCursorVisible();
    }
}
