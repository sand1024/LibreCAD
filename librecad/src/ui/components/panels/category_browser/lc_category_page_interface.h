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

#ifndef LC_CATEGORY_PAGE_INTERFACE_H
#define LC_CATEGORY_PAGE_INTERFACE_H

#include <functional>
#include <QIcon>
#include <QList>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QStringView>
#include <QVariant>
#include <QWidget>

class LC_SettingsGroupBase;

struct LC_SearchTarget {
    QString originalText;            // Cached localized plain text
    QPointer<QWidget> targetWidget;  // Widget to overlay highlight
};

class LC_LivePreview {
public:
    virtual ~LC_LivePreview() = default;
    virtual void updateLivePreview() = 0;
    virtual void updatePreviewForContentCategory([[maybe_unused]] const QString& tag) {}
    virtual void cleanupPreviewForContentCategory([[maybe_unused]] const QString& tag) {}
    virtual void activateMode(const QString& tag) { Q_UNUSED(tag); }
};

class LC_CategoryPageInterface {
public:
    enum class LC_CategoryShowAction {
        KeepOpen,
        CloseAccept,
        CloseReject
    };

    virtual ~LC_CategoryPageInterface() = default;

    // --- Identity & Hierarchy ---
    virtual QString id() const = 0;
    virtual void setId(const QString& id) = 0;

    virtual QString parentId() const = 0;
    virtual void setParentId(const QString& parentId) = 0;

    virtual QString displayName() const = 0;

    virtual QIcon icon() const { return QIcon(); }
    virtual QString toolTip() const { return QString(); }
    virtual bool isMuted() const { return false; }

    int sortWeight() const { return m_sortWeight; }
    void setSortWeight(int weight) { m_sortWeight = weight; }

    virtual void setChildPages([[maybe_unused]] const QList<LC_CategoryPageInterface*>& children) {}

    // --- Content & Auxiliary Widgets ---
    virtual QWidget* contentWidget() = 0;
    virtual QWidget* getTopBarWidget() { return nullptr; }
    virtual QWidget* getHeaderWidget() { return nullptr; }
    virtual QWidget* getPreviewWidget() { return nullptr; }
    virtual QWidget* getBottomWidget() { return nullptr; }

    virtual bool acceptsSharedPreview() { return true; }
    virtual bool requiresScrollArea() const { return true; }
    virtual void updateLivePreview() {}

    // --- Lifecycle ---
    virtual void onFirstActivated() {}
    virtual void onAboutToShow() {}
    virtual void onAboutToHide() {}
    virtual void onPageResized() {}

    virtual LC_CategoryShowAction onContainerShown([[maybe_unused]] const QVariant& actionParam) {
        return LC_CategoryShowAction::KeepOpen;
    }

    virtual void setNavigationHandler([[maybe_unused]] std::function<void(const QString&)> handler) {}

    // --- Search & Filtering ---
    static QStringList tokenizeSearchQuery(const QString& query) {
        QStringList tokens;
        QString current;
        for (const QChar ch : query) {
            if (ch.isSpace()) {
                if (!current.isEmpty()) {
                    tokens.append(current);
                    current.clear();
                }
            }
            else {
                current.append(ch);
            }
        }
        if (!current.isEmpty()) {
            tokens.append(current);
        }
        return tokens;
    }

    static bool matchesSearchToken(const QString& candidate, const QString& token) {
        if (token.isEmpty()) {
            return true;
        }
        if (candidate.isEmpty()) {
            return false;
        }
        if (token.size() >= 4) {
            return candidate.contains(token, Qt::CaseInsensitive);
        }

        const qsizetype candidateLen = candidate.size();
        const qsizetype tokenLen = token.size();
        if (candidateLen < tokenLen) {
            return false;
        }

        const QStringView candidateView(candidate);
        const QStringView tokenView(token);
        for (qsizetype i = 0; i <= candidateLen - tokenLen; ++i) {
            const QChar curr = candidate.at(i);
            bool isBoundary = (i == 0);
            if (!isBoundary) {
                const QChar prev = candidate.at(i - 1);
                isBoundary = !prev.isLetterOrNumber() || (prev.isLower() && curr.isUpper());
            }
            if (isBoundary && candidateView.sliced(i, tokenLen).compare(tokenView, Qt::CaseInsensitive) == 0) {
                return true;
            }
        }
        return false;
    }

    static bool matchesSearchTokens(const QString& displayName,
                                    const QStringList& keywords,
                                    const QStringList& tokens) {
        if (tokens.isEmpty()) {
            return true;
        }
        for (const QString& token : tokens) {
            bool tokenMatched = matchesSearchToken(displayName, token);
            if (!tokenMatched) {
                for (const QString& kw : keywords) {
                    if (matchesSearchToken(kw, token)) {
                        tokenMatched = true;
                        break;
                    }
                }
            }
            if (!tokenMatched) {
                return false;
            }
        }
        return true;
    }

    virtual bool matchesFilter(const QString& pattern) const {
        const QStringList tokens = tokenizeSearchQuery(pattern);
        return matchesSearchTokens(displayName(), searchKeywords(), tokens);
    }

    virtual int searchScore(const QString& pattern) const {
        const QString trimmed = pattern.trimmed();
        if (trimmed.isEmpty()) {
            return 0;
        }
        const QString name = displayName();
        if (name.compare(trimmed, Qt::CaseInsensitive) == 0) {
            return 1000;
        }
        if (name.startsWith(trimmed, Qt::CaseInsensitive)) {
            return 700;
        }
        const QStringList tokens = tokenizeSearchQuery(trimmed);
        bool allInName = !tokens.isEmpty();
        for (const QString& token : tokens) {
            if (!matchesSearchToken(name, token)) {
                allInName = false;
                break;
            }
        }
        if (allInName) {
            return 400;
        }
        return 100;
    }


    virtual QList<LC_SearchTarget> searchTargets() const = 0;
    virtual void registerSearchTarget(QWidget* target, const QString& text) = 0;
    virtual void highlightSearchPattern(const QString& pattern) = 0;
    virtual void clearSearchHighlight() = 0;
    virtual void autoIndexLabels() {}

    virtual QStringList searchKeywords() const {
        QStringList keywords;
        for (const auto& target : searchTargets()) {
            if (!target.originalText.isEmpty()) {
                keywords.append(target.originalText);
            }
        }
        return keywords;
    }


    // --- State, Validation & Gating ---
    virtual bool isModified() const { return false; }
    virtual bool validate([[maybe_unused]] QString& outErrorMessage) { return true; }

    virtual void setReadOnly([[maybe_unused]] bool readOnly) {}

    virtual bool isPageGated() const { return false; }
    virtual bool disablesWidgetOnGating() const { return true; }
    virtual QString gatedMessage() const { return QString(); }
    virtual QString gatedIcon() const { return QString(); }
    virtual QString gatedActionText() const { return QString(); }
    virtual std::function<void()> gatedActionCallback() const { return nullptr; }

    // --- State Persistence ---
    virtual void loadState([[maybe_unused]] LC_SettingsGroupBase& group, [[maybe_unused]] bool loadPosition) {}
    virtual void saveState([[maybe_unused]] LC_SettingsGroupBase& group, [[maybe_unused]] bool savePositions) const {}

private:
    int m_sortWeight = 100;
};

#endif
