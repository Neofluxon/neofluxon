/**
 * File name: NfProjectsListView.cpp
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

#include "NfProjectsListView.h"
#include "NfDesktopStyleResources.h"
#include "NfArchiveProjectDialog.h"
#include "NfContext.h"
#include "NfDesktopContext.h"
#include "NfLibraryAdapter.h"
#include "NfUiState.h"
#include "NfUiLibraryModeState.h"
#include "NfUiProjectsModeState.h"
#include "NfProjectsAdapter.h"
#include "NfProjectsModel.h"
#include "NfProjectCardDelegate.h"
#include "NfNewLibraryDialog.h"
#include "NfNewProjectDialog.h"
#include "NfQtPathUtils.h"
#include "NfRemoveProjectDialog.h"
#include "core/library/NfLibrary.h"

#include <QContextMenuEvent>
#include <QDesktopServices>
#include <QFileInfo>
#include <QIcon>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QMessageBox>
#include <QUrl>

namespace NfDesktop {

NfProjectsListView::NfProjectsListView(const NfDesktopContext &ctx,
                                       NfProjectsModel* projectModel,
                                       QWidget* parent)
        : QListView(parent)
        , m_context{ctx}
        , m_state{m_context.uiState()->projectsModeState()}
{
        setAttribute(Qt::WA_StyledBackground, true);

        auto delegate = new NfProjectCardDelegate(this);
        setItemDelegate(delegate);

        setModel(projectModel);

        setViewMode(QListView::IconMode);
        setFlow(QListView::LeftToRight);
        setMovement(QListView::Static);
        setUniformItemSizes(true);
        setWrapping(true);
        setResizeMode(QListView::Adjust);
        setMinimumHeight(0);
        setMaximumHeight(QWIDGETSIZE_MAX);
        setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        setIconSize({340, 162});
        setGridSize({360, 242});
        setSelectionMode(QAbstractItemView::SingleSelection);

        QObject::connect(selectionModel(),
                         &QItemSelectionModel::currentChanged,
                         this,
                         [this](const QModelIndex& current, const QModelIndex&) {
                                 if (!current.isValid())
                                         return;
                                 auto data = model()->data(current,
                                                           NfProjectsModel::ProjectIdRole);
                                 m_state->setCurrentProject(data.toLongLong());
                         });
}

void NfProjectsListView::contextMenuEvent(QContextMenuEvent* event)
{
        const auto index = indexAt(event->pos());

        if (index.isValid())
                setCurrentIndex(index);

        QMenu menu(this);
        menu.setObjectName("ProjectMenu");

        if (index.isValid()) {
                menu.addSeparator();
                auto* renameAction = menu.addAction(QIcon(NfDesktop::icon("rename.svg")),
                                                    tr("Rename Project"));
                auto* openAction = menu.addAction(QIcon(NfDesktop::icon("folder.svg")),
                                                  tr("Open Project Folder"));
                auto* archiveAction = menu.addAction(QIcon(NfDesktop::icon("archive.svg")),
                                                     tr("Archive Project"));
                QObject::connect(renameAction,
                                 &QAction::triggered,
                                 this,
                                 &NfProjectsListView::renameCurrentProject);
                QObject::connect(openAction,
                                 &QAction::triggered,
                                 this,
                                 &NfProjectsListView::openCurrentProjectFolder);
                QObject::connect(archiveAction,
                                 &QAction::triggered,
                                 this,
                                 &NfProjectsListView::archiveCurrentProject);

                const auto status = model()->data(index, NfProjectsModel::StatusRole)
                                            .value<NfCore::NfProjectStatus>();
                if (status != NfCore::NfProjectStatus::Archived) {
                        menu.addSeparator();
                        auto* removeAction = menu.addAction(
                                QIcon(NfDesktop::icon("remove.svg")), tr("Remove Project"));
                        QObject::connect(removeAction,
                                         &QAction::triggered,
                                         this,
                                         &NfProjectsListView::removeCurrentProject);
                }
        } else {
                auto* newAction = menu.addAction(QIcon(NfDesktop::icon("new-project.svg")),
                                                 tr("New Project"));
                QObject::connect(newAction,
                                 &QAction::triggered,
                                 this,
                                 &NfProjectsListView::createProject);
        }

        menu.exec(event->globalPos());
        event->accept();
}

void NfProjectsListView::mouseDoubleClickEvent(QMouseEvent* event)
{
        auto index = indexAt(event->pos());
        if (index.isValid())
                emit projectActivated(index);

        QListView::mouseDoubleClickEvent(event);
}

void NfProjectsListView::keyPressEvent(QKeyEvent *event)
{
        QListView::keyPressEvent(event);

        switch (event->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
                processEnterKey(event);
                break;
        default:
                break;
        }
}

void NfProjectsListView::renameCurrentProject()
{
        const auto index = currentIndex();
        if (!index.isValid())
                return;

        const auto project = model()->data(index, NfProjectsModel::ProjectDataRole)
                                     .value<NfCore::NfProjectData>();
        if (project.id <= 0) {
                QMessageBox::warning(this,
                                     tr("Rename Project"),
                                     tr("The selected project could not be found."));
                return;
        }

        NfNewLibraryDialog dialog(tr("Rename Project"),
                                  QString::fromStdString(project.name),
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

        if (!m_context.projects()->renameProject(project.id, name.toStdString()))
                QMessageBox::warning(this,
                                     tr("Rename Project"),
                                     tr("The project could not be renamed. The name may already be in use."));
}

void NfProjectsListView::openCurrentProjectFolder()
{
        const auto index = currentIndex();
        if (!index.isValid())
                return;

        const auto project = model()->data(index, NfProjectsModel::ProjectDataRole)
                                     .value<NfCore::NfProjectData>();
        if (project.id <= 0) {
                QMessageBox::warning(this,
                                     tr("Open Project Folder"),
                                     tr("The selected project could not be found."));
                return;
        }

        const auto folder = NfUi::NfQtPathUtils::fromPath(project.path);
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

void NfProjectsListView::archiveCurrentProject()
{
        const auto index = currentIndex();
        if (!index.isValid())
                return;

        const auto project = model()->data(index, NfProjectsModel::ProjectDataRole)
                                     .value<NfCore::NfProjectData>();
        if (project.id <= 0) {
                QMessageBox::warning(this,
                                     tr("Archive Project"),
                                     tr("The selected project could not be found."));
                return;
        }

        QList<QPair<QString, qint64>> libraries;
        for (const auto& library : m_context.library()->libraries()) {
                libraries.push_back({
                        QString::fromStdString(library->name()),
                        library->id()
                });
        }

        NfArchiveProjectDialog dialog(
                QString::fromStdString(project.name),
                libraries,
                m_context.uiState()->libraryModeState()->currentLibrary(),
                this);
        if (dialog.exec() == QDialog::Accepted)
                m_context.projects()->archiveProject(project.id, dialog.archiveOptions());
}

void NfProjectsListView::removeCurrentProject()
{
        const auto index = currentIndex();
        if (!index.isValid())
                return;

        const auto project = model()->data(index, NfProjectsModel::ProjectDataRole)
                                     .value<NfCore::NfProjectData>();
        if (project.id <= 0) {
                QMessageBox::warning(this,
                                     tr("Remove Project"),
                                     tr("The selected project could not be found."));
                return;
        }

        if (project.status == NfCore::NfProjectStatus::Archived) {
                QMessageBox::warning(this,
                                     tr("Remove Project"),
                                     tr("Archived projects cannot be removed."));
                return;
        }

        NfRemoveProjectDialog dialog(project, this);
        if (dialog.exec() != QDialog::Accepted)
                return;

        m_context.projects()->removeProject(project.id, dialog.folderAction());
}

void NfProjectsListView::createProject()
{
        NfNewProjectDialog dialog(*m_context.uiContext, this);
        dialog.exec();
}

void NfProjectsListView::processEnterKey(QKeyEvent* event)
{
        if (event->modifiers() != Qt::NoModifier)
                return;

        const auto index = currentIndex();
        if (!index.isValid())
                return;

        emit projectActivated(index);
        event->accept();
}

} // namespace NfDesktop
