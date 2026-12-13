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
#include "lc_help_pages_provider.h"

#include <QApplication>
#include <QFont>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextFragment>

#include "lc_action_descriptor.h"
#include "lc_category_browser_widget.h"
#include "lc_help_browser_widget.h"
#include "lc_help_browser_widget_options.h"
#include "lc_help_page.h"

void LC_HelpPagesProvider::setBrowser(LC_HelpBrowserWidget* browser) {
    m_browser = browser;
}

LC_HelpBrowserWidget* LC_HelpPagesProvider::browser() const {
    return m_browser;
}

const LC_HelpBrowserWidgetOptions& LC_HelpPagesProvider::currentOptions() const {
    if (m_browser != nullptr) {
        return m_browser->docsOptions();
    }
    static const LC_HelpBrowserWidgetOptions s_fallback;
    return s_fallback;
}

LC_HelpHtmlOptions LC_HelpPagesProvider::currentHtmlOptions() const {
    if (m_browser != nullptr) {
        return m_browser->htmlOptions();
    }
    const LC_HelpBrowserWidgetOptions& opts = currentOptions();
    LC_HelpHtmlOptions htmlOpts;
    htmlOpts.m_mode = LC_HelpRenderMode::InApp;
    htmlOpts.m_compactWidthThreshold = opts.m_compactWidthThreshold;
    htmlOpts.m_bodyFontPt = opts.m_bodyFontPt;
    return htmlOpts;
}

QPalette LC_HelpPagesProvider::currentPalette() const {
    if (m_browser != nullptr && m_browser->textBrowser() != nullptr) {
        return m_browser->textBrowser()->palette();
    }
    return QApplication::palette();
}

void LC_HelpPagesProvider::resolveParentLink(const LC_CategoryPageInterface* page,
                                        QString& outHref,
                                        QString& outTitle,
                                        bool prefixPageScheme) const {
    outHref = QStringLiteral("home");
    outTitle = tr("Home");

    if (page == nullptr || page->parentId().isEmpty()
        || m_browser == nullptr || m_browser->categoryBrowser() == nullptr) {
        return;
    }

    const QString parentId = page->parentId();
    if (const LC_CategoryPageInterface* parentPage = m_browser->categoryBrowser()->pageById(parentId);
        parentPage != nullptr) {
        outHref = prefixPageScheme ? (QStringLiteral("page:") + parentId) : parentId;
        outTitle = parentPage->displayName();
    }
}

void LC_HelpPagesProvider::resolveHtmlExportParent(const QString& parentPageId,
                                              const QString& parentTitle,
                                              QString& outUpHref,
                                              QString& outUpTitle) {
    outUpHref = parentPageId.isEmpty()
                    ? QStringLiteral("home")
                    : (QStringLiteral("page:") + parentPageId);
    outUpTitle = parentTitle.isEmpty() ? tr("Home") : parentTitle;
}

void LC_HelpPagesProvider::addIfNotEmpty(QStringList& target, const LC_CompoundString& value, bool trim) {
    addIfNotEmpty(target, value.toPlainText(), trim);
}
void LC_HelpPagesProvider::addIfNotEmpty(QStringList& target, const QString& value, bool trim) {
    const QString candidate = trim ? value.trimmed() : value;
    if (!candidate.isEmpty()) {
        target.append(candidate);
    }
}

void LC_HelpPagesProvider::applyHighlightFilter(LC_HelpPage* page,
                                           bool fullContent,
                                           std::function<bool(const QTextCursor&)> filter) {
    if (page == nullptr) {
        return;
    }
    if (fullContent) {
        page->setHighlightMatchFilter(nullptr);
        return;
    }
    page->setHighlightMatchFilter(std::move(filter));
}

void LC_HelpPagesProvider::applyTitleOnlyHighlightFilter(LC_HelpPage* page, bool fullContent) {
    applyHighlightFilter(page, fullContent, [](const QTextCursor& match) {
        return isTitleOnlySearchMatch(match);
    });
}

bool LC_HelpPagesProvider::isTitleOnlySearchMatch(const QTextCursor& match) {
    const QTextBlock block = match.block();
    if (!block.isValid()) {
        return false;
    }
    QTextCursor probe(match.document());
    probe.setPosition(qMin(match.selectionStart() + 1, match.selectionEnd()));
    if (probe.charFormat().isAnchor()) {
        return false;
    }
    return block.blockFormat().headingLevel() == 1;
}

bool LC_HelpPagesProvider::checkHeadingOrAnchorMatch(const QTextCursor& match,
                                                int maxIgnoredHeadingLevel,
                                                bool& outResult) {
    const QTextBlock block = match.block();
    if (!block.isValid()) {
        outResult = false;
        return true;
    }

    QTextCursor probe(match.document());
    probe.setPosition(qMin(match.selectionStart() + 1, match.selectionEnd()));
    if (probe.charFormat().isAnchor()) {
        outResult = false;
        return true;
    }

    const int headingLevel = block.blockFormat().headingLevel();
    if (headingLevel == 1) {
        outResult = true;
        return true;
    }
    if (headingLevel >= 2 && headingLevel <= maxIgnoredHeadingLevel) {
        outResult = false;
        return true;
    }
    return false;
}

QString LC_HelpPagesProvider::findEnclosingSectionAnchor(const QTextBlock& block, int maxHeadingLevel) {
    for (QTextBlock prev = block.previous(); prev.isValid(); prev = prev.previous()) {
        const int level = prev.blockFormat().headingLevel();
        if (level >= 2 && level <= maxHeadingLevel) {
            for (QTextBlock::iterator it = prev.begin(); !it.atEnd(); ++it) {
                const QStringList names = it.fragment().charFormat().anchorNames();
                if (!names.isEmpty()) {
                    return names.first();
                }
            }
            return QString();
        }
    }
    return QString();
}

bool LC_HelpPagesProvider::isMatchInFirstBlockFragment(const QTextBlock& block,
                                                  const QTextCursor& match,
                                                  bool requireBold) {
    const QTextBlock::iterator firstIt = block.begin();
    if (firstIt.atEnd()) {
        return false;
    }
    const QTextFragment firstFrag = firstIt.fragment();
    if (!firstFrag.isValid()) {
        return false;
    }
    if (requireBold && firstFrag.charFormat().fontWeight() < QFont::Bold) {
        return false;
    }
    const int fragStart = firstFrag.position();
    const int fragEnd = fragStart + firstFrag.length();
    return match.selectionStart() >= fragStart && match.selectionEnd() <= fragEnd;
}
