/*
 * ********************************************************************************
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
 * ********************************************************************************
 */

#ifndef LC_ACTION_APPLICATION_HELP_DESCRIPTOR_H
#define LC_ACTION_APPLICATION_HELP_DESCRIPTOR_H

#include <qcoreapplication.h>
#include <QDesktopServices>
#include <QUrl>

#include "lc_action_descriptor.h"
#include "lc_group_names.h"
#include "lc_releasechecker.h"
#include "lc_help_browser_widget.h"
#include "qc_applicationwindow.h"

namespace ActionApplicationHelpAbout {
    inline constexpr auto NAME = "HelpAbout";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = ":/images/librecad.png";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("About", NAME), ICON, actions::tr("About LibreCAD"));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->showAboutWindow(); });
        return d;
    }
}

namespace ActionApplicationHelpCommands {
    inline constexpr auto NAME = "HelpCommands";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = ":/icons/command_line.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Command-line Commands", NAME), ICON, actions::tr("Generates and open the command-line tools reference guide."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotHelpCommands(); });
        return d;
    }
}

namespace ActionApplicationHelpDonate {
    inline constexpr auto NAME = "HelpDonate";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Donate", NAME), ICON, actions::tr("Opens the donation page to support LibreCAD development."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://librecad.org/donate.html")); });
        return d;
    }
}

namespace ActionApplicationHelpForum {
    inline constexpr auto NAME = "HelpForum";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Forum", NAME), ICON, actions::tr("Opens the LibreCAD community support forum."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://discourse.librecad.org/")); });
        return d;
    }
}

namespace ActionApplicationHelpGitHub {
    inline constexpr auto NAME = "HelpGitHub";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = ":/icons/github.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("GitHub Page", NAME), ICON, actions::tr("Opens the LibreCAD source code repository on GitHub."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://github.com/LibreCAD/LibreCAD")); });
        return d;
    }
}

namespace ActionApplicationHelpHome {
    inline constexpr auto NAME = "HelpHome";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("librecad.org", NAME), ICON, actions::tr("Opens the official LibreCAD homepage."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://librecad.org")); });
        return d;
    }
}

namespace ActionApplicationHelpLicense {
    inline constexpr auto NAME = "HelpLicense";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("License", NAME), ICON, actions::tr("Application's License information"));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->invokeLicenseWindow(); });
        return d;
    }
}

namespace ActionApplicationHelpManual {
    inline constexpr auto NAME = "HelpManual";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = ":/icons/help.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("User's Manual", NAME), ICON, actions::tr("Opens the LibreCAD user manual."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://librecad.readthedocs.io/")); });
        return d;
    }
}

namespace ActionApplicationHelpReleases {
    inline constexpr auto NAME = "HelpReleases";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = ":/icons/feature_request.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Releases Page", NAME), ICON,
              LC_ReleaseChecker::runsFromStorePackage()
                  ? actions::tr("Opens the page of the application in MS Store.")
                  : actions::tr("Opens the GitHub releases page for version updates."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://github.com/LibreCAD/LibreCAD/releases")); });
        return d;
    }
}

namespace ActionApplicationHelpRequestFeature {
    inline constexpr auto NAME = "HelpRequestFeature";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Request Feature", NAME), ICON, actions::tr("Opens GitHub issues to request a new feature."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://github.com/LibreCAD/LibreCAD/issues")); });
        return d;
    }
}

namespace ActionApplicationHelpShortcuts {
    inline constexpr auto NAME = "HelpShortcuts";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = ":/icons/shortcuts_settings.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Keyboard Shortcuts", NAME), ICON, actions::tr("Generates and open the keyboard shortcuts tools reference guide."));
        d->capabilities(ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool) { w->slotHelpShortcuts(); });
        return d;
    }
}

namespace ActionApplicationHelpStyleSheets {
    inline constexpr auto NAME = "HelpStyleSheets";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Style Sheets", NAME), ICON, actions::tr("Opens the custom style sheets documentation."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://librecad.readthedocs.io/en/latest/ref/customize.html#style-sheets")); });
        return d;
    }
}

namespace ActionApplicationHelpSubmitError {
    inline constexpr auto NAME = "HelpSubmitError";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Submit Error", NAME), ICON, actions::tr("Opens GitHub issues to report a bug."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://github.com/LibreCAD/LibreCAD/issues/new")); });
        return d;
    }
}

namespace ActionApplicationHelpWidgets {
    inline constexpr auto NAME = "HelpWidgets";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Widgets", NAME), ICON, actions::tr("Opens the user interface widgets documentation."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://librecad.readthedocs.io/en/latest/ref/menu.html#widgets")); });
        return d;
    }
}

namespace ActionApplicationHelpWiki {
    inline constexpr auto NAME = "HelpWiki";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Wiki", NAME), ICON, actions::tr("Opens the LibreCAD online documentation wiki."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://dokuwiki.librecad.org/")); });
        return d;
    }
}

namespace ActionApplicationHelpZulip {
    inline constexpr auto NAME = "HelpZulip";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = "";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("Zulip Chat", NAME), ICON, actions::tr("Opens the LibreCAD developer chat on Zulip."));
        d->capabilities(ActionAvailableInPrintPreview | ActionNotVisibleInHelp);
        d->standaloneHandler([](bool) { QDesktopServices::openUrl(QUrl("https://librecad.zulipchat.com/")); });
        return d;
    }
}

namespace ActionApplicationUIInspector {
    inline constexpr auto NAME = "UIInspector";
    inline constexpr auto GROUP = LC_GroupNames::HELP;
    inline constexpr auto ICON = ":/icons/ui_whats_this.lci";

    inline LC_ActionDescriptor* build() {
        auto* d = new LC_ApplicationActionDescriptor(GROUP, NAME);
        d->ui(actions::tr("What's this?", NAME), ICON, actions::tr("Inspects UI element and show help for it"));
        d->capabilities(ActionCheckable | ActionToggled | ActionAvailableInPrintPreview);
        d->applicationHandler([](QC_ApplicationWindow* w, bool checked) { w->getHelpBrowserWidget()->setUIInspectorActive(checked); });
        return d;
    }
}


#endif
