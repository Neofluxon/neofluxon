/**
 * File name: NfProjectsAdapter.h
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

#ifndef NF_PROJECTS_ADAPTER_H
#define NF_PROJECTS_ADAPTER_H

#include "core/projects/NfProjectInfo.h"
#include "core/projects/NfProjectData.h"
#include "core/projects/NfRemoveProjectTaskData.h"
#include "core/projects/NfArchiveProjectTaskData.h"
#include "core/projects/NfProjectsManager.h"
#include "core/NfErrorCode.h"
#include "core/NfImportOptions.h"

#include <QObject>

#include <cstdint>
#include <vector>
#include <optional>

namespace NfCore {
class NfPhotoId;
}

namespace NfUi {

class NfProjectsAdapter : public QObject
{
        Q_OBJECT

public:
        explicit NfProjectsAdapter(NfCore::NfProjectsManager* projectsManager,
                                   QObject* parent = nullptr);
        ~NfProjectsAdapter() override;

        void requestProjects();
        int64_t addProject(NfCore::NfProjectInfo info, NfCore::NfErrorCode &ec);
        void updateProject(uint64_t id, NfCore::NfProjectInfo info);
        bool renameProject(uint64_t id, const std::string& name);
        void removeProject(int64_t id, NfCore::NfRemoveProjectFolderAction folderAction);
        std::optional<NfCore::NfProjectData> getProject(uint64_t id) const;
        void archiveProject(uint64_t projectId,
                            NfCore::NfArchiveProjectOptions options);
        void importSource(uint64_t projectId,
                          const NfCore::NfPhotoSource& source,
                          NfCore::NfImportOptions options = {});
        bool setImageFavorite(uint64_t projectId,
                              const NfCore::NfPhotoId& photoId,
                              bool favorite = true);
        bool setImageRating(uint64_t projectId,
                            const NfCore::NfPhotoId& photoId,
                            int rating);
        bool setImagePickStatus(uint64_t projectId,
                                const NfCore::NfPhotoId& photoId,
                                int pickStatus);

signals:
        void projectsListUpdated(std::vector<NfCore::NfProjectData> projects);
        void projectAdded(NfCore::NfProjectData project);
        void projectUpdated(NfCore::NfProjectData project);
        void projectRemoved(int64_t id);

private:
        NfCore::NfProjectsManager* m_projectsManager;
};

} // namespace NfUi

#endif // NF_PROJECTS_ADAPTER_H
