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

#include <QSet>

#include "lc_action_descriptor_md_parser.h"

#include <QFile>

#include "lc_action_descriptor.h"
#include "lc_md_parser_utils.h"
#include "md4c.h"
#include "rs_debug.h"

#ifndef MD4C_USE_UTF8
#error "MD4C_USE_UTF8 must be defined when compiling lc_action_descriptor_md_parser.cpp"
#endif

namespace {

    enum class SectionKind {
        None,
        About,
        HowToUse,
        Statuses,
        Commands,
        Options,
        Results,
        Tips,
    };

    enum class FieldKind {
        None,
        AboutGoal,
        AboutUsedFor,
        AboutResults,
        StatusProgramWaitsFor,
        StatusWhatYouSee,
        StatusWhatYouCanDo,
        ResultsDescription,
        ResultsFeedback,
    };

    struct StatusDraft {
        bool m_active = false;
        QString m_name;
        QSet<FieldKind> m_seenFields;
        bool m_canUsesList = false;
        bool m_canUsesParagraphs = false;
        LC_MdTextAccumulator m_statusDescription;
        LC_MdTextAccumulator m_programWaitsFor;
        LC_MdTextAccumulator m_whatYouSee;
        LC_CompoundStringsList m_whatYouCanDo;
    };

    struct CommandDraft {
        bool m_active = false;
        bool m_seenList = false;
        QString m_command;
        QString m_state;
        QList<LC_CompoundString> m_items;
    };

    struct OptionDraft {
        bool m_active = false;
        QString m_label;
        LC_ActionDescriptorOptionType m_type = LC_ActionDescriptorOptionType::Text;
        QStringList m_choices;
        LC_MdTextAccumulator m_description;
    };

    bool mapOptionType(const QString& rawType, LC_ActionDescriptorOptionType& outType) {
    const QString key = rawType.trimmed().toLower();
    if (key == QStringLiteral("text") || key == QStringLiteral("input")) {
        outType = LC_ActionDescriptorOptionType::Text;
        return true;
    }
    if (key == QStringLiteral("boolean") || key == QStringLiteral("check")) {
        outType = LC_ActionDescriptorOptionType::Boolean;
        return true;
    }
    if (key == QStringLiteral("integer")) {
        outType = LC_ActionDescriptorOptionType::Integer;
        return true;
    }
    if (key == QStringLiteral("double")) {
        outType = LC_ActionDescriptorOptionType::Double;
        return true;
    }
    if (key == QStringLiteral("choice")) {
        outType = LC_ActionDescriptorOptionType::Choice;
        return true;
    }
    if (key == QStringLiteral("point")) {
        outType = LC_ActionDescriptorOptionType::Point;
        return true;
    }
    if (key == QStringLiteral("button")) {
        outType = LC_ActionDescriptorOptionType::Button;
        return true;
    }
    return false;
}

bool mapSectionTag(const QString& tag, SectionKind& outSection) {
    if (tag == QStringLiteral("#about")) {
        outSection = SectionKind::About;
        return true;
    }
    if (tag == QStringLiteral("#howToUse")) {
        outSection = SectionKind::HowToUse;
        return true;
    }
    if (tag == QStringLiteral("#statuses")) {
        outSection = SectionKind::Statuses;
        return true;
    }
    if (tag == QStringLiteral("#commands")) {
        outSection = SectionKind::Commands;
        return true;
    }
    if (tag == QStringLiteral("#options")) {
        outSection = SectionKind::Options;
        return true;
    }
    if (tag == QStringLiteral("#results")) {
        outSection = SectionKind::Results;
        return true;
    }
    if (tag == QStringLiteral("#tips")) {
        outSection = SectionKind::Tips;
        return true;
    }
    return false;
}

bool mapFieldTag(const QString& tag, SectionKind currentSection, FieldKind& outField) {
    if (tag == QStringLiteral("##goal")) {
        outField = FieldKind::AboutGoal;
        return currentSection == SectionKind::About;
    }
    if (tag == QStringLiteral("##usedFor")) {
        outField = FieldKind::AboutUsedFor;
        return currentSection == SectionKind::About;
    }
    if (tag == QStringLiteral("##results")) {
        outField = FieldKind::AboutResults;
        return currentSection == SectionKind::About;
    }
    if (tag == QStringLiteral("##waits") || tag == QStringLiteral("##programWaitsFor")) {
        outField = FieldKind::StatusProgramWaitsFor;
        return currentSection == SectionKind::Statuses;
    }
    if (tag == QStringLiteral("##see") || tag == QStringLiteral("##whatYouSee")) {
        outField = FieldKind::StatusWhatYouSee;
        return currentSection == SectionKind::Statuses;
    }
    if (tag == QStringLiteral("##can") || tag == QStringLiteral("##whatYouCanDo")) {
        outField = FieldKind::StatusWhatYouCanDo;
        return currentSection == SectionKind::Statuses;
    }
    if (tag == QStringLiteral("##description")) {
        outField = FieldKind::ResultsDescription;
        return currentSection == SectionKind::Results;
    }
    if (tag == QStringLiteral("##feedback")) {
        outField = FieldKind::ResultsFeedback;
        return currentSection == SectionKind::Results;
    }
    return false;
}

bool isKnownFieldTagName(const QString& tag) {
    return tag == QStringLiteral("##goal")
        || tag == QStringLiteral("##usedFor")
        || tag == QStringLiteral("##results")
        || tag == QStringLiteral("##waits")
        || tag == QStringLiteral("##programWaitsFor")
        || tag == QStringLiteral("##see")
        || tag == QStringLiteral("##whatYouSee")
        || tag == QStringLiteral("##can")
        || tag == QStringLiteral("##whatYouCanDo")
        || tag == QStringLiteral("##description")
        || tag == QStringLiteral("##feedback");
}

struct ParserState {
    LC_ActionDescriptorHelp m_help;
    QStringList m_errors;

    SectionKind m_section = SectionKind::None;
    FieldKind m_field = FieldKind::None;
    QSet<SectionKind> m_seenSections;

    // #about accumulation (long fields or short 3-item list)
    bool m_aboutUsesList = false;
    bool m_aboutUsesFields = false;
    QSet<FieldKind> m_seenAboutFields;
    QList<LC_CompoundString> m_aboutListItems;
    LC_MdTextAccumulator m_aboutGoal;
    LC_MdTextAccumulator m_aboutUsedFor;
    LC_MdTextAccumulator m_aboutResults;

    // #results accumulation (long fields or short 1-2 item list)
    bool m_resultsUsesList = false;
    bool m_resultsUsesFields = false;
    QSet<FieldKind> m_seenResultsFields;
    QList<LC_CompoundString> m_resultsListItems;
    LC_MdTextAccumulator m_resultsDescription;
    LC_MdTextAccumulator m_resultsFeedback;

    // Active ### entries in #statuses, #commands, #options
    StatusDraft m_statusDraft;
    CommandDraft m_commandDraft;
    OptionDraft m_optionDraft;

    // Block nesting state
    int m_listDepth = 0;
    int m_headingLevel = 0;
    bool m_inParagraph = false;
    int m_codeSpanDepth = 0;
    int m_imageSpanDepth = 0;
    int m_unsupportedBlockDepth = 0;

    LC_MdTextAccumulator m_blockAccumulator;
    LC_MdTextAccumulator m_liAccumulator;
    LC_MdTextAccumulator m_headingAccumulator;
    LC_MdActiveLink m_link;
    LC_MdLeadingBoldState m_howToItem;

    void addError(const QString& message) {
        m_errors.append(message);
    }

    bool dispatchMarkerIfTag(const QString& trimmed) {
        if (trimmed.startsWith(QStringLiteral("##")) && !trimmed.startsWith(QStringLiteral("###"))) {
            handleFieldMarker(trimmed);
            return true;
        }
        if (trimmed.startsWith(QLatin1Char('#')) && !trimmed.startsWith(QStringLiteral("##"))) {
            handleSectionMarker(trimmed);
            return true;
        }
        return false;
    }

    bool tryConsumeLeadingMarkerBreak() {
        if (!m_inParagraph || m_listDepth > 0 || m_headingLevel > 0) {
            return false;
        }
        if (m_codeSpanDepth > 0 || m_imageSpanDepth > 0 || m_link.m_active) {
            return false;
        }
        if (!m_blockAccumulator.segments().isEmpty()) {
            return false;
        }
        const QString trimmed = m_blockAccumulator.pendingText().trimmed();
        if (!dispatchMarkerIfTag(trimmed)) {
            return false;
        }
        m_blockAccumulator.clear();
        return true;
    }

    LC_MdTextAccumulator* currentAccumulator() {
        if (m_headingLevel > 0) {
            return &m_headingAccumulator;
        }
        if (m_listDepth > 0) {
            return &m_liAccumulator;
        }
        if (m_inParagraph) {
            return &m_blockAccumulator;
        }
        return nullptr;
    }

    LC_MdTextAccumulator* targetFieldAccumulator() {
        switch (m_field) {
            case FieldKind::AboutGoal:
                return &m_aboutGoal;
            case FieldKind::AboutUsedFor:
                return &m_aboutUsedFor;
            case FieldKind::AboutResults:
                return &m_aboutResults;
            case FieldKind::StatusProgramWaitsFor:
                return &m_statusDraft.m_programWaitsFor;
            case FieldKind::StatusWhatYouSee:
                return &m_statusDraft.m_whatYouSee;
            case FieldKind::ResultsDescription:
                return &m_resultsDescription;
            case FieldKind::ResultsFeedback:
                return &m_resultsFeedback;
            case FieldKind::None:
            case FieldKind::StatusWhatYouCanDo:
                break;
        }
        return nullptr;
    }


    void flushActiveStatus() {
        if (!m_statusDraft.m_active) {
            return;
        }
        const QString& statusName = m_statusDraft.m_name;
        if (m_statusDraft.m_statusDescription.isEmpty()) {
            addError(QStringLiteral("Status '%1' is missing description prose directly under '### %1'").arg(statusName));
        }
        if (!m_statusDraft.m_seenFields.contains(FieldKind::StatusProgramWaitsFor)) {
            addError(QStringLiteral("Status '%1' is missing required '##waits'").arg(statusName));
        }
        if (!m_statusDraft.m_seenFields.contains(FieldKind::StatusWhatYouSee)) {
            addError(QStringLiteral("Status '%1' is missing required '##see'").arg(statusName));
        }
        if (!m_statusDraft.m_seenFields.contains(FieldKind::StatusWhatYouCanDo)) {
            addError(QStringLiteral("Status '%1' is missing required '##can'").arg(statusName));
        }
        else if (m_statusDraft.m_whatYouCanDo.isEmpty()) {
            addError(QStringLiteral("Status '%1' has no items under '##can'").arg(statusName));
        }

        LC_ActionDescriptorStatus status;
        status.status = statusName;
        status.statusDescription = m_statusDraft.m_statusDescription.buildCompoundString(m_errors);
        status.programWaitsFor = m_statusDraft.m_programWaitsFor.buildCompoundString(m_errors);
        status.whatYouSee = m_statusDraft.m_whatYouSee.buildCompoundString(m_errors);
        status.whatYouCanDo = m_statusDraft.m_whatYouCanDo;
        m_help.status(status);

        m_statusDraft = StatusDraft{};
    }

    void flushActiveCommand() {
        if (!m_commandDraft.m_active) {
            return;
        }
        if (m_commandDraft.m_items.size() != 2) {
            addError(QStringLiteral("Command '%1' must have exactly 2 bullet items (availableWhen, description); found %2")
                         .arg(m_commandDraft.m_command)
                         .arg(m_commandDraft.m_items.size()));
        }

        LC_ActionDescriptorCommand cmd;
        cmd.command = m_commandDraft.m_command;
        cmd.state = m_commandDraft.m_state;
        if (m_commandDraft.m_items.size() >= 1) {
            cmd.availableWhen = m_commandDraft.m_items.at(0);
        }
        if (m_commandDraft.m_items.size() >= 2) {
            cmd.description = m_commandDraft.m_items.at(1);
        }
        m_help.command(cmd);

        m_commandDraft = CommandDraft{};
    }

    void flushActiveOption() {
        if (!m_optionDraft.m_active) {
            return;
        }
        if (m_optionDraft.m_description.isEmpty()) {
            addError(QStringLiteral("Option '%1' is missing a description").arg(m_optionDraft.m_label));
        }
        const LC_CompoundString desc = m_optionDraft.m_description.buildCompoundString(m_errors);
        if (m_optionDraft.m_type == LC_ActionDescriptorOptionType::Choice) {
            m_help.option(LC_ActionDescriptorOption{
                m_optionDraft.m_label, m_optionDraft.m_type, m_optionDraft.m_choices, desc});
        }
        else {
            m_help.option(LC_ActionDescriptorOption{
                m_optionDraft.m_label, m_optionDraft.m_type, desc});
        }
        m_optionDraft = OptionDraft{};
    }

    void flushAboutSection() {
        LC_ActionDescriptorAbout about;
        if (m_aboutUsesList) {
            if (m_aboutListItems.size() != 3) {
                addError(QStringLiteral("#about short format requires exactly 3 bullet items (goal, usedFor, results); found %1")
                             .arg(m_aboutListItems.size()));
            }
            if (m_aboutListItems.size() >= 1) {
                about.goal = m_aboutListItems.at(0);
            }
            if (m_aboutListItems.size() >= 2) {
                about.usedFor = m_aboutListItems.at(1);
            }
            if (m_aboutListItems.size() >= 3) {
                about.results = m_aboutListItems.at(2);
            }
        }
        else {
            if (!m_seenAboutFields.contains(FieldKind::AboutGoal)) {
                addError(QStringLiteral("#about is missing required '##goal'"));
            }
            if (!m_seenAboutFields.contains(FieldKind::AboutUsedFor)) {
                addError(QStringLiteral("#about is missing required '##usedFor'"));
            }
            if (!m_seenAboutFields.contains(FieldKind::AboutResults)) {
                addError(QStringLiteral("#about is missing required '##results'"));
            }
            about.goal = m_aboutGoal.buildCompoundString(m_errors);
            about.usedFor = m_aboutUsedFor.buildCompoundString(m_errors);
            about.results = m_aboutResults.buildCompoundString(m_errors);
        }
        m_help.about(about);
    }

    void flushResultsSection() {
        LC_ActionDescriptorResults results;
        if (m_resultsUsesList) {
            if (m_resultsListItems.isEmpty() || m_resultsListItems.size() > 2) {
                addError(QStringLiteral("#results short format requires 1 or 2 bullet items (description, optional feedback); found %1")
                             .arg(m_resultsListItems.size()));
            }
            if (m_resultsListItems.size() >= 1) {
                results.description = m_resultsListItems.at(0);
            }
            if (m_resultsListItems.size() >= 2) {
                results.feedback = m_resultsListItems.at(1);
            }
        }
        else {
            if (!m_seenResultsFields.contains(FieldKind::ResultsDescription)) {
                addError(QStringLiteral("#results is missing required '##description'"));
            }
            results.description = m_resultsDescription.buildCompoundString(m_errors);
            if (m_seenResultsFields.contains(FieldKind::ResultsFeedback)) {
                results.feedback = m_resultsFeedback.buildCompoundString(m_errors);
            }
        }
        m_help.results(results);
    }

    void flushCurrentSection() {
        switch (m_section) {
            case SectionKind::About:
                flushAboutSection();
                break;
            case SectionKind::HowToUse:
                if (m_help.getHowToUse().isEmpty()) {
                    addError(QStringLiteral("#howToUse section has no items"));
                }
                break;
            case SectionKind::Statuses:
                flushActiveStatus();
                if (m_help.getStatuses().isEmpty()) {
                    addError(QStringLiteral("#statuses section has no '### Status' entries"));
                }
                break;
            case SectionKind::Commands:
                flushActiveCommand();
                if (m_help.getCommands().isEmpty()) {
                    addError(QStringLiteral("#commands section has no '### command {state}' entries"));
                }
                break;
            case SectionKind::Options:
                flushActiveOption();
                if (m_help.getOptions().isEmpty()) {
                    addError(QStringLiteral("#options section has no '### Option {type}' entries"));
                }
                break;
            case SectionKind::Results:
                flushResultsSection();
                break;
            case SectionKind::Tips:
                if (m_help.getTips().isEmpty()) {
                    addError(QStringLiteral("#tips section has no items"));
                }
                break;
            case SectionKind::None:
                break;
        }
    }

    void handleSectionMarker(const QString& tag) {
        if (tag.contains(QLatin1Char(' ')) || tag.contains(QLatin1Char('\t'))) {
            addError(QStringLiteral("Invalid section marker '%1': whitespace is not allowed").arg(tag));
            return;
        }
        SectionKind nextSection = SectionKind::None;
        if (!mapSectionTag(tag, nextSection)) {
            addError(QStringLiteral("Unknown section marker '%1'").arg(tag));
            return;
        }
        if (m_seenSections.contains(nextSection)) {
            addError(QStringLiteral("Duplicate section '%1'").arg(tag));
            return;
        }
        flushCurrentSection();
        m_seenSections.insert(nextSection);
        m_section = nextSection;
        m_field = FieldKind::None;
    }

    void handleFieldMarker(const QString& tag) {
        if (tag.contains(QLatin1Char(' ')) || tag.contains(QLatin1Char('\t'))) {
            addError(QStringLiteral("Invalid field marker '%1': whitespace is not allowed").arg(tag));
            return;
        }
        if (m_section == SectionKind::Statuses && !m_statusDraft.m_active) {
            addError(QStringLiteral("Field marker '%1' appears in #statuses before any '### Status' heading").arg(tag));
            return;
        }
        if (m_section == SectionKind::About && m_aboutUsesList) {
            addError(QStringLiteral("Cannot mix '##...' field markers with bullet list in #about"));
            return;
        }
        if (m_section == SectionKind::Results && m_resultsUsesList) {
            addError(QStringLiteral("Cannot mix '##...' field markers with bullet list in #results"));
            return;
        }

        FieldKind nextField = FieldKind::None;
        if (!mapFieldTag(tag, m_section, nextField)) {
            if (isKnownFieldTagName(tag)) {
                addError(QStringLiteral("Field marker '%1' is not valid in the current section").arg(tag));
            }
            else {
                addError(QStringLiteral("Unknown field marker '%1'").arg(tag));
            }
            return;
        }

        if (m_section == SectionKind::About) {
            m_aboutUsesFields = true;
            if (m_seenAboutFields.contains(nextField)) {
                addError(QStringLiteral("Duplicate field '%1' in #about").arg(tag));
            }
            m_seenAboutFields.insert(nextField);
        }
        else if (m_section == SectionKind::Statuses) {
            if (m_statusDraft.m_seenFields.contains(nextField)) {
                addError(QStringLiteral("Duplicate field '%1' in status '%2'").arg(tag, m_statusDraft.m_name));
            }
            m_statusDraft.m_seenFields.insert(nextField);
        }
        else if (m_section == SectionKind::Results) {
            m_resultsUsesFields = true;
            if (m_seenResultsFields.contains(nextField)) {
                addError(QStringLiteral("Duplicate field '%1' in #results").arg(tag));
            }
            m_seenResultsFields.insert(nextField);
        }
        m_field = nextField;
    }

    void handleCommandHeading(const LC_MdTextAccumulator& heading) {
        if (heading.hasPlaceholders()) {
            addError(QStringLiteral("Command heading '%1' must not contain placeholders or links").arg(heading.plainText()));
        }
        const QString text = heading.plainText().trimmed();
        const qsizetype openBrace = text.lastIndexOf(QLatin1Char('{'));
        if (openBrace < 0 || !text.endsWith(QLatin1Char('}'))) {
            addError(QStringLiteral("Command heading '%1' must end with '{State}'").arg(text));
            return;
        }
        const QString keyword = text.left(openBrace).trimmed();
        const QString state = text.mid(openBrace + 1, text.size() - openBrace - 2).trimmed();
        if (keyword.isEmpty()) {
            addError(QStringLiteral("Command heading '%1' has an empty command keyword").arg(text));
            return;
        }
        if (state.isEmpty()) {
            addError(QStringLiteral("Command '%1' has an empty '{State}'").arg(keyword));
            return;
        }

        m_commandDraft = CommandDraft{};
        m_commandDraft.m_active = true;
        m_commandDraft.m_command = keyword;
        m_commandDraft.m_state = state;
    }

    void handleOptionHeading(const LC_MdTextAccumulator& heading) {
        if (heading.hasPlaceholders()) {
            addError(QStringLiteral("Option heading '%1' must not contain placeholders or links").arg(heading.plainText()));
        }
        const QString text = heading.plainText().trimmed();
        const qsizetype openBrace = text.lastIndexOf(QLatin1Char('{'));
        if (openBrace < 0 || !text.endsWith(QLatin1Char('}'))) {
            addError(QStringLiteral("Option heading '%1' must end with '{type}' or '{choice | ...}'").arg(text));
            return;
        }
        const QString label = text.left(openBrace).trimmed();
        const QString spec = text.mid(openBrace + 1, text.size() - openBrace - 2).trimmed();
        if (label.isEmpty()) {
            addError(QStringLiteral("Option heading '%1' has an empty label").arg(text));
            return;
        }
        if (spec.isEmpty()) {
            addError(QStringLiteral("Option '%1' has an empty '{...}' type specification").arg(label));
            return;
        }

        const QStringList parts = spec.split(QLatin1Char('|'));
        LC_ActionDescriptorOptionType optType = LC_ActionDescriptorOptionType::Text;
        if (!mapOptionType(parts.at(0), optType)) {
            addError(QStringLiteral("Unknown option type '%1' in option '%2'").arg(parts.at(0).trimmed(), label));
            return;
        }

        QStringList choices;
        if (optType == LC_ActionDescriptorOptionType::Choice) {
            if (parts.size() < 2) {
                addError(QStringLiteral("Choice option '%1' must list choices as '{choice | A | B | ...}'").arg(label));
                return;
            }
            for (qsizetype i = 1; i < parts.size(); ++i) {
                const QString item = parts.at(i).trimmed();
                if (item.isEmpty()) {
                    addError(QStringLiteral("Choice option '%1' contains an empty choice item").arg(label));
                    continue;
                }
                choices.append(item);
            }
        }
        else if (parts.size() > 1) {
            addError(QStringLiteral("Extra '|' items in '{%1}' are only valid for 'choice' options (option '%2')").arg(spec, label));
            return;
        }

        m_optionDraft = OptionDraft{};
        m_optionDraft.m_active = true;
        m_optionDraft.m_label = label;
        m_optionDraft.m_type = optType;
        m_optionDraft.m_choices = std::move(choices);
    }

    void handleTopLevelParagraph(const LC_MdTextAccumulator& para) {
        if (!para.hasPlaceholders()) {
            const QString trimmed = para.plainText().trimmed();
            if (dispatchMarkerIfTag(trimmed)) {
                return;
            }
        }

        if (m_section == SectionKind::None) {
            addError(QStringLiteral("Prose '%1' appears before any '#section' marker").arg(para.plainText().trimmed()));
            return;
        }
        if (m_section == SectionKind::HowToUse) {
            addError(QStringLiteral("#howToUse only allows '- **Step:** ...' bullet items"));
            return;
        }
        if (m_section == SectionKind::Commands) {
            addError(QStringLiteral("#commands only allows '### command {state}' headings followed by 2 bullet items"));
            return;
        }
        if (m_section == SectionKind::Tips) {
            m_help.tip(para.buildCompoundString(m_errors));
            return;
        }
        if (m_section == SectionKind::Options) {
            if (!m_optionDraft.m_active) {
                addError(QStringLiteral("Prose in #options appears before any '### Option {type}' heading"));
                return;
            }
            m_optionDraft.m_description.mergeWithSeparator(para, QStringLiteral("\n\n"));
            return;
        }
        if (m_section == SectionKind::Statuses) {
            if (!m_statusDraft.m_active) {
                addError(QStringLiteral("Prose in #statuses appears before any '### Status' heading"));
                return;
            }
            if (m_field == FieldKind::None) {
                m_statusDraft.m_statusDescription.mergeWithSeparator(para, QStringLiteral("\n\n"));
                return;
            }
            if (m_field == FieldKind::StatusWhatYouCanDo) {
                if (m_statusDraft.m_canUsesList) {
                    addError(QStringLiteral("Cannot mix bullet list and plain paragraphs in '##can' for status '%1'").arg(m_statusDraft.m_name));
                    return;
                }
                m_statusDraft.m_canUsesParagraphs = true;
                m_statusDraft.m_whatYouCanDo.append(para.buildCompoundString(m_errors));
                return;
            }
        }

        LC_MdTextAccumulator* target = targetFieldAccumulator();
        if (target == nullptr) {
            addError(QStringLiteral("Prose appears without a preceding '##field' marker"));
            return;
        }
        target->mergeWithSeparator(para, QStringLiteral("\n\n"));
    }

    void finalizeDocument() {
        flushCurrentSection();
        if (!m_seenSections.contains(SectionKind::About)) {
            addError(QStringLiteral("Missing required '#about' section"));
        }
        if (!m_seenSections.contains(SectionKind::Results)) {
            addError(QStringLiteral("Missing required '#results' section"));
        }
    }

    bool canStartBulletList() {
        if (m_section == SectionKind::About) {
            if (m_aboutUsesFields) {
                addError(QStringLiteral("Cannot mix '##...' field markers with bullet list in #about"));
                return false;
            }
            if (m_aboutUsesList) {
                addError(QStringLiteral("#about short format allows only one bullet list"));
                return false;
            }
            m_aboutUsesList = true;
            return true;
        }
        if (m_section == SectionKind::HowToUse || m_section == SectionKind::Tips) {
            return true;
        }
        if (m_section == SectionKind::Statuses && m_field == FieldKind::StatusWhatYouCanDo) {
            if (m_statusDraft.m_canUsesParagraphs) {
                addError(QStringLiteral("Cannot mix plain paragraphs and bullet list in '##can' for status '%1'").arg(m_statusDraft.m_name));
                return false;
            }
            m_statusDraft.m_canUsesList = true;
            return true;
        }
        if (m_section == SectionKind::Commands) {
            if (!m_commandDraft.m_active) {
                addError(QStringLiteral("Bullet list in #commands appears before any '### command {state}' heading"));
                return false;
            }
            if (m_commandDraft.m_seenList) {
                addError(QStringLiteral("Command '%1' allows only a single bullet list of 2 items").arg(m_commandDraft.m_command));
                return false;
            }
            m_commandDraft.m_seenList = true;
            return true;
        }
        if (m_section == SectionKind::Results) {
            if (m_resultsUsesFields) {
                addError(QStringLiteral("Cannot mix '##...' field markers with bullet list in #results"));
                return false;
            }
            if (m_resultsUsesList) {
                addError(QStringLiteral("#results short format allows only one bullet list"));
                return false;
            }
            m_resultsUsesList = true;
            return true;
        }

        addError(QStringLiteral("Bullet list is not allowed in the current section/field"));
        return false;
    }

    int onEnterBlock(MD_BLOCKTYPE type, void* detail) {
        if (m_unsupportedBlockDepth > 0) {
            ++m_unsupportedBlockDepth;
            return 0;
        }

        switch (type) {
            case MD_BLOCK_DOC:
                return 0;

            case MD_BLOCK_P: {
                if (m_listDepth > 0) {
                    if (!m_liAccumulator.isEmpty()) {
                        m_liAccumulator.appendLiteralRaw(QStringLiteral("\n\n"));
                    }
                    return 0;
                }
                m_inParagraph = true;
                m_blockAccumulator.clear();
                return 0;
            }

            case MD_BLOCK_H: {
                const auto* hDetail = static_cast<const MD_BLOCK_H_DETAIL*>(detail);
                if (hDetail == nullptr) {
                    return -1;
                }
                m_headingLevel = static_cast<int>(hDetail->level);
                m_headingAccumulator.clear();
                return 0;
            }

            case MD_BLOCK_UL: {
                if (m_listDepth > 0) {
                    addError(QStringLiteral("Nested lists are not supported"));
                    ++m_unsupportedBlockDepth;
                    return 0;
                }
                if (!canStartBulletList()) {
                    ++m_unsupportedBlockDepth;
                    return 0;
                }
                ++m_listDepth;
                return 0;
            }

            case MD_BLOCK_LI: {
                m_liAccumulator.clear();
                if (m_section == SectionKind::HowToUse) {
                    m_howToItem.reset(LC_MdLeadingBoldState::Mode::StepSeparator);
                }
                else {
                    m_howToItem.disable();
                }
                return 0;
            }

            case MD_BLOCK_TABLE:
            case MD_BLOCK_THEAD:
            case MD_BLOCK_TBODY:
            case MD_BLOCK_TR:
            case MD_BLOCK_TH:
            case MD_BLOCK_TD:
                if (type == MD_BLOCK_TABLE) {
                    addError(QStringLiteral("Tables are not supported in action documentation"));
                }
                ++m_unsupportedBlockDepth;
                return 0;

            case MD_BLOCK_OL:
                addError(QStringLiteral("Ordered lists are not supported; use '-' bullet lists"));
                ++m_unsupportedBlockDepth;
                return 0;

            case MD_BLOCK_QUOTE:
                addError(QStringLiteral("Blockquotes are not supported in action documentation"));
                ++m_unsupportedBlockDepth;
                return 0;

            case MD_BLOCK_CODE:
                addError(QStringLiteral("Fenced/indented code blocks are not supported in action documentation"));
                ++m_unsupportedBlockDepth;
                return 0;

            case MD_BLOCK_HR:
                addError(QStringLiteral("Horizontal rules are not supported in action documentation"));
                return 0;

            case MD_BLOCK_HTML:
                addError(QStringLiteral("Raw HTML blocks are not supported in action documentation"));
                ++m_unsupportedBlockDepth;
                return 0;
        }
        return 0;
    }

    int onLeaveBlock(MD_BLOCKTYPE type, [[maybe_unused]] void* detail) {
        if (m_unsupportedBlockDepth > 0) {
            --m_unsupportedBlockDepth;
            return 0;
        }

        switch (type) {
            case MD_BLOCK_DOC:
                finalizeDocument();
                return 0;

            case MD_BLOCK_P: {
                if (m_listDepth > 0) {
                    m_liAccumulator.flushPendingText(m_errors);
                    return 0;
                }
                m_blockAccumulator.flushPendingText(m_errors);
                m_inParagraph = false;
                handleTopLevelParagraph(m_blockAccumulator);
                m_blockAccumulator.clear();
                return 0;
            }

            case MD_BLOCK_H: {
                m_headingAccumulator.flushPendingText(m_errors);
                const int level = m_headingLevel;
                m_headingLevel = 0;

                if (level != 3) {
                    addError(QStringLiteral("Unexpected heading level %1 ('%2'): section tags '#section' and field tags '##field' must not have a space after '#'").arg(level).arg(m_headingAccumulator.plainText()));
                    m_headingAccumulator.clear();
                    return 0;
                }

                if (m_section == SectionKind::Statuses) {
                    flushActiveStatus();
                    if (m_headingAccumulator.hasPlaceholders()) {
                        addError(QStringLiteral("Status heading '%1' must not contain placeholders or links").arg(m_headingAccumulator.plainText()));
                    }
                    const QString statusName = m_headingAccumulator.plainText().trimmed();
                    if (statusName.isEmpty()) {
                        addError(QStringLiteral("Status heading '###' cannot be empty"));
                    }
                    else {
                        m_statusDraft.m_active = true;
                        m_statusDraft.m_name = statusName;
                        m_field = FieldKind::None;
                    }
                }
                else if (m_section == SectionKind::Commands) {
                    flushActiveCommand();
                    handleCommandHeading(m_headingAccumulator);
                }
                else if (m_section == SectionKind::Options) {
                    flushActiveOption();
                    handleOptionHeading(m_headingAccumulator);
                }
                else {
                    addError(QStringLiteral("'###' headings are only allowed inside #statuses, #commands, and #options"));
                }

                m_headingAccumulator.clear();
                return 0;
            }

            case MD_BLOCK_UL:
                --m_listDepth;
                return 0;

            case MD_BLOCK_LI: {
                m_liAccumulator.flushPendingText(m_errors);
                if (m_section == SectionKind::About) {
                    m_aboutListItems.append(m_liAccumulator.buildCompoundString(m_errors));
                }
                else if (m_section == SectionKind::HowToUse) {
                    QString stepName = m_howToItem.label().trimmed();
                    if (!m_howToItem.hasPrefix() || stepName.isEmpty()) {
                        const QString msg = QStringLiteral("#howToUse list item is missing leading '**Step Name:**' prefix");
                        LC_ERR << msg;
                        addError(msg);
                        stepName.clear();
                    }
                    m_help.howTo(LC_NamedDescription{stepName, m_liAccumulator.buildCompoundString(m_errors)});
                    m_howToItem.disable();
                }
                else if (m_section == SectionKind::Statuses && m_field == FieldKind::StatusWhatYouCanDo) {
                    m_statusDraft.m_whatYouCanDo.append(m_liAccumulator.buildCompoundString(m_errors));
                }
                else if (m_section == SectionKind::Commands) {
                    m_commandDraft.m_items.append(m_liAccumulator.buildCompoundString(m_errors));
                }
                else if (m_section == SectionKind::Results) {
                    m_resultsListItems.append(m_liAccumulator.buildCompoundString(m_errors));
                }
                else if (m_section == SectionKind::Tips) {
                    m_help.tip(m_liAccumulator.buildCompoundString(m_errors));
                }
                m_liAccumulator.clear();
                return 0;
            }

            default:
                return 0;
        }
    }

int onEnterSpan(MD_SPANTYPE type, void* detail) {
        if (m_unsupportedBlockDepth > 0) {
            return 0;
        }

        if (type == MD_SPAN_STRONG) {
            m_howToItem.onEnterStrong(m_codeSpanDepth, m_link.m_active);
            return 0;
        }

        if (m_howToItem.isCapturing()) {
            m_howToItem.onEnterNonStrongSpan(m_errors, QStringLiteral("Step name in #howToUse must be plain text"));
            return 0;
        }
        m_howToItem.onEnterNonStrongSpan(m_errors, QString());

        if (type == MD_SPAN_CODE) {
            if (LC_MdTextAccumulator* acc = currentAccumulator(); acc != nullptr) {
                acc->flushPendingText(m_errors);
            }
            ++m_codeSpanDepth;
            return 0;
        }

        if (type == MD_SPAN_A) {
            if (m_link.m_active) {
                addError(QStringLiteral("Nested links are not supported"));
                return 0;
            }
            if (LC_MdTextAccumulator* acc = currentAccumulator(); acc != nullptr) {
                acc->flushPendingText(m_errors);
            }
            const auto* aDetail = static_cast<const MD_SPAN_A_DETAIL*>(detail);
            if (!LC_MdParserUtils::beginLinkSpan(aDetail, m_link, m_errors)) {
                return -1;
            }
            return 0;
        }

        return 0;
    }

    int onLeaveSpan(MD_SPANTYPE type, [[maybe_unused]] void* detail) {
        if (m_unsupportedBlockDepth > 0) {
            return 0;
        }

        if (type == MD_SPAN_IMG) {
            if (m_imageSpanDepth > 0) {
                --m_imageSpanDepth;
            }
            return 0;
        }

        if (m_imageSpanDepth > 0) {
            return 0;
        }

        if (type == MD_SPAN_STRONG) {
            m_howToItem.onLeaveStrong();
            return 0;
        }

        if (type == MD_SPAN_CODE) {
            if (m_codeSpanDepth > 0) {
                --m_codeSpanDepth;
            }
            return 0;
        }

        if (type == MD_SPAN_A) {
            if (m_link.m_active) {
                LC_CompoundStringPlaceholder ph;
                if (LC_MdParserUtils::buildLinkPlaceholder(m_link, ph, m_errors)) {
                    if (LC_MdTextAccumulator* acc = currentAccumulator(); acc != nullptr) {
                        acc->appendPlaceholder(ph);
                    }
                }
                m_link.reset();
            }
            return 0;
        }

        return 0;
    }

    int onText(MD_TEXTTYPE type, const MD_CHAR* text, MD_SIZE size) {
        if (m_unsupportedBlockDepth > 0) {
            return 0;
        }

        if ((type == MD_TEXT_SOFTBR || type == MD_TEXT_BR) && tryConsumeLeadingMarkerBreak()) {
            return 0;
        }

        QString chunk = LC_MdParserUtils::mdTextToQString(type, text, size);
        if (chunk.isEmpty()) {
            return 0;
        }

        bool prefixCompleted = false;
        if (m_howToItem.processText(chunk, m_errors,
                                    QStringLiteral("Step name in #howToUse must not contain placeholders"),
                                    prefixCompleted)) {
            return 0;
        }

        if (m_link.m_active) {
            if (chunk.contains(QStringLiteral("[["))) {
                addError(QStringLiteral("Link label must not contain '[[...]]' placeholders"));
            }
            m_link.m_label.append(chunk);
            return 0;
        }

        LC_MdTextAccumulator* acc = currentAccumulator();
        if (acc == nullptr) {
            return 0;
        }

        if (m_codeSpanDepth > 0) {
            LC_MdParserUtils::appendCheckedLiteral(*acc, chunk, m_errors);
        }
        else {
            acc->appendPendingText(chunk);
        }

        return 0;
    }
};

int mdEnterBlock(MD_BLOCKTYPE type, void* detail, void* userdata) {
    auto* state = static_cast<ParserState*>(userdata);
    if (state == nullptr) {
        return -1;
    }
    return state->onEnterBlock(type, detail);
}

int mdLeaveBlock(MD_BLOCKTYPE type, void* detail, void* userdata) {
    auto* state = static_cast<ParserState*>(userdata);
    if (state == nullptr) {
        return -1;
    }
    return state->onLeaveBlock(type, detail);
}

int mdEnterSpan(MD_SPANTYPE type, void* detail, void* userdata) {
    auto* state = static_cast<ParserState*>(userdata);
    if (state == nullptr) {
        return -1;
    }
    return state->onEnterSpan(type, detail);
}

int mdLeaveSpan(MD_SPANTYPE type, void* detail, void* userdata) {
    auto* state = static_cast<ParserState*>(userdata);
    if (state == nullptr) {
        return -1;
    }
    return state->onLeaveSpan(type, detail);
}

int mdText(MD_TEXTTYPE type, const MD_CHAR* text, MD_SIZE size, void* userdata) {
    auto* state = static_cast<ParserState*>(userdata);
    if (state == nullptr) {
        return -1;
    }
    return state->onText(type, text, size);
}



void appendUniqueNonEmptyRelated(const QString& rawItem, QStringList& outRelatedActions, QSet<QString>& seenRelated) {
    const QString item = LC_MdParserUtils::stripMatchingQuotes(rawItem.trimmed()).trimmed();
    if (item.isEmpty() || seenRelated.contains(item)) {
        return;
    }
    seenRelated.insert(item);
    outRelatedActions.append(item);
}

bool extractFrontmatter(const QByteArray& utf8, QString& outId, QStringList& outRelatedActions,
                        QByteArray& outBody, QStringList& errors) {
    outRelatedActions.clear();

    QList<QByteArray> fmLines;
    if (!LC_MdParserUtils::extractFrontmatterLines(utf8, fmLines, outBody, errors)) {
        return false;
    }

    bool seenId = false;
    bool seenRelated = false;
    bool inRelatedBlock = false;
    QSet<QString> seenRelatedItems;

    for (qsizetype i = 0; i < fmLines.size(); ++i) {
        const QString line = QString::fromUtf8(fmLines.at(i)).trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        if (inRelatedBlock && (line.startsWith(QStringLiteral("- ")) || line == QStringLiteral("-"))) {
            const QString rawItem = (line.size() > 1) ? line.mid(1) : QString();
            appendUniqueNonEmptyRelated(rawItem, outRelatedActions, seenRelatedItems);
            continue;
        }

        inRelatedBlock = false;
        const qsizetype colon = line.indexOf(QLatin1Char(':'));
        if (colon < 0) {
            errors.append(QStringLiteral("Invalid YAML frontmatter line %1: '%2'").arg(i + 2).arg(line));
            continue;
        }
        const QString key = line.left(colon).trimmed();
        const QString rawValue = line.mid(colon + 1).trimmed();

        if (key == QStringLiteral("id")) {
            if (seenId) {
                errors.append(QStringLiteral("Duplicate 'id' in YAML frontmatter"));
            }
            seenId = true;
            outId = LC_MdParserUtils::stripMatchingQuotes(rawValue);
        }
        else if (key == QStringLiteral("relatedActions")) {
            if (seenRelated) {
                errors.append(QStringLiteral("Duplicate 'relatedActions' in YAML frontmatter"));
            }
            seenRelated = true;
            if (rawValue.isEmpty()) {
                inRelatedBlock = true;
            }
            else if (rawValue.startsWith(QLatin1Char('[')) && rawValue.endsWith(QLatin1Char(']'))) {
                const QString inner = rawValue.mid(1, rawValue.size() - 2);
                if (!inner.trimmed().isEmpty()) {
                    const QStringList parts = inner.split(QLatin1Char(','));
                    for (const QString& part : parts) {
                        appendUniqueNonEmptyRelated(part, outRelatedActions, seenRelatedItems);
                    }
                }
            }
            else {
                errors.append(QStringLiteral("Invalid 'relatedActions' value in YAML frontmatter: expected a YAML list"));
            }
        }
        else {
            errors.append(QStringLiteral("Unknown YAML frontmatter key '%1'").arg(key));
        }
    }

    if (!seenId || outId.isEmpty()) {
        errors.append(QStringLiteral("YAML frontmatter is missing 'id'"));
        return false;
    }

    return true;
}

} // namespace


bool LC_ActionDescriptorMdParser::parse(const QByteArray& markdownUtf8, LC_ActionDescriptor& descriptor,
                                        QStringList* errors, bool allowPartial) {
    QStringList localErrors;
    QString frontmatterId;
    QStringList relatedActions;
    QByteArray body;

    const bool fmOk = extractFrontmatter(markdownUtf8, frontmatterId, relatedActions, body, localErrors);
    if (fmOk && frontmatterId != descriptor.id()) {
        localErrors.append(QStringLiteral("Frontmatter id '%1' does not match descriptor id '%2'")
                               .arg(frontmatterId, descriptor.id()));
    }

    if (!localErrors.isEmpty()) {
        if (errors != nullptr) {
            errors->append(localErrors);
        }
        return false;
    }

    ParserState state;
    state.m_help.relatedActions(relatedActions);
    MD_PARSER parser{};
    parser.abi_version = 0;
    parser.flags = MD_FLAG_COLLAPSEWHITESPACE | MD_FLAG_NOHTMLBLOCKS | MD_FLAG_NOHTMLSPANS;
    parser.enter_block = &mdEnterBlock;
    parser.leave_block = &mdLeaveBlock;
    parser.enter_span = &mdEnterSpan;
    parser.leave_span = &mdLeaveSpan;
    parser.text = &mdText;

    const int rc = md_parse(body.constData(), static_cast<MD_SIZE>(body.size()), &parser, &state);
    if (rc != 0) {
        state.addError(QStringLiteral("md4c failed while parsing Markdown document"));
    }

    if (errors != nullptr) {
        errors->append(state.m_errors);
    }

    if (!state.m_errors.isEmpty()) {
        if (allowPartial) {
            descriptor.setHelp(state.m_help);
        }
        return false;
    }

    descriptor.setHelp(state.m_help);
    return true;
}

bool LC_ActionDescriptorMdParser::parse(const QString& markdown, LC_ActionDescriptor& descriptor,
                                        QStringList* errors, bool allowPartial) {
    return parse(markdown.toUtf8(), descriptor, errors, allowPartial);
}

bool LC_ActionDescriptorMdParser::parseFile(const QString& filePath, LC_ActionDescriptor& descriptor,
                                            QStringList* errors, bool allowPartial) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errors != nullptr) {
            errors->append(QStringLiteral("Failed to open '%1': %2").arg(filePath, file.errorString()));
        }
        return false;
    }
    return parse(file.readAll(), descriptor, errors, allowPartial);
}
