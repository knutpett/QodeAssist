// Copyright (C) 2024-2026 Petr Mironychev
// SPDX-License-Identifier: GPL-3.0-or-later
// Additional attribution terms under GPLv3 §7(b) apply — see LICENSE

#include "ProjectSettingsPanel.hpp"

#include <projectexplorer/project.h>
#include <projectexplorer/projectpanelfactory.h>
#include <projectexplorer/useglobalaspect.h>
#include <utils/layoutbuilder.h>

#include <QLabel>
#include <QListWidget>

#include "ProjectSettings.hpp"
#include "SettingsConstants.hpp"
#include "SettingsTr.hpp"
#include "SkillsSettings.hpp"
#include "sources/skills/SkillsLoader.hpp"
#include "sources/skills/SkillsManager.hpp"

using namespace ProjectExplorer;

namespace QodeAssist::Settings {

// Qt Creator 21 removed ProjectExplorer::ProjectSettingsWidget; its "Use global settings"
// check box is now ProjectExplorer::UseGlobalAspect.
static QWidget *createProjectPanel(Project *project)
{
    using namespace Layouting;

    auto widget = new QWidget;
    auto settings = new ProjectSettings(project);
    settings->setParent(widget);

    auto useGlobal = new UseGlobalAspect(Constants::QODE_ASSIST_GENERAL_OPTIONS_ID);
    useGlobal->setParent(widget);
    useGlobal->setValue(settings->useGlobalSettings());
    QObject::connect(useGlobal, &Utils::BaseAspect::changed, settings, [settings, useGlobal] {
        settings->setUseGlobalSettings(useGlobal->value());
    });

    auto generalWidget = new QWidget;
    Column{
        settings->enableQodeAssist,
        Space{8},
        settings->chatHistoryPath,
    }
        .attachTo(generalWidget);

    generalWidget->setEnabled(!settings->useGlobalSettings());
    QObject::connect(useGlobal, &Utils::BaseAspect::changed, generalWidget, [generalWidget, useGlobal] {
        generalWidget->setEnabled(!useGlobal->value());
    });

    auto skillsList = new QListWidget;
    skillsList->setSelectionMode(QAbstractItemView::NoSelection);
    skillsList->setMaximumHeight(160);

    auto refreshSkills = [skillsList, project, settings] {
        skillsList->clear();

        // Project-only roots: the global page shows global skills separately.
        const QStringList roots = Skills::SkillsManager::resolveRoots(
            project->projectDirectory().toFSPathString(),
            {},
            SkillsSettings::splitLines(settings->projectSkillDirs()));

        const QVector<Skills::AgentSkill> skills = Skills::SkillsLoader::scan(roots);
        for (const Skills::AgentSkill &skill : skills) {
            auto *item = new QListWidgetItem(
                QStringLiteral("%1  —  %2").arg(skill.name, skill.description), skillsList);
            item->setToolTip(skill.skillDir);
        }
        if (skills.isEmpty())
            new QListWidgetItem(Tr::tr("No skills discovered."), skillsList);
    };
    refreshSkills();
    QObject::connect(
        &settings->projectSkillDirs, &Utils::BaseAspect::changed, skillsList, refreshSkills);

    Column{
        *useGlobal,
        generalWidget,
        Space{8},
        Group{
            title(Tr::tr("Skills")),
            Column{
                settings->projectSkillDirs,
                new QLabel(Tr::tr("Discovered project skills:")),
                skillsList,
            },
        },
    }
        .attachTo(widget);

    return widget;
}

class ProjectPanelFactory final : public ProjectExplorer::ProjectPanelFactory
{
public:
    ProjectPanelFactory()
    {
        setPriority(1000);
        setDisplayName(Tr::tr("QodeAssist"));
        setCreateWidgetFunction(&createProjectPanel);
    }
};

void setupProjectPanel()
{
    static ProjectPanelFactory theProjectPanelFactory;
}

} // namespace QodeAssist::Settings
