/**
 * File name: NfProjectsManager.h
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

#ifndef NF_PROJECTS_MANAGER_H
#define NF_PROJECTS_MANAGER_H

#include "NfProjectInfo.h"
#include "NfProjectData.h"
#include "NfErrorCode.h"
#include "NfPhotoId.h"
#include "NfPhoto.h"
#include "NfPhotoSource.h"
#include "NfImportOptions.h"
#include "NfRemoveProjectTaskData.h"

#include <functional>
#include <vector>
#include <optional>

namespace NfCore {

class NfDatabase;
class NfLibraryManager;
class NfProjectQuery;
class NfScheduler;
class NfUserTaskManager;
struct NfArchiveProjectOptions;
struct NfPhotoMetadata;

/**
* TODO: For now the projects manger makes synchronous requests to DB.
* There shuold not be too many projects, and if this creates UI
* blocking than move to async requestes to DB.
*/
class NfProjectsManager  {
public:
        NfProjectsManager(NfDatabase *db,
                          NfScheduler* backgroundScheduler,
                          NfUserTaskManager* userTaskManager,
                          NfLibraryManager* libraryManager);
        NfProjectsManager(const NfProjectsManager&) = delete;
        NfProjectsManager& operator=(const NfProjectsManager&) = delete;
        std::optional<NfProjectData> getProject(int64_t id) const;
        std::vector<NfProjectData> getProjects() const;
        std::optional<NfProjectData> addProject(NfProjectInfo info, NfErrorCode &ec);
        std::optional<NfProjectData> updateProject(uint64_t id, NfProjectInfo info);
        std::optional<NfProjectData> renameProject(uint64_t id, const std::string& name);
        void removeProject(int64_t id,
                           NfRemoveProjectFolderAction folderAction,
                           std::function<void(bool)> completion);
        std::vector<NfPhoto> queryPhotos(const NfProjectQuery &query) const;
        void archiveProject(uint64_t projectId, NfArchiveProjectOptions options);
        void importSource(uint64_t projectId,
                          const NfPhotoSource& source,
                          NfImportOptions options = {});
        bool addPhotoToProject(int64_t projectId, const NfPhoto& photo);
        bool savePhotoIptcMetadata(std::uint64_t photoId,
                                   const NfPhotoMetadata& metadata,
                                   bool overwriteExisting,
                                   bool replaceKeywords);
        bool relocatePhoto(const NfPhotoId& sourcePhotoId,
                           const NfPhoto& destinationPhoto);
        bool removePhotoFromProject(int64_t projectId, const NfPhotoId& photoId);
        bool setPhotosFavorite(int64_t projectId,
                               std::vector<NfPhotoId> photoIds,
                               bool favorite = true);
        bool setPhotosRating(int64_t projectId,
                             std::vector<NfPhotoId> photoIds,
                             int rating);
        bool setPhotosPickStatus(int64_t projectId,
                                 std::vector<NfPhotoId> photoIds,
                                 int pickStatus);

private:
        bool createProjectPath(const NfProjectInfo& info);
        bool projectExists(const NfProjectInfo& info);
        bool removeProjectFromDatabase(int64_t id);

        NfDatabase *m_db;
        NfScheduler* m_backgroundScheduler;
        NfUserTaskManager* m_userTaskManager;
        NfLibraryManager* m_libraryManager;
};

} // namespace NfCore

#endif // NF_PROJECTS_MANAGER_H
