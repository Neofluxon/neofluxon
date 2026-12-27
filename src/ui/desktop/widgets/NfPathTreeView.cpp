/**
 * File name: NfPathTreeView.cpp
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

#include "NfPathTreeView.h"
#include "NfDesktopStyleResources.h"
#include "NfLibraryAdapter.h"
#include "core/NfLogger.h"
#include "core/utils/NfFileUtils.h"
#include "core/NfFilesystemPhotoSource.h"

#include <QVBoxLayout>
#include <QAction>
#include <QToolButton>
#include <QHBoxLayout>
#include <QMenu>
#include <QItemSelectionModel>
#include <QTreeView>
#include <QFileSystemModel>
#include <QFileInfo>
#include <QFileIconProvider>
#include <QDir>

using namespace NfUi;
using namespace NfCore;

namespace NfDesktop {

namespace {

class NfFolderIconProvider : public QFileIconProvider
{
public:
        QIcon icon(const QFileInfo& info) const override
        {
                if (info.isDir())
                        return QIcon(NfDesktop::icon("folder.svg"));

                return QFileIconProvider::icon(info);
        }
};

} // namespace

NfPathTreeView::NfPathTreeView(QWidget* parent)
        : QWidget(parent)
{
        auto layout = new QVBoxLayout(this);

        // File system model
        m_model = new QFileSystemModel(this);
        m_model->setIconProvider(new NfFolderIconProvider);
        m_model->setFilter(QDir::AllDirs | QDir::NoDotAndDotDot);
        m_model->setRootPath(QDir::rootPath());

        // Tree view
        m_treeView = new QTreeView(this);
        m_treeView->setTextElideMode(Qt::ElideNone);
        m_treeView->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_treeView->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_treeView->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
        m_treeView->setObjectName("FolderTreeView");

        m_treeView->setHeaderHidden(true);
        m_treeView->setRootIsDecorated(true);
        m_treeView->setModel(m_model);

        // Optional: hide unnecessary columns
        m_treeView->setColumnHidden(1, true); // Size
        m_treeView->setColumnHidden(2, true); // Type
        m_treeView->setColumnHidden(3, true); // Date modified

        // Behavior
        m_treeView->setAnimated(true);
        m_treeView->setIndentation(16);
        m_treeView->setIconSize(QSize(18, 18));

        layout->setContentsMargins(0, 0, 0, 0);

        m_importActions = new QWidget(this);
        m_importActions->setObjectName(QStringLiteral("FolderTreeImportActions"));
        auto* actionsLayout = new QHBoxLayout(m_importActions);
        actionsLayout->setContentsMargins(0, 0, 4, 0);
        actionsLayout->setSpacing(2);
        m_importActions->hide();

        auto* newProjectButton = new QToolButton(m_importActions);
        newProjectButton->setObjectName(QStringLiteral("ImportToNewProjectButton"));
        newProjectButton->setIcon(QIcon(NfDesktop::icon("import-new-project.svg")));
        newProjectButton->setIconSize(QSize(20, 20));
        newProjectButton->setToolTip(tr("Select a folder to import into a new project"));
        newProjectButton->setEnabled(false);
        actionsLayout->addWidget(newProjectButton);

        auto* currentProjectButton = new QToolButton(m_importActions);
        currentProjectButton->setObjectName(QStringLiteral("ImportToCurrentProjectButton"));
        currentProjectButton->setIcon(QIcon(NfDesktop::icon("import-existing-project.svg")));
        currentProjectButton->setIconSize(QSize(20, 20));
        currentProjectButton->setToolTip(tr("Select a folder to import into the current project"));
        currentProjectButton->setEnabled(false);
        actionsLayout->addWidget(currentProjectButton);

        auto* libraryButton = new QToolButton(m_importActions);
        libraryButton->setObjectName(QStringLiteral("ImportToLibraryButton"));
        libraryButton->setIcon(QIcon(NfDesktop::icon("import-to-library.svg")));
        libraryButton->setIconSize(QSize(20, 20));
        libraryButton->setToolTip(tr("Select a folder to import into the current library"));
        libraryButton->setEnabled(false);
        actionsLayout->addWidget(libraryButton);

        QObject::connect(newProjectButton, &QToolButton::clicked,
                         this, [this]() {
                                 requestImport(m_treeView->currentIndex(),
                                               ImportTarget::NewProject);
                         });
        QObject::connect(currentProjectButton, &QToolButton::clicked,
                         this, [this]() {
                                 requestImport(m_treeView->currentIndex(),
                                               ImportTarget::CurrentProject);
                         });
        QObject::connect(libraryButton, &QToolButton::clicked,
                         this, [this]() {
                                 requestImport(m_treeView->currentIndex(),
                                               ImportTarget::Library);
                         });
        QObject::connect(m_treeView->selectionModel(),
                         &QItemSelectionModel::currentChanged,
                         this,
                         [this, newProjectButton, currentProjectButton, libraryButton]
                         (const QModelIndex& current, const QModelIndex&) {
                                 m_importActions->setVisible(current.isValid());
                                 newProjectButton->setEnabled(current.isValid());
                                 currentProjectButton->setEnabled(current.isValid());
                                 libraryButton->setEnabled(current.isValid());
                                 if (!current.isValid())
                                         return;

                                 const auto folderName = QFileInfo(
                                         m_model->filePath(current)).fileName();
                                 newProjectButton->setToolTip(
                                         tr("Import \"%1\" into a new project").arg(folderName));
                                 currentProjectButton->setToolTip(
                                         tr("Import \"%1\" into the current project")
                                                 .arg(folderName));
                                 libraryButton->setToolTip(
                                         tr("Import \"%1\" into the current library")
                                                 .arg(folderName));
                         });

        layout->addWidget(m_treeView);
        m_treeView->setContextMenuPolicy(Qt::CustomContextMenu);

        QObject::connect(m_treeView,
                         &QTreeView::customContextMenuRequested,
                         this,
                         [this](const QPoint& position) {
                                 const auto index = m_treeView->indexAt(position);
                                 if (!index.isValid())
                                         return;

                                 m_treeView->setCurrentIndex(index);
                                 const auto folderPath = m_model->filePath(index);
                                 auto folderName = QFileInfo(folderPath).fileName();
                                 if (folderName.isEmpty())
                                         folderName = folderPath;

                                 QMenu menu(this);
                                 menu.setObjectName(QStringLiteral("FolderTreeContextMenu"));
                                 auto* pathAction = menu.addAction(folderPath);
                                 pathAction->setEnabled(false);
                                 menu.addSeparator();
                                 auto* newProjectAction = menu.addAction(
                                         QIcon(NfDesktop::icon("import-new-project.svg")),
                                         tr("Import \"%1\" into new project").arg(folderName));
                                 auto* currentProjectAction = menu.addAction(
                                         QIcon(NfDesktop::icon("import-existing-project.svg")),
                                         tr("Import \"%1\" into existing project").arg(folderName));
                                 auto* libraryAction = menu.addAction(
                                         QIcon(NfDesktop::icon("import-to-library.svg")),
                                         tr("Import \"%1\" into current library").arg(folderName));
                                 QObject::connect(newProjectAction, &QAction::triggered,
                                                  this, [this, index]() {
                                                          requestImport(index,
                                                                        ImportTarget::NewProject);
                                                  });
                                 QObject::connect(currentProjectAction, &QAction::triggered,
                                                  this, [this, index]() {
                                                          requestImport(index,
                                                                        ImportTarget::CurrentProject);
                                                  });
                                 QObject::connect(libraryAction, &QAction::triggered,
                                                  this, [this, index]() {
                                                          requestImport(index,
                                                                        ImportTarget::Library);
                                                  });
                                 menu.exec(m_treeView->viewport()->mapToGlobal(position));
                         });

        QObject::connect(m_treeView, &QTreeView::doubleClicked,
                         this, [this](const QModelIndex& index)
                         {
                                 const auto utf8Path = m_model->filePath(index).toUtf8();
                                 emit folderSelected(NfFileUtils::pathFromUtf8(
                                         std::string_view{
                                                 utf8Path.constData(),
                                                 static_cast<std::size_t>(utf8Path.size())}));
                         });
}

QWidget* NfPathTreeView::headerActionsWidget() const
{
        return m_importActions;
}

void NfPathTreeView::requestImport(const QModelIndex& index, ImportTarget target)
{
        if (!index.isValid())
                return;

        const auto folderPath = std::filesystem::path(m_model->filePath(index).toStdWString());
        NF_LOG_DEBUG("import folder: " << folderPath);
        const auto source = NfFilesystemPhotoSource(folderPath);
        switch (target) {
        case ImportTarget::NewProject:
                emit importToNewProjectRequested(source);
                break;
        case ImportTarget::CurrentProject:
                emit importToCurrentProjectRequested(source);
                break;
        case ImportTarget::Library:
                emit importToLibraryRequested(source);
                break;
        }
}

void NfPathTreeView::selectPath(const QString& path)
{
        const QFileInfo info(path);
        if (!info.exists() || !info.isDir())
                return;

        const auto index = m_model->index(info.absoluteFilePath());
        if (!index.isValid())
                return;

        // Expand all the parents, i.e. all the branch
        // until to the current selected node.
        auto parentIndex = index.parent();
        while (parentIndex.isValid()) {
                m_treeView->expand(parentIndex);
                parentIndex = parentIndex.parent();
        }

        m_treeView->setCurrentIndex(index);
        m_treeView->scrollTo(index);

        const auto utf8Path = info.absoluteFilePath().toUtf8();
        emit folderSelected(NfFileUtils::pathFromUtf8(
                            std::string_view{utf8Path.constData(),
                            static_cast<std::size_t>(utf8Path.size())}));
}

} // namespace NfDesktop
