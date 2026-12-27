/**
 * File name: NfProjectToolBar.cpp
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

#include "NfProjectToolBar.h"
#include "NfDesktopStyleResources.h"
#include "NfArchiveProjectDialog.h"
#include "NfDesktopContext.h"
#include "NfLibraryAdapter.h"
#include "NfNewLibraryDialog.h"
#include "NfRemoveProjectDialog.h"
#include "NfProjectsAdapter.h"
#include "NfQtPathUtils.h"
#include "NfUiProjectModeState.h"
#include "NfUiLibraryModeState.h"
#include "NfUiProjectsModeState.h"
#include "NfUiState.h"
#include "core/library/NfLibrary.h"
#include "core/projects/NfProjectQuery.h"

#include <QAction>
#include <QDesktopServices>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QMenu>
#include <QMessageBox>
#include <QToolButton>
#include <QUrl>

namespace NfDesktop {

using namespace NfUi;

NfProjectToolBar::NfProjectToolBar(const NfDesktopContext& context, QWidget* parent)
        : NfStyledWidget(parent)
        , m_context{context}
{
        setObjectName("NfProjectToolBar");

        auto* layout = new QHBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        m_projectButton = new QToolButton(this);
        m_projectButton->setObjectName("CurrentProjectButton");
        m_projectButton->setIcon(QIcon(NfDesktop::icon("project.svg")));
        m_projectButton->setIconSize(QSize(20, 20));
        m_projectButton->setFixedHeight(28);
        m_projectButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        m_projectButton->setAutoRaise(true);
        m_projectButton->setCursor(Qt::PointingHandCursor);
        m_projectButton->setToolTip(tr("Current project"));
        m_projectButton->setAccessibleName(tr("Current project"));
        QObject::connect(m_projectButton,
                         &QToolButton::clicked,
                         this,
                         &NfProjectToolBar::openCurrentProject);

        m_projectMenuButton = new QToolButton(this);
        m_projectMenuButton->setObjectName("CurrentProjectMenuButton");
        m_projectMenuButton->setIcon(QIcon(NfDesktop::icon("chevron-down.svg")));
        m_projectMenuButton->setIconSize(QSize(12, 12));
        m_projectMenuButton->setFixedSize(28, 28);
        m_projectMenuButton->setPopupMode(QToolButton::InstantPopup);
        m_projectMenuButton->setAutoRaise(true);
        m_projectMenuButton->setCursor(Qt::PointingHandCursor);
        m_projectMenuButton->setToolTip(tr("Project actions"));
        m_projectMenuButton->setAccessibleName(tr("Project actions"));

        auto* projectMenu = new QMenu(m_projectMenuButton);
        projectMenu->setObjectName("ProjectMenu");
        auto* renameAction = projectMenu->addAction(
                QIcon(NfDesktop::icon("rename.svg")), tr("Rename Project"));
        QObject::connect(renameAction,
                         &QAction::triggered,
                         this,
                         &NfProjectToolBar::renameCurrentProject);
        auto* openFolderAction = projectMenu->addAction(
                QIcon(NfDesktop::icon("folder.svg")), tr("Open Project Folder"));
        QObject::connect(openFolderAction,
                         &QAction::triggered,
                         this,
                         &NfProjectToolBar::openCurrentProjectFolder);

        projectMenu->addSeparator();
        auto* archiveAction = projectMenu->addAction(
                QIcon(NfDesktop::icon("archive.svg")), tr("Archive Project"));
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

        auto* removeSeparator = projectMenu->addSeparator();
        auto* removeAction = projectMenu->addAction(
                QIcon(NfDesktop::icon("remove.svg")), tr("Remove Project"));
        QObject::connect(projectMenu,
                         &QMenu::aboutToShow,
                         this,
                         [this, removeSeparator, removeAction]() {
                                 const auto projectId = m_context.uiState()
                                                                ->projectsModeState()
                                                                ->currentProject();
                                 const auto project = m_context.projects()->getProject(projectId);
                                 const auto canRemove =
                                         project
                                         && project->status != NfCore::NfProjectStatus::Archived;
                                 removeSeparator->setVisible(canRemove);
                                 removeAction->setVisible(canRemove);
                         });
        QObject::connect(removeAction,
                         &QAction::triggered,
                         this,
                         [this]() {
                                 const auto projectId = m_context.uiState()
                                                                ->projectsModeState()
                                                                ->currentProject();
                                 const auto project = m_context.projects()->getProject(projectId);
                                 if (!project) {
                                         QMessageBox::warning(this,
                                                              tr("Remove Project"),
                                                              tr("The current project could not be found."));
                                         return;
                                 }

                                 if (project->status == NfCore::NfProjectStatus::Archived) {
                                         QMessageBox::warning(
                                                 this,
                                                 tr("Remove Project"),
                                                 tr("Archived projects cannot be removed."));
                                         return;
                                 }

                                 NfRemoveProjectDialog dialog(*project, this);
                                 if (dialog.exec() == QDialog::Accepted)
                                         m_context.projects()->removeProject(
                                                 projectId, dialog.folderAction());
                         });

        m_projectMenuButton->setMenu(projectMenu);
        layout->addWidget(m_projectButton);
        layout->addWidget(m_projectMenuButton);
        layout->addSpacing(3);

        m_projectFolderButton = new QToolButton(this);
        m_projectFolderButton->setObjectName("OpenProjectFolderButton");
        m_projectFolderButton->setToolTip(tr("Open current project folder"));
        m_projectFolderButton->setAccessibleName(tr("Open Project Folder"));
        m_projectFolderButton->setIcon(QIcon(NfDesktop::icon("folder.svg")));
        m_projectFolderButton->setIconSize(QSize(16, 16));
        m_projectFolderButton->setFixedSize(24, 24);
        m_projectFolderButton->setCursor(Qt::PointingHandCursor);
        m_projectFolderButton->setAutoRaise(true);
        layout->addWidget(m_projectFolderButton);
        QObject::connect(m_projectFolderButton,
                         &QToolButton::clicked,
                         this,
                         &NfProjectToolBar::openCurrentProjectFolder);

        auto* projectState = m_context.uiState()->projectsModeState();
        QObject::connect(projectState,
                         &NfUiProjectsModeState::currentProjectChanged,
                         this,
                         &NfProjectToolBar::updateProjectName);
        QObject::connect(m_context.projects(),
                         &NfProjectsAdapter::projectRemoved,
                         this,
                         [this](int64_t projectId) {
                                 auto* state = m_context.uiState()->projectsModeState();
                                 if (state->currentProject() != projectId)
                                         return;

                                 state->setCurrentProject(0);
                                 if (m_context.uiState()->mode() == NfUiMode::Project)
                                         m_context.uiState()->setMode(NfUiMode::Projects);
                         });
        updateProjectName(projectState->currentProject());
}

void NfProjectToolBar::openCurrentProject()
{
        const auto projectId = m_context.uiState()->projectsModeState()->currentProject();
        m_context.uiState()->projectModeState()->setQuery(
                NfCore::NfProjectQuery{.projectId = projectId});
        m_context.uiState()->setMode(NfUiMode::Project);
}

void NfProjectToolBar::openCurrentProjectFolder()
{
        const auto projectId = m_context.uiState()->projectsModeState()->currentProject();
        const auto project = m_context.projects()->getProject(projectId);
        if (!project) {
                QMessageBox::warning(this,
                                     tr("Open Project Folder"),
                                     tr("The current project could not be found."));
                return;
        }

        const auto folder = NfUi::NfQtPathUtils::fromPath(project->path);
        if (!QFileInfo(folder).isDir()) {
                QMessageBox::warning(this,
                                     tr("Open Project Folder"),
                                     tr("The project folder is not available:\n%1").arg(folder));
                return;
        }

        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(folder)))
                QMessageBox::warning(this,
                                     tr("Open Project Folder"),
                                     tr("Could not open the project folder:\n%1").arg(folder));
}

void NfProjectToolBar::renameCurrentProject()
{
        const auto projectId = m_context.uiState()->projectsModeState()->currentProject();
        const auto project = m_context.projects()->getProject(projectId);
        if (!project) {
                QMessageBox::warning(this,
                                     tr("Rename Project"),
                                     tr("The current project could not be found."));
                return;
        }

        NfNewLibraryDialog dialog(tr("Rename Project"),
                                  QString::fromStdString(project->name),
                                  tr("Rename"),
                                  this);
        if (dialog.exec() != QDialog::Accepted)
                return;

        const auto name = dialog.name();
        if (name.isEmpty()) {
                QMessageBox::warning(this,
                                     tr("Rename Project"),
                                     tr("Project name cannot be empty."));
                return;
        }

        if (!m_context.projects()->renameProject(projectId, name.toStdString())) {
                QMessageBox::warning(this,
                                     tr("Rename Project"),
                                     tr("The project could not be renamed. The name may already be in use."));
                return;
        }

        updateProjectName(projectId);
}

void NfProjectToolBar::updateProjectName(uint64_t projectId)
{
        const auto project = m_context.projects()->getProject(projectId);
        if (!project) {
                m_projectButton->setText({});
                m_projectButton->hide();
                m_projectMenuButton->hide();
                m_projectFolderButton->hide();
                hide();
                return;
        }

        m_projectButton->setText(QString::fromStdString(project->name));
        m_projectButton->show();
        m_projectMenuButton->show();
        m_projectFolderButton->show();
        show();
}

} // namespace NfDesktop
