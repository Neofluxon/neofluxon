/**
 * File name: NfTopBar.cpp
 * Project: Neofluxon (a photography workflow software)
 *
 * Copyright (C) 2026 Iurie Nistor
 *
 * This file is part of Neofluxon.
 *
 * Neofluxon is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 */

#include "NfTopBar.h"
#include "NfContext.h"
#include "NfDesktopContext.h"
#include "NfBrowserViewModeBar.h"
#include "NfArchiveProjectDialog.h"
#include "NfSettingsDialog.h"
#include "NfLibraryAdapter.h"
#include "core/library/NfLibrary.h"
#include "NfProjectsAdapter.h"
#include "core/projects/NfProjectData.h"
#include "NfUiProjectsModeState.h"
#include "NfUiFolderModeState.h"
#include "NfUiLibraryModeState.h"
#include "NfUiProjectsModeState.h"
#include "NfUiBrowserState.h"
#include "NfSeparator.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QPixmap>
#include <QStringList>
#include <QToolButton>
#include <QString>

using namespace NfUi;

namespace NfDesktop {

NfTopBar::NfTopBar(const NfDesktopContext& ctx, QWidget *parent)
	: NfStyledWidget(parent)
        , m_context{ctx}
{
	setObjectName("NfTopBar");
        setFixedHeight(48);

	auto topBarLayout = new QHBoxLayout(this);
        topBarLayout->setContentsMargins(0, 0, 0, 0);
        topBarLayout->setSpacing(3);

        // Logo
        QIcon logoIcon(":/logo.svg");
        auto logoLabel = new QLabel(this);
        logoLabel->setObjectName("NfLogo");
        logoLabel->setPixmap(logoIcon.pixmap(24, 24));
        logoLabel->setAlignment(Qt::AlignCenter);
        topBarLayout->addWidget(logoLabel, 0, Qt::AlignLeft);
        topBarLayout->addSpacing(8);

        // Current library status
        auto libraryIcon = new QLabel(this);
        libraryIcon->setObjectName("CurrentLibraryIcon");
        libraryIcon->setPixmap(QIcon(":/icons/library.svg").pixmap(16, 16));
        libraryIcon->setAlignment(Qt::AlignCenter);
        topBarLayout->addWidget(libraryIcon, 0, Qt::AlignLeft);

        m_libraryName = new QLabel(this);
        m_libraryName->setObjectName("CurrentLibraryName");
        topBarLayout->addWidget(m_libraryName, 0, Qt::AlignLeft);

        topBarLayout->addSpacing(4);
        auto separator = new NfSeparator(this, NfSeparator::Orientation::Vertical);
        separator->setObjectName("TopBarSeparator");
        separator->setFixedHeight(26);
        topBarLayout->addWidget(separator);

        // Add new project
        auto newProjectButton = new QToolButton(this);
        newProjectButton->setObjectName("NewProjectButton");
        newProjectButton->setToolTip(tr("Create a new project"));
        newProjectButton->setAccessibleName("NewProject");
        newProjectButton->setIcon(QIcon(":/icons/new-project.svg"));
        newProjectButton->setIconSize(QSize(38, 30));
        newProjectButton->setFixedSize(38, 30);
        newProjectButton->setCursor(Qt::PointingHandCursor);
        newProjectButton->setAutoRaise(true);
        topBarLayout->addWidget(newProjectButton, 0, Qt::AlignLeft);
        QObject::connect(newProjectButton,
                         &QToolButton::clicked,
                         m_context.uiState()->projectsModeState(),
                         &NfUiProjectsModeState::addNewProject);

        createCurrentProjectControls(topBarLayout);

        auto projectSeparator = new NfSeparator(this, NfSeparator::Orientation::Vertical);
        projectSeparator->setObjectName("TopBarSeparator");
        projectSeparator->setFixedHeight(26);
        topBarLayout->addWidget(projectSeparator);

        topBarLayout->addStretch(1);

        // Settings
        auto settingsButton = new QToolButton(this);
        settingsButton->setObjectName("SettingsButton");
        settingsButton->setToolTip(tr("Open Settings"));
        settingsButton->setAccessibleName("Settings");
        settingsButton->setIcon(QIcon(":/icons/settings.svg"));
        settingsButton->setIconSize(QSize(18, 18));
        settingsButton->setFixedSize(30, 30);
        settingsButton->setCursor(Qt::PointingHandCursor);
        settingsButton->setAutoRaise(true);
        topBarLayout->addWidget(settingsButton, 0, Qt::AlignLeft);
        QObject::connect(settingsButton,
                         &QToolButton::clicked,
                         this,
                         [this]() {
                                 NfSettingsDialog dialog(this);
                                 dialog.exec();
                         });
        topBarLayout->addSpacing(8);

        // Browser view mode bar
        //m_browserViewModeBar = new NfBrowserViewModeBar(this);
        //topBarLayout->addWidget(m_browserViewModeBar, 0, Qt::AlignLeft);
        //topBarLayout->addStretch(1);

        QObject::connect(m_context.uiState(),
                         &NfUiState::modeChanged,
                         this,
                         &NfTopBar::onModeChanged);

        auto libraryState = m_context.uiState()->libraryModeState();
        QObject::connect(libraryState,
                         &NfUiLibraryModeState::currentLibraryChanged,
                         this,
                         &NfTopBar::updateLibraryName);
        updateLibraryName(libraryState->currentLibrary());
        auto projectState = m_context.uiState()->projectsModeState();
        QObject::connect(projectState,
                         &NfUiProjectsModeState::currentProjectChanged,
                         this,
                         &NfTopBar::updateProjectName);
        updateProjectName(projectState->currentProject());

        onModeChanged(m_context.uiState()->mode());
}

void NfTopBar::onModeChanged(NfUiMode mode)
{
        switch (mode) {
        case NfUiMode::Projects:
                showProjectsControls();
                break;

        case NfUiMode::Folders:
                showFolderControls();
                break;

        case NfUiMode::Library:
                showLibraryControls();
                break;
    }
}

void NfTopBar::showProjectsControls()
{
        //auto state = m_context.uiState->projectsModeState()->browser();
        //showBrowserViewModeBar(state);
}

void NfTopBar::showFolderControls()
{
        auto state = m_context.uiState()->folderModeState()->browser();
        showBrowserViewModeBar(state);
}

void NfTopBar::showLibraryControls()
{
        auto state = m_context.uiState()->libraryModeState()->browser();
        showBrowserViewModeBar(state);
}

void NfTopBar::showBrowserViewModeBar(NfUiBrowserState* state)
{
        //m_browserViewModeBar->setState(state);
        //m_browserViewModeBar->show();
}

void NfTopBar::updateLibraryName(uint64_t libraryId)
{
        const auto library = m_context.library()->getLibrary(libraryId);
        m_libraryName->setText(library
                               ? QString::fromStdString(library->name())
                               : QString{});
}

void NfTopBar::createCurrentProjectControls(QHBoxLayout *topBarLayout)
{
        topBarLayout->addSpacing(4);
        m_projectButton = new QToolButton(this);
        m_projectButton->setObjectName("CurrentProjectButton");
        m_projectButton->setIcon(QIcon(":/icons/project.svg"));
        m_projectButton->setIconSize(QSize(16, 16));
        m_projectButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        m_projectButton->setPopupMode(QToolButton::InstantPopup);
        m_projectButton->setAutoRaise(true);
        m_projectButton->setCursor(Qt::PointingHandCursor);
        m_projectButton->setToolTip(tr("Current project"));
        m_projectButton->setAccessibleName(tr("Current project"));

        auto* projectMenu = new QMenu(m_projectButton);
        projectMenu->addAction(QIcon(":/icons/new-project.svg"), tr("New Project"));
        projectMenu->addAction(QIcon(":/icons/rename.svg"), tr("Rename Project"));
        projectMenu->addAction(QIcon(":/icons/folder.svg"), tr("Open Project Folder"));

        projectMenu->addSeparator();
        auto* archiveAction = projectMenu->addAction(
                QIcon(":/icons/archive.svg"), tr("Archive Project"));
        QObject::connect(archiveAction,
                         &QAction::triggered,
                         this,
                         [this]() {
                                 QList<QPair<QString, qint64>> libraries;
                                 for (const auto& library : m_context.library()->libraries())
                                         libraries.push_back({
                                                 QString::fromStdString(library->name()),
                                                 library->id()
                                         });

                                 NfArchiveProjectDialog dialog(m_projectButton->text(),
                                                               libraries,
                                                               m_context.uiState()
                                                                       ->libraryModeState()
                                                                       ->currentLibrary(),
                                                               this);
                                 if (dialog.exec() == QDialog::Accepted) {
                                         const auto projectId =
                                                 m_context.uiState()->projectsModeState()
                                                         ->currentProject();
                                         m_context.projects()->archiveProject(
                                                 projectId, dialog.archiveOptions());
                                 }
                         });

        m_projectButton->setMenu(projectMenu);
        topBarLayout->addWidget(m_projectButton, 0, Qt::AlignLeft);
        topBarLayout->addSpacing(4);
}

void NfTopBar::updateProjectName(uint64_t projectId)
{
        const auto project = m_context.projects()->getProject(projectId);
        if (!project) {
                m_projectButton->setText({});
                m_projectButton->hide();
                return;
        }

        m_projectButton->setText(QString::fromStdString(project->name));
        m_projectButton->show();
}

} // namespace NfDesktop
