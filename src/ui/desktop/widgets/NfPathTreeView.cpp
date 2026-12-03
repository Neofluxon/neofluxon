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
#include "NfFolderActionDelegate.h"
#include "NfLibraryAdapter.h"
#include "core/NfLogger.h"
#include "core/utils/NfFileUtils.h"
#include "core/NfFilesystemPhotoSource.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QTreeView>
#include <QFileSystemModel>
#include <QFileInfo>
#include <QFileIconProvider>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>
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
                        return QIcon(":/icons/folder.svg");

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

        auto* actionHoverColor = new QWidget(m_treeView);
        actionHoverColor->setObjectName("FolderActionHoverColor");
        actionHoverColor->hide();
        m_treeView->setHeaderHidden(true);
        m_treeView->setRootIsDecorated(true);
        m_treeView->setModel(m_model);
        m_treeView->viewport()->setAttribute(Qt::WA_Hover);
        m_treeView->viewport()->setMouseTracking(true);

        // Optional: hide unnecessary columns
        m_treeView->setColumnHidden(1, true); // Size
        m_treeView->setColumnHidden(2, true); // Type
        m_treeView->setColumnHidden(3, true); // Date modified

        // Behavior
        m_treeView->setHeaderHidden(true);
        m_treeView->setAnimated(true);
        m_treeView->setIndentation(16);
        m_treeView->setIconSize(QSize(18, 18));

        layout->addWidget(m_treeView);

        layout->setContentsMargins(0, 0, 0, 0);

        auto folderDelegate = new NfFolderActionDelegate(m_treeView);
        m_treeView->setItemDelegate(folderDelegate);

        QObject::connect(folderDelegate,
                         &NfFolderActionDelegate::importRequested,
                         this, [this](const std::filesystem::path& folderPath) {
                                 NF_LOG_DEBUG("import folder: " << folderPath);
                                 emit importRequested(NfFilesystemPhotoSource(folderPath));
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
