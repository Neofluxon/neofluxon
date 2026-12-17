/**
 * File name: NfLeftPanel.cpp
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

#include "NfLeftPanel.h"
#include "NfContext.h"
#include "NfDesktopContext.h"
#include "NfUiState.h"
#include "NfUiFolderModeState.h"
#include "NfUiLibraryModeState.h"
#include "NfMainMenu.h"
#include "NfSourceBrowser.h"
#include "NfLibraryAdapter.h"
#include "NfLibraryBrowser.h"
#include "NfSeparator.h"
#include "NfAssetIngest.h"
#include "core/NfLogger.h"
#include "core/NfPhotoSource.h"

#include <QVBoxLayout>
#include <QStackedWidget>

using namespace NfUi;

namespace NfDesktop {

NfLeftPanel::NfLeftPanel(const NfDesktopContext& context, QWidget *parent)
        : NfPanel(parent, NfPanel::PanelPosition::AlignLeft)
        , m_context{context}
        , m_sourceBrowser{new NfSourceBrowser(this)}
        , m_libraryBrowser{nullptr}
        , m_stack{new QStackedWidget(this)}
{
        auto panelLayout = new QVBoxLayout(this);
        panelLayout->setSpacing(2);

        auto mainMenu = new NfMainMenu(this);
        panelLayout->addWidget(mainMenu);

        auto* separator = new NfSeparator(this, NfSeparator::Orientation::Horizontal);
        separator->setObjectName(QStringLiteral("PanelSeparator"));
        panelLayout->addWidget(separator);
        panelLayout->addSpacing(12);

        m_stack->addWidget(m_sourceBrowser);
        panelLayout->addWidget(m_stack);
        setLayout(panelLayout);

        QObject::connect(mainMenu, &NfMainMenu::projectsClicked, this, [this]() {
                m_context.uiState()->setMode(NfUiMode::Projects);
        });
        QObject::connect(mainMenu, &NfMainMenu::foldersClicked, this, [this]() {
                m_context.uiState()->setMode(NfUiMode::Folders);
        });
        QObject::connect(mainMenu, &NfMainMenu::libraryClicked, this, [this]() {
                m_context.uiState()->setMode(NfUiMode::Library);
        });
        QObject::connect(mainMenu, &NfMainMenu::libraryClicked, this, [this]() {
                m_context.uiState()->setMode(NfUiMode::Library);
        });

        auto updateMode = [this, mainMenu](NfUiMode mode) {
                switch (mode) {
                        //case NfUiMode::Projects:
                        //mainMenu->setProjectsMode();
                        break;
                case NfUiMode::Folders:
                        showPathBrowser();
                        mainMenu->setFolderMode();
                        break;
                case NfUiMode::Library:
                        showLibraryBrowser();
                        mainMenu->setLibraryMode();
                        break;
                default:
                        break;
                }
        };

        QObject::connect(m_context.uiState(),
                         &NfUiState::modeChanged,
                         updateMode);

        QObject::connect(m_sourceBrowser,
                         &NfSourceBrowser::folderSelected,
                         m_context.uiState()->folderModeState(),
                         &NfUiFolderModeState::setPath);
        QObject::connect(m_sourceBrowser,
                         &NfSourceBrowser::importToNewProjectRequested,
                         m_context.assetIngest,
                         &NfAssetIngest::addNewProject);
        QObject::connect(m_sourceBrowser,
                         &NfSourceBrowser::importToCurrentProjectRequested,
                         m_context.assetIngest,
                         &NfAssetIngest::showImportToCurrentProjectDialog);
        QObject::connect(m_sourceBrowser,
                         &NfSourceBrowser::importToLibraryRequested,
                         m_context.assetIngest,
                         &NfAssetIngest::showImportToLibraryDialog);

        updateMode(m_context.uiState()->mode());
}

void NfLeftPanel::showPathBrowser()
{
        m_stack->setCurrentWidget(m_sourceBrowser);
}

void NfLeftPanel::showLibraryBrowser()
{
        NF_LOG_INFO("showlibrary");

        if (!m_libraryBrowser) {
                m_libraryBrowser = new NfLibraryBrowser(m_context, this);
                m_stack->addWidget(m_libraryBrowser);
        }

        m_stack->setCurrentWidget(m_libraryBrowser);
        m_libraryBrowser->show();
}

} // namespace NfDesktop
