/**
 * File name: NfLibraryBrowser.cpp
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

#include "NfLibraryBrowser.h"
#include "NfDesktopContext.h"
#include "NfLibraryTreeModel.h"
#include "NfLibraryListHeader.h"
#include "NfNewLibraryDialog.h"
#include "NfLibraryListView.h"
#include "NfRepresentationListView.h"
#include "NfLibraryTreeView.h"
#include "NfUiState.h"
#include "NfUiLibraryModeState.h"
#include "NfLibraryAdapter.h"
#include "core/library/NfLibrary.h"
#include "core/NfLogger.h"

#include <QMessageBox>
#include <QVBoxLayout>

#include <vector>

using namespace NfUi;

namespace NfDesktop {

NfLibraryBrowser::NfLibraryBrowser(const NfDesktopContext& context,
                                   QWidget *parent)
    : QWidget(parent)
    , m_context{context}
    , m_state{m_context.uiState()->libraryModeState()}
    , m_model{m_context.libraryTreeModel}
{
        setupUi();
}

void NfLibraryBrowser::setupUi()
{
        m_mainLayout = new QVBoxLayout(this);
        m_mainLayout->setContentsMargins(0, 0, 0, 0);
        m_mainLayout->setSpacing(6);

        auto libraryListHeader = new NfLibraryListHeader(this);
        QObject::connect(libraryListHeader,
                         &NfLibraryListHeader::addLibrary,
                         this,
                         &NfLibraryBrowser::addLibrary);

        m_libraryListView = new NfLibraryListView(m_context, this);
        m_representationListView = new NfRepresentationListView(m_context, this);
        m_libraryTreeView = new NfLibraryTreeView(m_context, this);

        QObject::connect(m_libraryListView,
                         &NfLibraryListView::renameLibraryRequested,
                         this,
                         &NfLibraryBrowser::renameLibrary);
        QObject::connect(m_libraryListView,
                         &NfLibraryListView::removeLibraryRequested,
                         this,
                         &NfLibraryBrowser::removeLibrary);

        QObject::connect(m_libraryListView->selectionModel(),
                         &QItemSelectionModel::currentChanged,
                         this, [this](const QModelIndex &current, const QModelIndex &) {
                                 // Reset the representation view when no library is selected.
                                 if (!current.isValid()) {
                                         m_representationListView->setRepresentationRootIndex(QModelIndex());
                                         return;
                                 }

                                 // Set the library as the root so its child representations are shown.
                                 m_representationListView
                                         ->setRepresentationRootIndex(current);

                                 auto role = NfLibraryTreeModel::LibraryIdRole;
                                 auto libraryId = m_model->data(current, role).toLongLong();
                                 m_state->setCurrentLibrary(libraryId);

                                 // Select the first representation, if one exists.
                                 auto firstRep = m_model->index(0, 0, current);
                                 if (firstRep.isValid())
                                         m_representationListView->setCurrentIndex(firstRep);
                         });

        QObject::connect(m_representationListView->selectionModel(),
                         &QItemSelectionModel::currentChanged,
                         this, [this](const QModelIndex &current, const QModelIndex &) {
                                 if (current.isValid())
                                         m_libraryTreeView->setRootIndex(current);
                                 else
                                         m_libraryTreeView->setRootIndex(QModelIndex());
                         });

        QObject::connect(m_model,
                         &NfLibraryTreeModel::treeLoaded,
                         this,
                         &NfLibraryBrowser::setCurrentLibrary);
        if (m_model->rowCount() > 0)
                setCurrentLibrary();

        m_mainLayout->addWidget(libraryListHeader);
        m_mainLayout->addWidget(m_libraryListView);
        m_mainLayout->addSpacing(10);
        m_mainLayout->addWidget(m_representationListView);
        m_mainLayout->addWidget(m_libraryTreeView);

        m_mainLayout->setStretch(4, 1);
}

void NfLibraryBrowser::setCurrentLibrary()
{
        QModelIndex selectedLibrary;
        const auto id = m_state->currentLibrary();
        const auto row = m_model->libraryRow(id);
        if (row >= 0)
                selectedLibrary = m_model->index(row, 0);

        if (!selectedLibrary.isValid() && m_model->rowCount() > 0)
                selectedLibrary = m_model->index(0, 0);

        if (selectedLibrary.isValid())
                m_libraryListView->setCurrentIndex(selectedLibrary);

        // Restore the saved representation or tree-node selection after the
        // library list selection has initialized both views.
        const auto query = m_state->query();
        if (query.libraryId != m_state->currentLibrary())
                return;

        const auto queryIndex = m_model->indexForQuery(query);
        if (!queryIndex.isValid())
                return;

        auto representationIndex = queryIndex;
        while (representationIndex.isValid()
               && representationIndex.parent() != selectedLibrary)
                representationIndex = representationIndex.parent();
        if (!representationIndex.isValid())
                return;

        m_representationListView->setCurrentIndex(representationIndex);
        m_libraryTreeView->setRootIndex(representationIndex);
        if (queryIndex == representationIndex)
                return;

        std::vector<QModelIndex> ancestors;
        for (auto parent = queryIndex.parent();
             parent.isValid() && parent != representationIndex;
             parent = parent.parent())
                ancestors.push_back(parent);
        for (auto it = ancestors.crbegin(); it != ancestors.crend(); ++it)
                m_libraryTreeView->expand(*it);

        // Select the saved node and bring it into view.
        m_libraryTreeView->setCurrentIndex(queryIndex);
        m_libraryTreeView->scrollTo(queryIndex);
}

void NfLibraryBrowser::addLibrary()
{
        NfNewLibraryDialog dialog(this);
        if (dialog.exec() == QDialog::Accepted)
                m_model->addLibrary(dialog.name());
}

void NfLibraryBrowser::renameLibrary(int64_t libraryId)
{
        const auto library = m_context.library()->getLibrary(libraryId);
        if (!library) {
                NF_LOG_ERROR("Unable to find library " << libraryId);
                return;
        }

        const auto oldName = QString::fromStdString(library->name());
        NfNewLibraryDialog dialog(tr("Rename Library"), oldName, tr("Save"), this);
        if (dialog.exec() != QDialog::Accepted)
                return;

        const auto newName = dialog.name();
        if (newName.isEmpty() || newName == oldName)
                return;

        if (!m_model->updateLibraryName(libraryId, newName))
                QMessageBox::critical(this,
                                      tr("Rename Library"),
                                      tr("Failed to rename library \"%1\".")
                                              .arg(oldName));
}

void NfLibraryBrowser::removeLibrary(int64_t libraryId)
{
        const auto library = m_context.library()->getLibrary(libraryId);
        if (!library) {
                NF_LOG_ERROR("Unable to find library " << libraryId);
                return;
        }

        const auto name = QString::fromStdString(library->name());
        const auto confirmation = QMessageBox::question(
                this,
                tr("Delete Library"),
                tr("Delete library \"%1\"? Its folders and photos will be "
                   "unindexed from this library. Photos and folders on disk will "
                   "not be deleted; content used by other libraries or projects "
                   "will remain indexed there.")
                        .arg(name),
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No);
        if (confirmation != QMessageBox::Yes)
                return;

        if (!m_model->removeLibrary(libraryId)) {
                QMessageBox::critical(this,
                                      tr("Delete Library"),
                                      tr("Failed to delete library \"%1\".")
                                      .arg(name));
                return;
        }

        auto selectedLibrary = m_model->libraryIndexById(m_state->currentLibrary());
        if (!selectedLibrary.isValid() && m_model->rowCount() > 0)
                selectedLibrary = m_model->index(0, 0);

        if (selectedLibrary.isValid()) {
                m_libraryListView->setCurrentIndex(selectedLibrary);
                return;
        }

        m_state->setCurrentLibrary(0);
        m_representationListView->setRootIndex(QModelIndex());
        m_libraryTreeView->setRootIndex(QModelIndex());
}

} // namespace NfDesktop
