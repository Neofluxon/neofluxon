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
#include "NfDesktopStyleResources.h"
#include "NfContext.h"
#include "NfDesktopContext.h"
#include "NfBrowserViewModeBar.h"
#include "NfProjectToolBar.h"
#include "NfSettingsDialog.h"
#include "NfLibraryAdapter.h"
#include "core/library/NfLibrary.h"
#include "NfUiProjectsModeState.h"
#include "NfUiFolderModeState.h"
#include "NfUiLibraryModeState.h"
#include "NfUiProjectsModeState.h"
#include "NfUiBrowserState.h"
#include "NfSeparator.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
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
        libraryIcon->setPixmap(QIcon(NfDesktop::icon("library.svg")).pixmap(16, 16));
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
        newProjectButton->setIcon(QIcon(NfDesktop::icon("new-project.svg")));
        newProjectButton->setIconSize(QSize(38, 30));
        newProjectButton->setFixedSize(38, 30);
        newProjectButton->setCursor(Qt::PointingHandCursor);
        newProjectButton->setAutoRaise(true);
        topBarLayout->addWidget(newProjectButton, 0, Qt::AlignLeft);
        QObject::connect(newProjectButton,
                         &QToolButton::clicked,
                         m_context.uiState()->projectsModeState(),
                         &NfUiProjectsModeState::addNewProject);

        auto* newProjectSeparator = new NfSeparator(
                this, NfSeparator::Orientation::Vertical);
        newProjectSeparator->setObjectName("TopBarSeparator");
        newProjectSeparator->setFixedHeight(26);
        topBarLayout->addWidget(newProjectSeparator);

        auto* projectToolBar = new NfProjectToolBar(m_context, this);
        topBarLayout->addWidget(projectToolBar, 0, Qt::AlignLeft);

        auto projectSeparator = new NfSeparator(this, NfSeparator::Orientation::Vertical);
        projectSeparator->setObjectName("TopBarSeparator");
        projectSeparator->setFixedHeight(26);
        topBarLayout->addWidget(projectSeparator);

        const auto updateProjectSeparators = [projectToolBar,
                                              newProjectSeparator,
                                              projectSeparator]() {
                const auto visible = !projectToolBar->isHidden();
                newProjectSeparator->setVisible(visible);
                projectSeparator->setVisible(visible);
        };
        QObject::connect(m_context.uiState()->projectsModeState(),
                         &NfUiProjectsModeState::currentProjectChanged,
                         this,
                         updateProjectSeparators);
        updateProjectSeparators();

        topBarLayout->addStretch(1);

        // Settings
        auto settingsButton = new QToolButton(this);
        settingsButton->setObjectName("SettingsButton");
        settingsButton->setToolTip(tr("Open Settings"));
        settingsButton->setAccessibleName("Settings");
        settingsButton->setIcon(QIcon(NfDesktop::icon("settings.svg")));
        settingsButton->setIconSize(QSize(18, 18));
        settingsButton->setFixedSize(30, 30);
        settingsButton->setCursor(Qt::PointingHandCursor);
        settingsButton->setAutoRaise(true);
        topBarLayout->addWidget(settingsButton, 0, Qt::AlignLeft);
        QObject::connect(settingsButton,
                         &QToolButton::clicked,
                         this,
                         [this]() {
                                 NfSettingsDialog dialog(
                                         m_context.uiContext->keywordHierarchyAdapter,
                                         this);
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

void NfTopBar::updateLibraryName(int64_t libraryId)
{
        const auto library = m_context.library()->getLibrary(libraryId);
        m_libraryName->setText(library
                               ? QString::fromStdString(library->name())
                               : QString{});
}

} // namespace NfDesktop
