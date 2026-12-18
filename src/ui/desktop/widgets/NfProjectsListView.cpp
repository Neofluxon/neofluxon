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
#include "NfContext.h"
#include "NfDesktopContext.h"
#include "NfUiState.h"
#include "NfUiProjectsModeState.h"
#include "NfProjectsModel.h"
#include "NfProjectCardDelegate.h"
#include "NfRemoveProjectDialog.h"

#include <QContextMenuEvent>
#include <QIcon>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QMenu>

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
        setIconSize({320, 250});
        setGridSize({320, 250});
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
        QAction* removeAction = nullptr;
        if (index.isValid()) {
                menu.addSeparator();
                menu.addAction(QIcon(":/icons/rename.svg"), tr("Rename Project"));
                menu.addAction(QIcon(":/icons/folder.svg"), tr("Open Project Folder"));
                menu.addAction(QIcon(":/icons/archive.svg"), tr("Archive Project"));
                menu.addSeparator();
                removeAction = menu.addAction(
                        QIcon(":/icons/remove.svg"), tr("Remove Project"));
        } else {
                menu.addAction(QIcon(":/icons/new-project.svg"), tr("New Project"));
        }

        const auto* selectedAction = menu.exec(event->globalPos());
        if (selectedAction == removeAction) {
                const auto project =
                        model()->data(index, NfProjectsModel::ProjectDataRole)
                                .value<NfCore::NfProjectData>();
                NfRemoveProjectDialog dialog(project, this);
                dialog.exec();
        }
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
