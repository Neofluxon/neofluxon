/**
 * File name: NfPathTreeView.h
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

#ifndef NF_PATH_TREE_VIEW_H
#define NF_PATH_TREE_VIEW_H

#include "core/NfPhotoSource.h"

#include <QWidget>

#include <filesystem>

class QString;
class QTreeView;
class QFileSystemModel;
class QModelIndex;
class QWidget;

namespace NfDesktop {

class NfPathTreeView : public QWidget
{
    Q_OBJECT

public:
        explicit NfPathTreeView(QWidget* parent = nullptr);
        void selectPath(const QString& path);
        QWidget* headerActionsWidget() const;

signals:
        void folderSelected(const std::filesystem::path& path);
        void importToNewProjectRequested(const NfCore::NfPhotoSource& source);
        void importToCurrentProjectRequested(const NfCore::NfPhotoSource& source);
        void importToLibraryRequested(const NfCore::NfPhotoSource& source);

private:
        enum class ImportTarget {
                NewProject,
                CurrentProject,
                Library
        };

        void requestImport(const QModelIndex& index, ImportTarget target);

        QFileSystemModel* m_model;
        QTreeView* m_treeView;
        QWidget* m_importActions{nullptr};
};

} // namespace NfDesktop

#endif // NF_PATH_TREE_VIEW_H
