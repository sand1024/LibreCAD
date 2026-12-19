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
#include "lc_accelerator_manager.h"

#include "rs_debug.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDial>
#include <QDockWidget>
#include <QEvent>
#include <QGroupBox>
#include <QHash>
#include <QKeyCombination>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollBar>
#include <QSet>
#include <QShortcut>
#include <QSlider>
#include <QSplitterHandle>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTextEdit>
#include <QTimer>
#include <QToolBar>
#include <QToolBox>
#include <QToolButton>
#include <QVariantMap>
#include <QWidget>

namespace {
    constexpr const char* PROP_NO_ACCEL = "_lc_no_accel";
    constexpr const char* PROP_MANAGED_TEXT = "_lc_accel_managed_text";
    constexpr const char* PROP_ORIGINAL_TEXT = "_lc_accel_original_text";
    constexpr const char *PROP_INDEXED_HISTORY = "_lc_accel_indexed_history";
    constexpr const char *PROP_LANG_PENDING = "_lc_accel_lang_pending";
    constexpr const char *OBJ_POPUP_MANAGER = "_lc_popup_accel_manager";
    constexpr const char *OBJ_STACK_MANAGER = "_lc_stack_accel_manager";

    constexpr int WEIGHT_ACTION_OR_BUTTON = 100;
    constexpr int WEIGHT_TAB_OR_TOOLBOX = 80;
    constexpr int WEIGHT_GROUPBOX = 70;
    constexpr int WEIGHT_LABEL_BUDDY = 60;

    constexpr int BONUS_MANUAL_ACCEL = 1000;
    constexpr int BONUS_STANDARD_ACTION = 15;
    constexpr int BONUS_DEFAULT_BUTTON = 15;
    constexpr int BONUS_FIRST_CHAR = 50;
    constexpr int BONUS_WORD_START = 25;
    constexpr int BONUS_CJK_PAREN = 40;
    constexpr int BONUS_UPPERCASE = 10;
    constexpr int PENALTY_VOWEL = -5;
    constexpr int PENALTY_DIGIT = -15;

    constexpr qint64 HUNGARIAN_INF = 1000000000LL;

    bool isAsciiVowel(QChar ch) {
        const QChar lower = ch.toLower();
        return lower == QLatin1Char('a') || lower == QLatin1Char('e') || lower == QLatin1Char('i') || lower == QLatin1Char('o') || lower ==
            QLatin1Char('u') || lower == QLatin1Char('y');
    }

    bool isWordBoundary(QChar ch) {
        return ch.isSpace() || ch == QLatin1Char('-') || ch == QLatin1Char('/') || ch == QLatin1Char('_') || ch == QLatin1Char('(');
    }

    QString normalizeStandardName(const QString& text) {
        QString clean = text;
        const int tabIndex = clean.indexOf(QLatin1Char('\t'));
        if (tabIndex >= 0) {
            clean.truncate(tabIndex);
        }
        clean = clean.trimmed();
        if (clean.endsWith(QLatin1String("..."))) {
            clean.chop(3);
        }
        return clean.trimmed().toLower();
    }

    void collectShortcutKeys(const QKeySequence& sequence, QSet<QChar>& usedKeys) {
        if (sequence.count() != 1) {
            return;
        }

        const QKeyCombination comb = sequence[0];
        const Qt::KeyboardModifiers mods = comb.keyboardModifiers();
        if ((mods & Qt::AltModifier) == 0 || (mods & (Qt::ControlModifier | Qt::MetaModifier)) != 0) {
            return;
        }

        const QString keyText = QKeySequence(comb.key()).toString(QKeySequence::PortableText);
        if (keyText.size() == 1 && keyText.at(0).isLetterOrNumber()) {
            usedKeys.insert(keyText.at(0).toLower());
        }
    }

    QSet<QChar> collectScopeShortcutKeys(const QWidget* scopeRoot) {
        QSet<QChar> usedKeys;
        if (scopeRoot == nullptr) {
            return usedKeys;
        }

        const QList<QAction*> directActions = scopeRoot->actions();
        for (const QAction* action : directActions) {
            if (action != nullptr) {
                for (const QKeySequence& seq : action->shortcuts()) {
                    collectShortcutKeys(seq, usedKeys);
                }
            }
        }

        const QList<QAction*> childActions = scopeRoot->findChildren<QAction*>();
        for (const QAction* action : childActions) {
            if (action != nullptr) {
                for (const QKeySequence& seq : action->shortcuts()) {
                    collectShortcutKeys(seq, usedKeys);
                }
            }
        }

        const QList<QShortcut*> shortcuts = scopeRoot->findChildren<QShortcut*>();
        for (const QShortcut* shortcut : shortcuts) {
            if (shortcut != nullptr) {
                for (const QKeySequence& seq : shortcut->keys()) {
                    collectShortcutKeys(seq, usedKeys);
                }
            }
        }

        return usedKeys;
    }

    class LC_AccelString {
    public:
        struct Candidate {
            QChar m_key;
            int m_basePos = -1;
            int m_weight = 0;
        };

        LC_AccelString() = default;

        LC_AccelString(const QString& originalText, int baseWeight, bool programmersMode, const QSet<QString>& standardNames)
            : m_originalText(originalText), m_baseWeight(baseWeight), m_programmersMode(programmersMode) {
            parseAndScore(standardNames);
        }

        QChar originalAccel() const {
            return m_origAccel;
        }

        bool hasOriginalAccel() const {
            return !m_origAccel.isNull();
        }

        const QString& originalText() const {
            return m_originalText;
        }

        const QList<Candidate>& candidates() const {
            return m_candidates;
        }

        int baseWeight() const {
            return m_baseWeight;
        }

        void assignCandidate(const Candidate& cand) {
            m_assignedBasePos = cand.m_basePos;
            m_assignedKey = cand.m_key;
        }

        bool isAssigned() const {
            return m_assignedBasePos >= 0;
        }

        QChar assignedKey() const {
            return m_assignedKey;
        }

        QString resultText() const {
            if (m_assignedBasePos < 0 || m_assignedBasePos >= m_baseText.size()) {
                return m_baseText;
            }

            QString out = m_baseText;
            out.insert(m_assignedBasePos, QLatin1Char('&'));
            return out;
        }

    private:
        void parseAndScore(const QSet<QString>& standardNames) {
            QList<int> validBasePositions;
            QList<bool> wordStartFlags;
            QList<bool> cjkParenFlags;

            bool prevWasBoundary = true;
            bool foundShortcutTab = false;
            int limitPos = m_originalText.size();

            for (int i = 0; i < m_originalText.size(); ++i) {
                const QChar ch = m_originalText.at(i);

                if (foundShortcutTab) {
                    m_baseText.append(ch);
                    continue;
                }

                if (ch == QLatin1Char('\t')) {
                    foundShortcutTab = true;
                    limitPos = m_baseText.size();
                    m_baseText.append(ch);
                    continue;
                }

                if (ch == QLatin1Char('&')) {
                    if (i + 1 < m_originalText.size()) {
                        const QChar next = m_originalText.at(i + 1);
                        if (next == QLatin1Char('&')) {
                            m_baseText.append(QLatin1String("&&"));
                            prevWasBoundary = false;
                            ++i;
                            continue;
                        }

                        if (next.isLetterOrNumber() && m_origAccel.isNull()) {
                            m_origAccel = next.toLower();
                            m_origAccelBasePos = m_baseText.size();
                            continue;
                        }
                    }
                    continue;
                }

                const int baseIdx = m_baseText.size();
                m_baseText.append(ch);

                if (ch.isLetterOrNumber() && ch.isPrint()) {
                    validBasePositions.append(baseIdx);
                    wordStartFlags.append(prevWasBoundary);

                    const bool inParens = (i > 0 && i + 1 < m_originalText.size() && m_originalText.at(i - 1) == QLatin1Char('(') &&
                        m_originalText.at(i + 1) == QLatin1Char(')'));
                    cjkParenFlags.append(inParens);
                    prevWasBoundary = false;
                }
                else {
                    prevWasBoundary = isWordBoundary(ch);
                }
            }

            const int stdBonus = standardNames.contains(normalizeStandardName(m_baseText)) ? BONUS_STANDARD_ACTION : 0;

            QHash<QChar, Candidate> bestPerKey;
            for (int idx = 0; idx < validBasePositions.size(); ++idx) {
                const int basePos = validBasePositions.at(idx);
                if (basePos >= limitPos) {
                    break;
                }

                const QChar ch = m_baseText.at(basePos);
                const QChar key = ch.toLower();

                int weight = m_baseWeight + stdBonus;
                if (!m_programmersMode && basePos == m_origAccelBasePos) {
                    weight += BONUS_MANUAL_ACCEL;
                }
                if (idx == 0) {
                    weight += BONUS_FIRST_CHAR;
                }
                else if (wordStartFlags.at(idx)) {
                    weight += BONUS_WORD_START;
                }

                if (cjkParenFlags.at(idx)) {
                    weight += BONUS_CJK_PAREN;
                }
                if (ch.isUpper()) {
                    weight += BONUS_UPPERCASE;
                }
                if (ch.isDigit()) {
                    weight += PENALTY_DIGIT;
                }
                else if (isAsciiVowel(ch)) {
                    weight += PENALTY_VOWEL;
                }

                weight -= qMin(basePos, 40) / 2;
                weight = qMax(1, weight);

                auto it = bestPerKey.find(key);
                if (it == bestPerKey.end() || weight > it.value().m_weight) {
                    bestPerKey.insert(key, Candidate{key, basePos, weight});
                }
            }

            m_candidates = bestPerKey.values();
        }

        QString m_originalText;
        QString m_baseText;
        int m_baseWeight = WEIGHT_ACTION_OR_BUTTON;
        bool m_programmersMode = false;
        QChar m_origAccel;
        int m_origAccelBasePos = -1;
        int m_assignedBasePos = -1;
        QChar m_assignedKey;
        QList<Candidate> m_candidates;
    };

    class LC_AccelTarget {
    public:
        enum class Kind {
            Button,
            GroupBox,
            Label,
            Action,
            TabBar,
            ToolBox
        };

        static LC_AccelTarget forObject(Kind kind, QObject* obj) {
            LC_AccelTarget target;
            target.m_kind = kind;
            target.m_object = obj;
            return target;
        }

        static LC_AccelTarget forIndexed(Kind kind, QWidget* widget, int index) {
            LC_AccelTarget target;
            target.m_kind = kind;
            target.m_object = widget;
            target.m_index = index;
            return target;
        }

        QString readOriginalText() const {
            if (m_object == nullptr) {
                return {};
            }

            const QString current = currentText();
            if (m_kind == Kind::TabBar || m_kind == Kind::ToolBox) {
                const QVariantMap history = m_object->property(PROP_INDEXED_HISTORY).toMap();
                if (history.contains(current)) {
                    return history.value(current).toString();
                }
                return current;
            }

            const QVariant managedVar = m_object->property(PROP_MANAGED_TEXT);
            if (managedVar.isValid() && managedVar.toString() == current) {
                const QVariant origVar = m_object->property(PROP_ORIGINAL_TEXT);
                if (origVar.isValid()) {
                    return origVar.toString();
                }
            }
            return current;
        }

        void applyText(const QString& originalText, const QString& newText) const {
            if (m_object == nullptr) {
                return;
            }

            if (m_kind == Kind::TabBar || m_kind == Kind::ToolBox) {
                QVariantMap history = m_object->property(PROP_INDEXED_HISTORY).toMap();
                history.insert(newText, originalText);
                m_object->setProperty(PROP_INDEXED_HISTORY, history);
            }
            else {
                m_object->setProperty(PROP_ORIGINAL_TEXT, originalText);
                m_object->setProperty(PROP_MANAGED_TEXT, newText);
            }

            if (currentText() != newText) {
                setCurrentText(newText);
            }
        }

        QString describe() const {
            if (m_object == nullptr) {
                return QStringLiteral("<null>");
            }
            const QString className = QString::fromLatin1(m_object->metaObject()->className());
            const QString objName = m_object->objectName();
            return QStringLiteral("%1(%2)").arg(className, objName);
        }

    private:
        QString currentText() const {
            switch (m_kind) {
                case Kind::Button: {
                    const auto* btn = qobject_cast<const QAbstractButton*>(m_object);
                    return btn != nullptr ? btn->text() : QString();
                }
                case Kind::GroupBox: {
                    const auto* gb = qobject_cast<const QGroupBox*>(m_object);
                    return gb != nullptr ? gb->title() : QString();
                }
                case Kind::Label: {
                    const auto* lbl = qobject_cast<const QLabel*>(m_object);
                    return lbl != nullptr ? lbl->text() : QString();
                }
                case Kind::Action: {
                    const auto* act = qobject_cast<const QAction*>(m_object);
                    return act != nullptr ? act->text() : QString();
                }
                case Kind::TabBar: {
                    const auto* tb = qobject_cast<const QTabBar*>(m_object);
                    return tb != nullptr ? tb->tabText(m_index) : QString();
                }
                case Kind::ToolBox: {
                    const auto* box = qobject_cast<const QToolBox*>(m_object);
                    return box != nullptr ? box->itemText(m_index) : QString();
                }
            }
            return {};
        }

        void setCurrentText(const QString& text) const {
            switch (m_kind) {
                case Kind::Button: {
                    auto* btn = qobject_cast<QAbstractButton*>(m_object);
                    if (btn != nullptr) {
                        btn->setText(text);
                    }
                    break;
                }
                case Kind::GroupBox: {
                    auto* gb = qobject_cast<QGroupBox*>(m_object);
                    if (gb != nullptr) {
                        gb->setTitle(text);
                    }
                    break;
                }
                case Kind::Label: {
                    auto* lbl = qobject_cast<QLabel*>(m_object);
                    if (lbl != nullptr) {
                        lbl->setText(text);
                    }
                    break;
                }
                case Kind::Action: {
                    auto* act = qobject_cast<QAction*>(m_object);
                    if (act != nullptr) {
                        act->setText(text);
                    }
                    break;
                }
                case Kind::TabBar: {
                    auto* tb = qobject_cast<QTabBar*>(m_object);
                    if (tb != nullptr) {
                        tb->setTabText(m_index, text);
                    }
                    break;
                }
                case Kind::ToolBox: {
                    auto* box = qobject_cast<QToolBox*>(m_object);
                    if (box != nullptr) {
                        box->setItemText(m_index, text);
                    }
                    break;
                }
            }
        }

        Kind m_kind = Kind::Button;
        QObject* m_object = nullptr;
        int m_index = -1;
    };

    class LC_AccelManagerAlgorithm {
    public:
        static void assign(QList<LC_AccelString>& items, const QSet<QChar>& usedKeys, LC_AcceleratorManager::MatchingPolicy policy) {
            if (items.isEmpty()) {
                return;
            }

            if (policy == LC_AcceleratorManager::MatchingPolicy::Optimal) {
                assignOptimal(items, usedKeys);
            }
            else {
                assignHeuristic(items, usedKeys);
            }
        }

    private:
        static void assignOptimal(QList<LC_AccelString>& items, const QSet<QChar>& usedKeys) {
            QList<QChar> distinctKeys;
            QHash<QChar, int> keyToCol;

            for (const LC_AccelString& item : items) {
                for (const LC_AccelString::Candidate& cand : item.candidates()) {
                    if (!usedKeys.contains(cand.m_key) && !keyToCol.contains(cand.m_key)) {
                        keyToCol.insert(cand.m_key, distinctKeys.size());
                        distinctKeys.append(cand.m_key);
                    }
                }
            }

            const int n = items.size();
            const int m = distinctKeys.size();
            if (m == 0) {
                return;
            }

            const int cols = m + n;
            QList<QHash<int, LC_AccelString::Candidate>> rowCandidates(n);
            for (int i = 0; i < n; ++i) {
                for (const LC_AccelString::Candidate& cand : items.at(i).candidates()) {
                    auto it = keyToCol.constFind(cand.m_key);
                    if (it != keyToCol.constEnd()) {
                        rowCandidates[i].insert(it.value(), cand);
                    }
                }
            }

            auto edgeCost = [&](int row1Based, int col1Based) -> qint64 {
                if (col1Based > m) {
                    return 0;
                }
                const auto& candMap = rowCandidates.at(row1Based - 1);
                auto it = candMap.constFind(col1Based - 1);
                if (it != candMap.constEnd()) {
                    return -static_cast<qint64>(it.value().m_weight);
                }
                return HUNGARIAN_INF;
            };

            QList<qint64> u(n + 1, 0);
            QList<qint64> v(cols + 1, 0);
            QList<int> p(cols + 1, 0);
            QList<int> way(cols + 1, 0);

            for (int i = 1; i <= n; ++i) {
                p[0] = i;
                int j0 = 0;
                QList<qint64> minv(cols + 1, HUNGARIAN_INF * 2);
                QList<bool> visited(cols + 1, false);

                do {
                    visited[j0] = true;
                    const int i0 = p[j0];
                    qint64 delta = HUNGARIAN_INF * 2;
                    int j1 = 0;

                    for (int j = 1; j <= cols; ++j) {
                        if (!visited[j]) {
                            const qint64 cur = edgeCost(i0, j) - u[i0] - v[j];
                            if (cur < minv[j]) {
                                minv[j] = cur;
                                way[j] = j0;
                            }
                            if (minv[j] < delta) {
                                delta = minv[j];
                                j1 = j;
                            }
                        }
                    }

                    for (int j = 0; j <= cols; ++j) {
                        if (visited[j]) {
                            u[p[j]] += delta;
                            v[j] -= delta;
                        }
                        else {
                            minv[j] -= delta;
                        }
                    }
                    j0 = j1;
                }
                while (p[j0] != 0);

                do {
                    const int j1 = way[j0];
                    p[j0] = p[j1];
                    j0 = j1;
                }
                while (j0 != 0);
            }

            for (int j = 1; j <= m; ++j) {
                const int rowIdx = p[j] - 1;
                if (rowIdx >= 0 && rowIdx < n) {
                    auto it = rowCandidates.at(rowIdx).constFind(j - 1);
                    if (it != rowCandidates.at(rowIdx).constEnd()) {
                        items[rowIdx].assignCandidate(it.value());
                    }
                }
            }
        }

        static void assignHeuristic(QList<LC_AccelString>& items, const QSet<QChar>& usedKeys) {
            QSet<QChar> taken = usedKeys;
            QList<bool> assigned(items.size(), false);

            for (int step = 0; step < items.size(); ++step) {
                int bestItem = -1;
                LC_AccelString::Candidate bestCandidate;
                int bestAvailableCount = 0;

                for (int i = 0; i < items.size(); ++i) {
                    if (assigned.at(i)) {
                        continue;
                    }

                    int availableCount = 0;
                    LC_AccelString::Candidate itemBest;
                    for (const LC_AccelString::Candidate& cand : items.at(i).candidates()) {
                        if (taken.contains(cand.m_key)) {
                            continue;
                        }
                        ++availableCount;
                        if (itemBest.m_basePos < 0 || cand.m_weight > itemBest.m_weight) {
                            itemBest = cand;
                        }
                    }

                    if (availableCount == 0) {
                        continue;
                    }

                    bool takeThis = false;
                    if (bestItem < 0) {
                        takeThis = true;
                    }
                    else if (itemBest.m_weight != bestCandidate.m_weight) {
                        takeThis = itemBest.m_weight > bestCandidate.m_weight;
                    }
                    else if (availableCount != bestAvailableCount) {
                        takeThis = availableCount < bestAvailableCount;
                    }
                    else {
                        takeThis = items.at(i).baseWeight() > items.at(bestItem).baseWeight();
                    }

                    if (takeThis) {
                        bestItem = i;
                        bestCandidate = itemBest;
                        bestAvailableCount = availableCount;
                    }
                }

                if (bestItem < 0) {
                    break;
                }

                items[bestItem].assignCandidate(bestCandidate);
                assigned[bestItem] = true;
                taken.insert(bestCandidate.m_key);
            }
        }
    };

    class LC_PopupAccelManager;
    class LC_WidgetStackAccelManager;
    class LC_AutoAccelFilter;

    class LC_AcceleratorManagerPrivate {
    public:
        static LC_AcceleratorManagerPrivate& instance() {
            static LC_AcceleratorManagerPrivate s_instance;
            return s_instance;
        }

        void manage(QWidget* widget, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode);

        void setMatchingPolicy(LC_AcceleratorManager::MatchingPolicy policy) {
            m_policy = policy;
        }

        LC_AcceleratorManager::MatchingPolicy matchingPolicy() const {
            return m_policy;
        }

        void setAutoManage(bool enabled);

        bool isAutoManageEnabled() const {
            return m_autoManage;
        }

        void addStandardActionName(const QString& name) {
            const QString normalized = normalizeStandardName(name);
            if (!normalized.isEmpty()) {
                m_standardNames.insert(normalized);
            }
        }

    private:
        struct ScopeEntry {
            LC_AccelTarget m_target;
            int m_weight = WEIGHT_ACTION_OR_BUTTON;
        };

        void manageScope(QWidget* scopeRoot, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode);

        void manageMenu(QMenu* menu, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode);

        void manageMenuBar(QMenuBar* menuBar, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode);

        void collectMenuActions(const QList<QAction*>& actions, QList<ScopeEntry>& entries, LC_AcceleratorManager::MatchingPolicy policy,
                                bool programmersMode);

        void collectWidgetEntries(QWidget* widget, QList<ScopeEntry>& entries, QList<QWidget*>& childScopes, const QWidget* scopeRoot,
                                  LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode);

        void resolveAndApply(const QList<ScopeEntry>& entries, const QSet<QChar>& usedKeys, LC_AcceleratorManager::MatchingPolicy policy,
                             bool programmersMode);

        void hookPopupMenu(QMenu* menu, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode);

        void hookStackWidget(QWidget* stackWidget, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode);

        bool shouldSkipSubtree(const QWidget* widget) const;

        LC_AcceleratorManager::MatchingPolicy m_policy = LC_AcceleratorManager::MatchingPolicy::Optimal;
        bool m_autoManage = false;
        QSet<QString> m_standardNames;
        QPointer<LC_AutoAccelFilter> m_autoFilter;
    };

    class LC_PopupAccelManager : public QObject {
    public:
        LC_PopupAccelManager(QMenu* menu, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode)
            : QObject(menu), m_menu(menu), m_policy(policy), m_programmersMode(programmersMode) {
            setObjectName(QLatin1String(OBJ_POPUP_MANAGER));
            if (m_menu != nullptr) {
                connect(m_menu, &QMenu::aboutToShow, this, &LC_PopupAccelManager::onAboutToShow);
            }
        }

        void updateConfig(LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode) {
            m_policy = policy;
            m_programmersMode = programmersMode;
        }

    private:
        void onAboutToShow() {
            if (m_menu != nullptr && !LC_AcceleratorManager::isNoAccel(m_menu)) {
                LC_AcceleratorManagerPrivate::instance().manage(m_menu, m_policy, m_programmersMode);
            }
        }

        QMenu* m_menu = nullptr;
        LC_AcceleratorManager::MatchingPolicy m_policy;
        bool m_programmersMode = false;
    };

    class LC_WidgetStackAccelManager : public QObject {
    public:
        LC_WidgetStackAccelManager(QWidget* stackWidget, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode)
            : QObject(stackWidget), m_stackWidget(stackWidget), m_policy(policy), m_programmersMode(programmersMode) {
            setObjectName(QLatin1String(OBJ_STACK_MANAGER));
            if (auto* stacked = qobject_cast<QStackedWidget*>(stackWidget)) {
                connect(stacked, &QStackedWidget::currentChanged, this, &LC_WidgetStackAccelManager::onCurrentChanged);
            }
            else if (auto* tabs = qobject_cast<QTabWidget*>(stackWidget)) {
                connect(tabs, &QTabWidget::currentChanged, this, &LC_WidgetStackAccelManager::onCurrentChanged);
            }
        }

        void updateConfig(LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode) {
            m_policy = policy;
            m_programmersMode = programmersMode;
        }

    private:
        void onCurrentChanged(int index) {
            QWidget* page = nullptr;
            if (auto* stacked = qobject_cast<QStackedWidget*>(m_stackWidget)) {
                page = stacked->widget(index);
            }
            else if (auto* tabs = qobject_cast<QTabWidget*>(m_stackWidget)) {
                page = tabs->widget(index);
            }

            if (page != nullptr && !LC_AcceleratorManager::isNoAccel(page)) {
                LC_AcceleratorManagerPrivate::instance().manage(page, m_policy, m_programmersMode);
            }
        }

        QWidget* m_stackWidget = nullptr;
        LC_AcceleratorManager::MatchingPolicy m_policy;
        bool m_programmersMode = false;
    };

    class LC_AutoAccelFilter : public QObject {
    public:
        explicit LC_AutoAccelFilter(QObject* parent = nullptr)
            : QObject(parent) {}

    protected:
        bool eventFilter(QObject *watched, QEvent *event) override
        {
            if (event == nullptr)
            {
                return false;
            }

            const QEvent::Type type = event->type();
            if (type != QEvent::Show
                && type != QEvent::LanguageChange
                && type != QEvent::ActionAdded
                && type != QEvent::ActionRemoved)
            {
                return false;
            }

            auto *widget = qobject_cast<QWidget *>(watched);
            if (widget == nullptr || LC_AcceleratorManager::isNoAccel(widget))
            {
                return false;
            }

            if (auto *menuBar = qobject_cast<QMenuBar *>(widget))
            {
                if (type == QEvent::ActionAdded || type == QEvent::ActionRemoved || type == QEvent::Show)
                {
                    scheduleDeferredManage(menuBar);
                }
                return false;
            }

            if (auto *menu = qobject_cast<QMenu *>(widget))
            {
                if (type == QEvent::Show)
                {
                    LC_AcceleratorManager::manage(menu);
                }
                return false;
            }

            if (!isManageableWindow(widget))
            {
                return false;
            }

            if (type == QEvent::Show)
            {
                LC_AcceleratorManager::manage(widget);
            }
            else if (type == QEvent::LanguageChange)
            {
                scheduleDeferredManage(widget);
            }

            return false;
        }

    private:
        static bool isManageableWindow(const QWidget* widget) {
            if (widget == nullptr || !widget->isWindow()) {
                return false;
            }

            const Qt::WindowType winType = widget->windowType();
            if (winType == Qt::ToolTip || winType == Qt::SplashScreen || winType == Qt::Popup) {
                return false;
            }

            if (widget->inherits("QComboBoxPrivateContainer")) {
                return false;
            }

            return true;
        }

        static void scheduleDeferredManage(QWidget* widget) {
            if (widget == nullptr || widget->property(PROP_LANG_PENDING).toBool()) {
                return;
            }

            widget->setProperty(PROP_LANG_PENDING, true);
            QPointer<QWidget> safeWidget(widget);
            QTimer::singleShot(0, widget, [safeWidget]() {
                if (safeWidget != nullptr) {
                    safeWidget->setProperty(PROP_LANG_PENDING, false);
                    if (!LC_AcceleratorManager::isNoAccel(safeWidget)) {
                        LC_AcceleratorManager::manage(safeWidget);
                    }
                }
            });
        }
    };

    void LC_AcceleratorManagerPrivate::setAutoManage(bool enabled) {
        if (m_autoManage == enabled) {
            return;
        }

        m_autoManage = enabled;
        if (qApp == nullptr) {
            return;
        }

        if (enabled) {
            if (m_autoFilter == nullptr) {
                m_autoFilter = new LC_AutoAccelFilter(qApp);
            }
            qApp->installEventFilter(m_autoFilter);
        }
        else if (m_autoFilter != nullptr) {
            qApp->removeEventFilter(m_autoFilter);
            m_autoFilter->deleteLater();
            m_autoFilter = nullptr;
        }
    }

    void LC_AcceleratorManagerPrivate::manage(QWidget* widget, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode) {
        if (widget == nullptr || LC_AcceleratorManager::isNoAccel(widget)) {
            return;
        }

        if (auto* menu = qobject_cast<QMenu*>(widget)) {
            manageMenu(menu, policy, programmersMode);
            return;
        }

        if (auto* menuBar = qobject_cast<QMenuBar*>(widget)) {
            manageMenuBar(menuBar, policy, programmersMode);
            return;
        }

        manageScope(widget, policy, programmersMode);
    }

    void LC_AcceleratorManagerPrivate::manageMenu(QMenu* menu, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode) {
        if (menu == nullptr || LC_AcceleratorManager::isNoAccel(menu)) {
            return;
        }

        hookPopupMenu(menu, policy, programmersMode);

        QList<ScopeEntry> entries;
        collectMenuActions(menu->actions(), entries, policy, programmersMode);
        const QSet<QChar> usedKeys = collectScopeShortcutKeys(menu);
        resolveAndApply(entries, usedKeys, policy, programmersMode);
    }

    void LC_AcceleratorManagerPrivate::manageMenuBar(QMenuBar* menuBar, LC_AcceleratorManager::MatchingPolicy policy,
                                                     bool programmersMode) {
        if (menuBar == nullptr || LC_AcceleratorManager::isNoAccel(menuBar)) {
            return;
        }

        QList<ScopeEntry> entries;
        collectMenuActions(menuBar->actions(), entries, policy, programmersMode);
        const QSet<QChar> usedKeys = collectScopeShortcutKeys(menuBar);
        resolveAndApply(entries, usedKeys, policy, programmersMode);
    }

    void LC_AcceleratorManagerPrivate::collectMenuActions(const QList<QAction*>& actions, QList<ScopeEntry>& entries,
                                                          LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode) {
        for (QAction* action : actions) {
            if (action == nullptr || action->isSeparator()) {
                continue;
            }

            if (action->menu() != nullptr) {
                hookPopupMenu(action->menu(), policy, programmersMode);
            }

            if (!action->text().isEmpty()) {
                entries.append(ScopeEntry{LC_AccelTarget::forObject(LC_AccelTarget::Kind::Action, action), WEIGHT_ACTION_OR_BUTTON});
            }
        }
    }

    void LC_AcceleratorManagerPrivate::manageScope(QWidget* scopeRoot, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode) {
        QList<ScopeEntry> entries;
        QList<QWidget*> childScopes;
        collectWidgetEntries(scopeRoot, entries, childScopes, scopeRoot, policy, programmersMode);

        const QSet<QChar> usedKeys = collectScopeShortcutKeys(scopeRoot);
        resolveAndApply(entries, usedKeys, policy, programmersMode);

        for (QWidget* childScope : childScopes) {
            manage(childScope, policy, programmersMode);
        }
    }

    bool LC_AcceleratorManagerPrivate::shouldSkipSubtree(const QWidget* widget) const {
        return qobject_cast<const QAbstractItemView*>(widget) != nullptr || qobject_cast<const QComboBox*>(widget) != nullptr ||
            qobject_cast<const QAbstractSpinBox*>(widget) != nullptr || qobject_cast<const QLineEdit*>(widget) != nullptr || qobject_cast<
                const QTextEdit*>(widget) != nullptr || qobject_cast<const QPlainTextEdit*>(widget) != nullptr || qobject_cast<const
                QStatusBar*>(widget) != nullptr || qobject_cast<const QScrollBar*>(widget) != nullptr || qobject_cast<const QSlider
                *>(widget) != nullptr || qobject_cast<const QDial*>(widget) != nullptr || qobject_cast<const QProgressBar*>(widget) !=
            nullptr || qobject_cast<const QSplitterHandle*>(widget) != nullptr || qobject_cast<const QToolBar*>(widget) != nullptr;
    }

    void LC_AcceleratorManagerPrivate::collectWidgetEntries(QWidget* widget, QList<ScopeEntry>& entries, QList<QWidget*>& childScopes,
                                                            const QWidget* scopeRoot, LC_AcceleratorManager::MatchingPolicy policy,
                                                            bool programmersMode) {
        if (widget == nullptr || LC_AcceleratorManager::isNoAccel(widget)) {
            return;
        }

        if (widget != scopeRoot) {
            if (qobject_cast<QMenuBar*>(widget) != nullptr || qobject_cast<QMenu*>(widget) != nullptr) {
                childScopes.append(widget);
                return;
            }
        }

        if (shouldSkipSubtree(widget)) {
            return;
        }

        if (auto* tabWidget = qobject_cast<QTabWidget*>(widget)) {
            hookStackWidget(tabWidget, policy, programmersMode);

            QTabBar* tabBar = tabWidget->tabBar();
            if (tabBar != nullptr && !LC_AcceleratorManager::isNoAccel(tabBar)) {
                for (int i = 0; i < tabBar->count(); ++i) {
                    if (!tabBar->tabText(i).isEmpty()) {
                        entries.append(ScopeEntry{
                            LC_AccelTarget::forIndexed(LC_AccelTarget::Kind::TabBar, tabBar, i),
                            WEIGHT_TAB_OR_TOOLBOX
                        });
                    }
                }
            }

            for (int i = 0; i < tabWidget->count(); ++i) {
                QWidget* page = tabWidget->widget(i);
                if (page != nullptr && !LC_AcceleratorManager::isNoAccel(page)) {
                    childScopes.append(page);
                }
            }
            return;
        }

        if (auto* stacked = qobject_cast<QStackedWidget*>(widget)) {
            hookStackWidget(stacked, policy, programmersMode);
            for (int i = 0; i < stacked->count(); ++i) {
                QWidget* page = stacked->widget(i);
                if (page != nullptr && !LC_AcceleratorManager::isNoAccel(page)) {
                    childScopes.append(page);
                }
            }
            return;
        }

        if (auto* toolBox = qobject_cast<QToolBox*>(widget)) {
            for (int i = 0; i < toolBox->count(); ++i) {
                if (!toolBox->itemText(i).isEmpty()) {
                    entries.append(ScopeEntry{
                        LC_AccelTarget::forIndexed(LC_AccelTarget::Kind::ToolBox, toolBox, i),
                        WEIGHT_TAB_OR_TOOLBOX
                    });
                }
                QWidget* page = toolBox->widget(i);
                if (page != nullptr && !LC_AcceleratorManager::isNoAccel(page)) {
                    childScopes.append(page);
                }
            }
            return;
        }

        if (auto* tabBar = qobject_cast<QTabBar*>(widget)) {
            for (int i = 0; i < tabBar->count(); ++i) {
                if (!tabBar->tabText(i).isEmpty()) {
                    entries.append(ScopeEntry{LC_AccelTarget::forIndexed(LC_AccelTarget::Kind::TabBar, tabBar, i), WEIGHT_TAB_OR_TOOLBOX});
                }
            }
            return;
        }

        if (auto* button = qobject_cast<QAbstractButton*>(widget)) {
            bool skipButton = false;
            if (auto* toolBtn = qobject_cast<QToolButton*>(button)) {
                if (toolBtn->menu() != nullptr) {
                    hookPopupMenu(toolBtn->menu(), policy, programmersMode);
                }
                if (toolBtn->toolButtonStyle() == Qt::ToolButtonIconOnly || toolBtn->defaultAction() != nullptr) {
                    skipButton = true;
                }
            }
            else if (auto* pushBtn = qobject_cast<QPushButton*>(button)) {
                if (pushBtn->menu() != nullptr) {
                    hookPopupMenu(pushBtn->menu(), policy, programmersMode);
                }
            }

            if (!skipButton && !button->text().isEmpty()) {
                int weight = WEIGHT_ACTION_OR_BUTTON;
                if (auto* pushBtn = qobject_cast<QPushButton*>(button)) {
                    if (pushBtn->isDefault() || pushBtn->autoDefault()) {
                        weight += BONUS_DEFAULT_BUTTON;
                    }
                }
                entries.append(ScopeEntry{LC_AccelTarget::forObject(LC_AccelTarget::Kind::Button, button), weight});
            }
        }
        else if (auto* groupBox = qobject_cast<QGroupBox*>(widget)) {
            if (!groupBox->title().isEmpty()) {
                entries.append(ScopeEntry{LC_AccelTarget::forObject(LC_AccelTarget::Kind::GroupBox, groupBox), WEIGHT_GROUPBOX});
            }
        }
        else if (auto* label = qobject_cast<QLabel*>(widget)) {
            if (label->buddy() != nullptr && !label->text().isEmpty() && !Qt::mightBeRichText(label->text())) {
                entries.append(ScopeEntry{LC_AccelTarget::forObject(LC_AccelTarget::Kind::Label, label), WEIGHT_LABEL_BUDDY});
            }
        }

        const QObjectList& children = widget->children();
        for (QObject* childObj : children) {
            auto* childWidget = qobject_cast<QWidget*>(childObj);
            if (childWidget != nullptr) {
                collectWidgetEntries(childWidget, entries, childScopes, scopeRoot, policy, programmersMode);
            }
        }
    }

    void LC_AcceleratorManagerPrivate::resolveAndApply(const QList<ScopeEntry>& entries, const QSet<QChar>& usedKeys,
                                                       LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode) {
        if (entries.isEmpty()) {
            return;
        }

        QList<LC_AccelString> strings;
        strings.reserve(entries.size());
        QHash<QChar, QList<int>> manualCollisions;

        for (int i = 0; i < entries.size(); ++i) {
            const QString originalText = entries.at(i).m_target.readOriginalText();
            LC_AccelString accelStr(originalText, entries.at(i).m_weight, programmersMode, m_standardNames);
            if (programmersMode && accelStr.hasOriginalAccel()) {
                const QChar key = accelStr.originalAccel();
                manualCollisions[key].append(i);
                if (usedKeys.contains(key)) {
                    LC_ERR << "LC_AcceleratorManager: Manual accelerator &" << key << "on" << entries.at(i).m_target.describe() <<
                        "conflicts with Alt+shortcut";
                }
            }
            strings.append(accelStr);
        }

        if (programmersMode) {
            for (auto it = manualCollisions.constBegin(); it != manualCollisions.constEnd(); ++it) {
                if (it.value().size() > 1) {
                    LC_ERR << "LC_AcceleratorManager: Duplicate manual accelerator &" << it.key() << "on" << it.value().size() << "items";
                }
            }
        }

        LC_AccelManagerAlgorithm::assign(strings, usedKeys, policy);

        for (int i = 0; i < entries.size(); ++i) {
            const LC_AccelString& str = strings.at(i);
            if (programmersMode && !str.isAssigned()) {
                LC_ERR << "LC_AcceleratorManager: No accelerator assigned for" << entries.at(i).m_target.describe() << "text:" << str.
                    originalText();
            }
            entries.at(i).m_target.applyText(str.originalText(), str.resultText());
        }
    }

    void LC_AcceleratorManagerPrivate::hookPopupMenu(QMenu* menu, LC_AcceleratorManager::MatchingPolicy policy, bool programmersMode) {
        if (menu == nullptr) {
            return;
        }

        auto* existingObj = menu->findChild<QObject*>(QLatin1String(OBJ_POPUP_MANAGER), Qt::FindDirectChildrenOnly);
        auto* existing = dynamic_cast<LC_PopupAccelManager*>(existingObj);
        if (existing != nullptr) {
            existing->updateConfig(policy, programmersMode);
            return;
        }

        [[maybe_unused]] auto* manager = new LC_PopupAccelManager(menu, policy, programmersMode);
    }

    void LC_AcceleratorManagerPrivate::hookStackWidget(QWidget* stackWidget, LC_AcceleratorManager::MatchingPolicy policy,
                                                       bool programmersMode) {
        if (stackWidget == nullptr) {
            return;
        }

        auto* existingObj = stackWidget->findChild<QObject*>(QLatin1String(OBJ_STACK_MANAGER), Qt::FindDirectChildrenOnly);
        auto* existing = dynamic_cast<LC_WidgetStackAccelManager*>(existingObj);
        if (existing != nullptr) {
            existing->updateConfig(policy, programmersMode);
            return;
        }

        [[maybe_unused]] auto* manager = new LC_WidgetStackAccelManager(stackWidget, policy, programmersMode);
    }
}

void LC_AcceleratorManager::manage(QWidget* widget, bool programmersMode) {
    manage(widget, matchingPolicy(), programmersMode);
}

void LC_AcceleratorManager::manage(QWidget* widget, MatchingPolicy policy, bool programmersMode) {
    LC_AcceleratorManagerPrivate::instance().manage(widget, policy, programmersMode);
}

void LC_AcceleratorManager::setNoAccel(QWidget* widget) {
    if (widget != nullptr) {
        widget->setProperty(PROP_NO_ACCEL, true);
    }
}

bool LC_AcceleratorManager::isNoAccel(const QWidget* widget) {
    if (widget == nullptr) {
        return true;
    }
    return widget->property(PROP_NO_ACCEL).toBool();
}

void LC_AcceleratorManager::setMatchingPolicy(MatchingPolicy policy) {
    LC_AcceleratorManagerPrivate::instance().setMatchingPolicy(policy);
}

LC_AcceleratorManager::MatchingPolicy LC_AcceleratorManager::matchingPolicy() {
    return LC_AcceleratorManagerPrivate::instance().matchingPolicy();
}

void LC_AcceleratorManager::setAutoManage(bool enabled) {
    LC_AcceleratorManagerPrivate::instance().setAutoManage(enabled);
}

bool LC_AcceleratorManager::isAutoManageEnabled() {
    return LC_AcceleratorManagerPrivate::instance().isAutoManageEnabled();
}

void LC_AcceleratorManager::addStandardActionName(const QString& name) {
    LC_AcceleratorManagerPrivate::instance().addStandardActionName(name);
}
