/**
 * File name: NfProjectsManager.cpp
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

#include "NfProjectsManager.h"
#include "metadata/NfPhotoMetadata.h"
#include "NfDatabase.h"
#include "NfPhoto.h"
#include "NfProjectQuery.h"
#include "NfImportToProjectTask.h"
#include "NfArchiveProjectTask.h"
#include "NfRemoveProjectTask.h"
#include "NfLibraryManager.h"
#include "NfScheduler.h"
#include "NfUserTaskManager.h"
#include "NfLogger.h"

#include <fstream>

namespace NfCore {

NfProjectsManager::NfProjectsManager(NfDatabase *db,
                                     NfScheduler* backgroundScheduler,
                                     NfUserTaskManager* userTaskManager,
                                     NfLibraryManager* libraryManager)
        : m_db{db}
        , m_backgroundScheduler{backgroundScheduler}
        , m_userTaskManager{userTaskManager}
        , m_libraryManager{libraryManager}
{
}

std::optional<NfProjectData>
NfProjectsManager::getProject(int64_t id) const
{
        using Mode = NfDatabase::Transaction::Mode;
        NfDatabase::Transaction tx(m_db, Mode::LockOnly);
        return m_db->getProjectById(id);
}

std::vector<NfProjectData>
NfProjectsManager::getProjects() const
{
        using Mode = NfDatabase::Transaction::Mode;
        NfDatabase::Transaction tx(m_db, Mode::LockOnly);
        return m_db->getProjects();
}

std::optional<NfProjectData>
NfProjectsManager::addProject(NfProjectInfo info,
                              NfErrorCode &ec)
{
        if (projectExists(info)) {
                ec = NfErrorCode::ProjectExists;
                return std::nullopt;
        }

        if (!createProjectPath(info)) {
                NF_LOG_ERROR("can't create project path: "
                             << info.path);
                ec = NfErrorCode::CreatePathError;
                return std::nullopt;
        }

        NfDatabase::Transaction tx(m_db);
        auto project = m_db->addProject(std::move(info));
        if (!project || project->id < 0) {
                NF_LOG_ERROR("can't add project: " << info.name);
                ec = NfErrorCode::DbError;
                return std::nullopt;
        }

        tx.commit();

        ec = NfErrorCode::NoError;

        return project;
}

std::optional<NfProjectData>
NfProjectsManager::updateProject(uint64_t id, NfCore::NfProjectInfo info)
{
        NfDatabase::Transaction tx(m_db);
        auto project = m_db->updateProject(id, std::move(info));
        if (!project || project->id < 0) {
                NF_LOG_ERROR("can't update project [id = " << id << "]: "
                             << info.name);
                return std::nullopt;
        }

        tx.commit();

        return project;
}

std::optional<NfProjectData>
NfProjectsManager::renameProject(uint64_t id, const std::string& name)
{
        NfDatabase::Transaction tx(m_db);
        auto project = m_db->renameProject(id, name);
        if (!project || project->id < 0) {
                NF_LOG_ERROR("can't rename project [id = " << id << "]");
                return std::nullopt;
        }

        tx.commit();
        return project;
}

void NfProjectsManager::removeProject(int64_t id,
                                      NfRemoveProjectFolderAction folderAction,
                                      std::function<void(bool)> completion)
{
        auto project = getProject(id);
        if (!project) {
                NF_LOG_ERROR("project doesn't exist, id = " << id);
                if (completion)
                        completion(false);
                return;
        }

        if (project->status == NfProjectStatus::Archived) {
                NF_LOG_ERROR("cannot remove archived project: " << id);
                if (completion)
                        completion(false);
                return;
        }

        if (!removeProjectFromDatabase(id)) {
                NF_LOG_ERROR("failed to remove project from database: " << id);
                if (completion)
                        completion(false);
                return;
        }

        if (completion)
                completion(true);

        auto task = std::make_unique<NfRemoveProjectTask>(std::move(*project),
                                                          folderAction,
                                                          m_userTaskManager);
        task->setResult([](NfTask* result, NfTask::TaskStatus status) {
                auto* removeTask = dynamic_cast<NfRemoveProjectTask*>(result);
                if (!removeTask) {
                        NF_LOG_ERROR("not a remove project task");
                        return;
                }

                if (status != NfTask::TaskStatus::Success) {
                        NF_LOG_ERROR("remove project task failed");
                } else {
                        removeTask->notifyRemoved();
                }
        });

        task->notifySubmitted();
        m_backgroundScheduler->submit(std::move(task));
        NF_LOG_DEBUG("remove project task submitted for project ID: " << id);
}

bool NfProjectsManager::removeProjectFromDatabase(int64_t id)
{
        if (id <= 0) {
                NF_LOG_ERROR("invalid project ID for removal: " << id);
                return false;
        }

        NfDatabase::Transaction tx(m_db);
        if (!m_db->removeProject(static_cast<uint64_t>(id)))
                return false;

        tx.commit();
        return true;
}

std::vector<NfPhoto>
NfProjectsManager::queryPhotos(const NfProjectQuery &query) const
{
        if (query.projectId <= 0)
                return {};

        using Mode = NfDatabase::Transaction::Mode;
        NfDatabase::Transaction tx(m_db, Mode::LockOnly);
        const auto imageRecords = m_db->getProjectImages(query.projectId);

        std::vector<NfPhoto> photos;
        photos.reserve(imageRecords.size());
        for (const auto& record : imageRecords) {
                NfPhoto photo(record.path);
                if (!photo.id().isValid())
                        continue;

                photo.setName(record.name);
                photo.setSizeOnDisk(record.sizeOnDisk);
                photo.setFormat(record.format);
                photo.setDateTaken(record.dateTaken);
                photo.setFavorite(record.favorite);
                photo.setRating(record.rating);
                photo.setPickStatus(record.pickStatus);
                photos.push_back(std::move(photo));
        }

        return photos;
}

bool NfProjectsManager::createProjectPath(const NfProjectInfo& info)
{
        std::error_code ec;

        std::filesystem::create_directories(info.path, ec);
        if (ec) {
                NF_LOG_ERROR("Can't create project directory " << info.path
                             << ": " << ec.message());
                return false;
        }

        const auto markerPath = info.path
                / ("." + std::string(NEOFLUXON_APP_NAME) + "-project");
        std::ofstream marker(markerPath);
        if (!marker) {
                NF_LOG_ERROR("Can't create project marker file "
                             << markerPath);
                std::filesystem::remove_all(info.path, ec);
                if (ec) {
                        NF_LOG_ERROR("Can't remove incomplete project directory "
                                     << info.path << ": " << ec.message());
                }

                return false;
        }

        return true;
}

bool NfProjectsManager::projectExists(const NfProjectInfo& info)
{
        using Mode = NfDatabase::Transaction::Mode;
        NfDatabase::Transaction tx(m_db, Mode::LockOnly);
        return m_db->getProjectByName(info.name) != std::nullopt;
}

void NfProjectsManager::archiveProject(uint64_t projectId,
                                      NfArchiveProjectOptions options)
{
        auto project = getProject(projectId);
        if (!project) {
                NF_LOG_ERROR("project doesn't exist, id = " << projectId);
                return;
        }

        auto task = std::make_unique<NfArchiveProjectTask>(std::move(*project),
                                                           std::move(options),
                                                           this,
                                                           m_libraryManager,
                                                           m_userTaskManager);
        task->setResult([this](NfTask* result, NfTask::TaskStatus status) {
                auto* archiveTask = dynamic_cast<NfArchiveProjectTask*>(result);
                if (!archiveTask) {
                        NF_LOG_ERROR("not an archive project task");
                        return;
                }

                if (status != NfTask::TaskStatus::Success)
                        NF_LOG_ERROR("archive project task failed");
                archiveTask->notifyRemoved();
        });

        task->notifySubmitted();
        m_backgroundScheduler->submit(std::move(task));
        NF_LOG_DEBUG("archive project task submitted for project ID: " << projectId);
}

void NfProjectsManager::importSource(uint64_t projectId,
                                     const NfPhotoSource& source,
                                     NfImportOptions options)
{
        auto project = getProject(projectId);
        if (!project) {
                NF_LOG_ERROR("project doesn't exist, id = " << projectId);
                return;
        }

        auto task = std::make_unique<NfImportToProjectTask>(source,
                                                            std::move(*project),
                                                            std::move(options),
                                                            this,
                                                            m_userTaskManager);
        task->setResult([this](NfTask* result, NfTask::TaskStatus status) {
                auto* importTask = dynamic_cast<NfImportToProjectTask*>(result);
                if (!importTask) {
                        NF_LOG_ERROR("not an import folder task");
                        return;
                }

                if (status != NfTask::TaskStatus::Success) {
                        NF_LOG_ERROR("import to project task failed");
                        importTask->notifyRemoved();
                        return;
                }

                importTask->notifyRemoved();

                NF_LOG_DEBUG("import to project task finished");
        });

        task->notifySubmitted();
        m_backgroundScheduler->submit(std::move(task));

        NF_LOG_DEBUG("import to project task submitted for project ID : "
                     << projectId);
}

bool NfProjectsManager::savePhotoIptcMetadata(
        std::uint64_t photoId,
        const NfPhotoMetadata& metadata,
        bool overwriteExisting,
        bool replaceKeywords)
{
        NfDatabase::Transaction tx(m_db);
        if (!m_db->saveImageIptcMetadata(
                    photoId, metadata, overwriteExisting, replaceKeywords)) {
                NF_LOG_ERROR("failed to save IPTC metadata for photo id: "
                             << photoId);
                return false;
        }
        tx.commit();
        return true;
}

bool NfProjectsManager::addPhotoToProject(int64_t projectId,
                                          const NfPhoto& photo)
{
        if (!photo.isValid()) {
                NF_LOG_ERROR("cannot add invalid photo to project: " << photo.path());
                return false;
        }

        NfDatabase::Transaction tx(m_db);
        const auto folderId = m_db->addFolder(photo.path().parent_path());
        if (folderId < 0) {
                NF_LOG_ERROR("failed to add photo folder: "
                             << photo.path().parent_path());
                return false;
        }

        int64_t cameraId = -1;
        if (!photo.cameraMaker().empty()) {
                cameraId = m_db->addCamera(photo.cameraMaker(), photo.cameraModel());
                if (cameraId < 0) {
                        NF_LOG_ERROR("failed to add camera details for photo: "
                                     << photo.path());
                        return false;
                }
        }

        int64_t lensId = -1;
        if (!photo.lens().empty()) {
                lensId = m_db->addLens(photo.lens());
                if (lensId < 0) {
                        NF_LOG_ERROR("failed to add lens details for photo: "
                                     << photo.path());
                        return false;
                }
        }

        const auto imageId = m_db->addImage(photo.id().value(),
                                            folderId,
                                            photo.name(),
                                            photo.format(),
                                            photo.sizeOnDisk(),
                                            photo.dateTaken().time_since_epoch().count(),
                                            cameraId,
                                            lensId,
                                            photo.isFavorite(),
                                            photo.rating());
        if (imageId < 0 || !m_db->addImageToProject(projectId, imageId)) {
                NF_LOG_ERROR("failed to register photo in project: " << photo.path());
                return false;
        }

        tx.commit();
        return true;
}

bool NfProjectsManager::relocatePhoto(const NfPhotoId& sourcePhotoId,
                                      const NfPhoto& destinationPhoto)
{
        NfDatabase::Transaction tx(m_db);
        if (!m_db->relocatePhoto(sourcePhotoId, destinationPhoto)) {
                NF_LOG_ERROR("failed to relocate photo: "
                             << destinationPhoto.path());
                return false;
        }

        tx.commit();
        return true;
}

bool NfProjectsManager::setPhotosFavorite(int64_t projectId,
                                          std::vector<NfPhotoId> photoIds,
                                          bool favorite)
{
        NF_LOG_DEBUG("set photos favorite ["
                     << favorite
                     << "] for project: "   << projectId);

        NfDatabase::Transaction tx(m_db);
        auto ids = m_db->validateProjectPhotoIds(projectId, photoIds);
        if (ids.empty()) {
                NF_LOG_ERROR("no ids belong to projectId: "   << projectId);
                return false;
        }

        if (!m_db->setImagesFavorite(ids, favorite)) {
                NF_LOG_ERROR("Failed to set favorite photos for project id: "
                             << projectId);
                return false;
        }

        tx.commit();

        return true;
}

bool NfProjectsManager::setPhotosRating(int64_t projectId,
                                        std::vector<NfPhotoId> photoIds,
                                        int rating)
{
        NF_LOG_DEBUG("set photos favorite ["
                     << rating
                     << "] for project: "   << projectId);

        NfDatabase::Transaction tx(m_db);
        auto ids = m_db->validateProjectPhotoIds(projectId, photoIds);
        if (ids.empty()) {
                NF_LOG_ERROR("no ids belong to projectId: " << projectId);
                return false;
        }

        if (!m_db->setImagesRating(ids, rating)) {
                NF_LOG_ERROR("Failed to set photos rating for project id: "
                             << projectId);
                return false;
        }

        tx.commit();

        return true;
}

bool NfProjectsManager::setPhotosPickStatus(int64_t projectId,
                                            std::vector<NfPhotoId> photoIds,
                                            int pickStatus)
{
        NF_LOG_DEBUG("set photos pick status ["
                     << pickStatus
                     << "] for project: " << projectId);

        NfDatabase::Transaction tx(m_db);
        if (!m_db->setImagesPickStatus(projectId, photoIds, pickStatus)) {
                NF_LOG_ERROR("Failed to set photos pick status for project id: "
                             << projectId);
                return false;
        }

        tx.commit();
        return true;
}

bool NfProjectsManager::removePhotoFromProject(int64_t projectId,
                                               const NfPhotoId& photoId)
{
        NfDatabase::Transaction tx(m_db);
        if (!m_db->removeImageFromProject(projectId, photoId)) {
                NF_LOG_ERROR("failed to remove photo from project id: "
                             << projectId);
                return false;
        }

        tx.commit();
        return true;
}

} // namespace NfCore
