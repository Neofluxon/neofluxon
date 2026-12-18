/**
 * File name: NfProjectsModel.h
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

#ifndef NF_PROJECTS_MODEL_H
#define NF_PROJECTS_MODEL_H

#include "core/projects/NfProjectData.h"
#include "core/NfPhotoId.h"

#include <QAbstractListModel>
#include <QMetaType>

#include <cstdint>
#include <vector>
#include <unordered_map>

Q_DECLARE_METATYPE(NfCore::NfProjectData)
Q_DECLARE_METATYPE(NfCore::NfProjectStatus)

namespace NfUi {
class NfProjectsAdapter;
class NfPhotoProvider;
}

namespace NfDesktop {

class NfDesktopContext;

class NfProjectsModel : public QAbstractListModel
{
        Q_OBJECT

public:
        enum DataRole {
                ProjectIdRole      = Qt::UserRole + 1,
                ProjectDataRole    = Qt::UserRole + 2,
                NumberOfPhotosRole = Qt::UserRole + 3,
                ModifiedRole       = Qt::UserRole + 4,
                StatusDisplayRole  = Qt::UserRole + 5,
                StatusRole         = Qt::UserRole + 6,
        };

        explicit NfProjectsModel(const NfDesktopContext &ctx,
                                 QObject* parent = nullptr);
        int rowCount(const QModelIndex& parent = QModelIndex()) const override;
        QVariant data(const QModelIndex& index,
                      int role = Qt::DisplayRole) const override;

protected slots:
        void onProjectsListUpdated(std::vector<NfCore::NfProjectData> projects);
        void onProjectAdded(NfCore::NfProjectData project);
        void onProjectUpdated(NfCore::NfProjectData project);
        void onProjectRemoved(int64_t id);
        void onThumbnailsLoaded(const std::vector<NfCore::NfPhotoId>& ids);

protected:
        int rowByProjectId(int64_t id) const;
        void rebuildIndexMap();
        void updateProjectItem(int row, NfCore::NfProjectData project);

private:
        static QString statusText(NfCore::NfProjectStatus status);

        const NfDesktopContext &m_context;
        NfUi::NfProjectsAdapter* m_adapter;
        NfUi::NfPhotoProvider* m_photoProvider;
        std::vector<NfCore::NfProjectData> m_projects;
        // Map of task id to model row
        std::unordered_map<int64_t, int> m_projectIndexMap;
        std::unordered_multimap<NfCore::NfPhotoId, int> m_thumbnailIndexMap;
};

} // namespace NfDesktop

#endif // NF_PROJECTS_MODEL_H
