#ifndef LC_DOCS_TEXT_H
#define LC_DOCS_TEXT_H

#include <QList>
#include <QString>
#include <QStringList>
#include <initializer_list>

/*
 * Provider-neutral documentation text model.
 *
 * The action descriptors, the tool-window descriptors and (from Phase 4 on) the
 * structured documents all describe their prose with these types, so a text
 * written for one page kind renders the same way on every other page kind.
 * The placeholder contract is described in
 * docs/actions/PROMPT_action_docs_pipeline.md, sections 7.1.1 and 7.3.
 */

/*
 * Semantic placeholders (%1 ... %99) of documentation text.
 *
 * The vocabulary is closed: a UI name that fits none of these types is left in
 * plain prose instead of being tagged, so every enumerator here renders a real,
 * existing key, gesture, keyword or control.
 */
enum class LC_CompoundStringPlaceholderType {
    Key, // key, chord, or modifier combination without a gesture:
    //   Esc, Enter, Space, F2, Ctrl+Z, Ctrl+Shift, Ctrl+Space, Ctrl
    Action, // pointer gesture or physical interaction, one entry per gesture:
    //   click, double-click, right-click, Ctrl-click, Shift-click, drag,
    //   wheel scroll (CTRL+LMB click normalises to Ctrl-click)
    Prompt, // verbatim tr("...") prompt fragment, quoted whole:
    //   "Select the entities to trim"
    Command, // keyword typed at the command line, lowercase as in the code:
    //   close, undo, redo
    UiElement, // labelled element the reader must find: menu name (Edit), menu item
    //   (Paste, Copy Quick, Paste Transform), toolbar button, dock title,
    //   input surface (command line, status bar)
    Option, // label of one of this action's own options, spelled exactly as the
    //   options panel shows it: Offset X, In place, Pen mode
    Choice, // one value of a choice option of this action, spelled exactly as the
    //   control shows it: Active, Original, Original (Resolved)
};

inline QString lcDocsPlaceholderTypeToString(LC_CompoundStringPlaceholderType type) {
    switch (type) {
        case LC_CompoundStringPlaceholderType::Key:
            return QStringLiteral("key");
        case LC_CompoundStringPlaceholderType::Action:
            return QStringLiteral("action");
        case LC_CompoundStringPlaceholderType::Prompt:
            return QStringLiteral("prompt");
        case LC_CompoundStringPlaceholderType::UiElement:
            return QStringLiteral("uiElement");
        case LC_CompoundStringPlaceholderType::Option:
            return QStringLiteral("option");
        case LC_CompoundStringPlaceholderType::Choice:
            return QStringLiteral("choice");
        case LC_CompoundStringPlaceholderType::Command:
            break;
    }
    return QStringLiteral("command");
}

/*
 * Optional cross-reference attached to a placeholder.
 *
 * `None` keeps the action-descriptor behaviour: the term is only styled. The
 * other kinds turn it into a link, which the manual pages need from Phase 2 on;
 * action descriptors must not carry one, and LC_ActionDescriptor::validate()
 * rejects them. `targetId` names the target page, `targetAnchor` a section
 * anchor inside it, so an action page can link to a group page and a paragraph
 * can link to a section of the same page.
 */
enum class LC_StringLinkKind {
    None,
    Action,
    Group,
    Page,
    Anchor,
};

struct LC_CompoundStringPlaceholder {
    LC_CompoundStringPlaceholderType type = LC_CompoundStringPlaceholderType::Command;
    QString text;
    LC_StringLinkKind linkKind = LC_StringLinkKind::None;
    QString targetId;
    QString targetAnchor;

    bool isLink() const {
        return linkKind != LC_StringLinkKind::None;
    }

    bool hasLinkTarget() const {
        return !targetId.isEmpty() || !targetAnchor.isEmpty();
    }
};

/*
 * Collects the %N indices of a format string, in order of appearance, and
 * reports every violation of the %1..%99 contract to \a errors (optional).
 */
inline QList<int> lcDocsTokens(const QString& text, QStringList* errors = nullptr) {
    QList<int> indices;
    const int size = static_cast<int>(text.size());
    for (int i = 0; i < size; ++i) {
        if (text.at(i) != QLatin1Char('%')) {
            continue;
        }
        int j = i + 1;
        QString digits;
        while (j < size) {
            const QChar c = text.at(j);
            if (c < QLatin1Char('0') || c > QLatin1Char('9')) {
                break;
            }
            digits.append(c);
            ++j;
        }
        if (digits.isEmpty()) {
            if (j < size && text.at(j) == QLatin1Char('%') && errors != nullptr) {
                errors->append(QStringLiteral("'%%' is not an escape sequence; write a single '%'"));
            }
            continue;
        }
        i = j - 1;
        if (digits.size() > 2) {
            if (errors != nullptr) {
                errors->append(QStringLiteral("%%%1 has more than two digits").arg(digits));
            }
            continue;
        }
        if (digits.size() > 1 && digits.at(0) == QLatin1Char('0')) {
            if (errors != nullptr) {
                errors->append(QStringLiteral("%%%1 has a leading zero").arg(digits));
            }
            continue;
        }
        const int index = digits.toInt();
        if (index == 0) {
            if (errors != nullptr) {
                errors->append(QStringLiteral("%0 is not a placeholder (indices start at 1)"));
            }
            continue;
        }
        indices.append(index);
    }
    return indices;
}

/*
 * A documentation text: either a plain string, or a format string with typed
 * placeholders -- tr("Hold %1 to snap the angle.") plus {Msg::Key, tr("Shift")}
 * -- that the UI renders per placeholder type. Indices are positional: the
 * n-th initializer belongs to %n, so a gap, a duplicate or an index-vs-token
 * mismatch cannot be expressed. Format strings are tr(...) at the call site, so
 * a translator sees "%1", never a hard-coded key name.
 *
 * Construction from QString / const char* keeps every text without
 * placeholders unchanged: about.goal = tr("..."), status == tr("First point").
 */
class LC_CompoundString {
public:
    using Type = LC_CompoundStringPlaceholderType;
    using Placeholder = LC_CompoundStringPlaceholder;

    static constexpr Type Key = Type::Key;
    static constexpr Type Action = Type::Action;
    static constexpr Type Prompt = Type::Prompt;
    static constexpr Type Command = Type::Command;
    static constexpr Type UiElement = Type::UiElement;
    static constexpr Type Option = Type::Option;
    static constexpr Type Choice = Type::Choice;

    LC_CompoundString() = default;
    LC_CompoundString(const QString& text) : m_text(text) {}
    LC_CompoundString(const char* text) : m_text(QString::fromUtf8(text)) {}

    LC_CompoundString(const QString& format, std::initializer_list<Placeholder> placeholders)
        : m_text(format), m_placeholders(placeholders) {}

    LC_CompoundString(const QString& format, QList<Placeholder> placeholders)
        : m_text(format), m_placeholders(std::move(placeholders)) {}

    LC_CompoundString(const char* format, std::initializer_list<Placeholder> placeholders)
        : m_text(QString::fromUtf8(format)), m_placeholders(placeholders) {}

    LC_CompoundString(const char* format, const Placeholder& placeholder)
        : m_text(QString::fromUtf8(format)) {
            m_placeholders.push_back(placeholder);
    }


    /*
     * Link factories for placeholders that point at another page or section.
     * The optional trailing \a type keeps the styling of the term independent of
     * the link, so "Edit > Paste" can stay a uiElement while linking to the
     * paste action page.
     */
    static Placeholder actionLink(const QString& actionId, const QString& label, const QString& anchor = QString(),
                                  Type type = Type::UiElement) {
        return Placeholder{type, label, LC_StringLinkKind::Action, actionId, anchor};
    }

    static Placeholder groupLink(const QString& groupId, const QString& label, const QString& anchor = QString(),
                                 Type type = Type::UiElement) {
        return Placeholder{type, label, LC_StringLinkKind::Group, groupId, anchor};
    }

    static Placeholder pageLink(const QString& pageId, const QString& label, const QString& anchor = QString(),
                                Type type = Type::UiElement) {
        return Placeholder{type, label, LC_StringLinkKind::Page, pageId, anchor};
    }

    static Placeholder anchorLink(const QString& anchorId, const QString& label, Type type = Type::UiElement) {
        return Placeholder{type, label, LC_StringLinkKind::Anchor, QString(), anchorId};
    }

    bool isEmpty() const {
        return m_text.isEmpty();
    }

    const QString& text() const {
        return m_text;
    }

    const QList<Placeholder>& placeholders() const {
        return m_placeholders;
    }

    int placeholderCount() const {
        return static_cast<int>(m_placeholders.size());
    }

    bool hasPlaceholders() const {
        return !m_placeholders.isEmpty();
    }

    int tokenCount() const {
        return static_cast<int>(lcDocsTokens(m_text).size());
    }

    template <typename LiteralFn, typename PlaceholderFn>
    QString expand(LiteralFn&& literalFn, PlaceholderFn&& placeholderFn) const {
        if (m_text.isEmpty()) {
            return QString();
        }
        if (m_placeholders.isEmpty()) {
            return literalFn(m_text);
        }

        QString result;
        result.reserve(m_text.size() + m_placeholders.size() * 24);

        const int len = static_cast<int>(m_text.size());
        int chunkStart = 0;

        for (int i = 0; i < len; ++i) {
            if (m_text.at(i) != QLatin1Char('%')) {
                continue;
            }

            int j = i + 1;
            QString digits;
            while (j < len && digits.size() < 2) {
                const QChar c = m_text.at(j);
                if (c < QLatin1Char('0') || c > QLatin1Char('9')) {
                    break;
                }
                digits.append(c);
                ++j;
            }

            if (digits.isEmpty() || (digits.size() > 1 && digits.at(0) == QLatin1Char('0'))) {
                continue;
            }

            const int index = digits.toInt();
            if (index < 1 || index > static_cast<int>(m_placeholders.size())) {
                continue;
            }

            if (i > chunkStart) {
                result.append(literalFn(m_text.mid(chunkStart, i - chunkStart)));
            }

            result.append(placeholderFn(m_placeholders.at(index - 1)));

            i = j - 1;
            chunkStart = j;
        }

        if (chunkStart < len) {
            result.append(literalFn(m_text.mid(chunkStart)));
        }

        return result;
    }

    QString toPlainText() const {
        return expand([](const QString& chunk) {
                          return chunk;
                      }, [](const Placeholder& ph) {
                          return ph.text;
                      });
    }

    /// 1-based index of the placeholder at \a position; indices are positional.
    static int indexAt(int position) {
        return position + 1;
    }

    /// Violations of the placeholder contract; empty when the text is valid.
    QStringList validate() const;

private:
    QString m_text;
    QList<Placeholder> m_placeholders;
};

inline QStringList LC_CompoundString::validate() const {
    QStringList errors;
    const QList<int> indices = lcDocsTokens(m_text, &errors);
    QList<int> expected;
    for (int i = 0; i < static_cast<int>(indices.size()); ++i) {
        expected.append(i + 1);
    }
    if (indices != expected) {
        errors.append(QStringLiteral("placeholder tokens are not a contiguous 1..n sequence without a gap " "or a duplicate"));
    }
    if (m_placeholders.isEmpty()) {
        if (!indices.isEmpty()) {
            errors.append(QStringLiteral("text uses placeholders but declares none"));
        }
        return errors;
    }
    if (m_text.isEmpty()) {
        errors.append(QStringLiteral("text is empty"));
    }
    if (m_placeholders.size() != indices.size()) {
        errors.append(QStringLiteral("%1 placeholders declared for %2 tokens").arg(m_placeholders.size()).arg(indices.size()));
    }
    for (int i = 0; i < static_cast<int>(m_placeholders.size()); ++i) {
        const Placeholder& placeholder = m_placeholders.at(i);
        if (placeholder.text.isEmpty() && !placeholder.isLink()) {
            errors.append(QStringLiteral("placeholder %1 has no text").arg(i + 1));
        }
        /*
         * A link is only usable when it names its target, and a target without a
         * link kind is always a typo: the term would silently render as plain
         * styled text and the reader would never get the cross-reference.
         */
        switch (placeholder.linkKind) {
            case LC_StringLinkKind::None:
                if (placeholder.hasLinkTarget()) {
                    errors.append(QStringLiteral("placeholder %1 carries a link target but no link kind").arg(i + 1));
                }
                break;
            case LC_StringLinkKind::Anchor:
                if (placeholder.targetAnchor.isEmpty()) {
                    errors.append(QStringLiteral("placeholder %1 is an anchor link without a target anchor").arg(i + 1));
                }
                break;
            case LC_StringLinkKind::Action:
            case LC_StringLinkKind::Group:
            case LC_StringLinkKind::Page:
                if (placeholder.targetId.isEmpty()) {
                    errors.append(QStringLiteral("placeholder %1 is a link without a target id").arg(i + 1));
                }
                break;
        }
    }
    return errors;
}

/*
 * List of documentation texts. Deriving from QList keeps the two shapes existing
 * call sites rely on -- a single tr("...") becomes a one-entry list,
 * {tr("..."), tr("...")} a two-entry list -- while every entry can still be a
 * full message object: {Msg{tr("Hold %1."), {{Msg::Key, tr("Shift")}}}}.
 */
class LC_CompoundStringsList : public QList<LC_CompoundString> {
public:
    LC_CompoundStringsList() = default;

    LC_CompoundStringsList(std::initializer_list<LC_CompoundString> texts)
        : QList<LC_CompoundString>(texts) {}

    LC_CompoundStringsList(const LC_CompoundString& text) {
        append(text);
    }

    LC_CompoundStringsList(const QString& text) {
        append(LC_CompoundString(text));
    }

    LC_CompoundStringsList(const char* text) {
        append(LC_CompoundString(text));
    }
};

/*
 * One entry of a "howToUse"-style list: `name` is the short label the page shows
 * as the step heading, `description` the prose below it.
 */
struct LC_NamedDescription {
    QString name;
    LC_CompoundString description;
};


#endif
