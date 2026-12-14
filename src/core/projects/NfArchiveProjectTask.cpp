/**
 * File name: NfArchiveProjectTask.cpp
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

#include "NfArchiveProjectTask.h"
#include "NfFileUtils.h"
#include "NfLibrary.h"
#include "NfLibraryManager.h"
#include "NfLogger.h"
#include "NfProjectQuery.h"
#include "NfProjectsManager.h"
#include "NfUserTaskData.h"

#include <chrono>
#include <filesystem>
#include <system_error>
#include <utility>

namespace NfCore {

NfArchiveProjectTask::NfArchiveProjectTask(NfProjectData project,
                                           NfArchiveProjectOptions options,
                                           NfProjectsManager* projectsManager,
                                           NfLibraryManager* libraryManager,
                                           NfUserTaskManager* taskManager)
        : NfUserTask{taskManager}
        , m_project{std::move(project)}
        , m_options{std::move(options)}
        , m_projectsManager{projectsManager}
        , m_libraryManager{libraryManager}
        , m_progressTimer{std::chrono::milliseconds{500},
                          [this]() { notifyUpdated(); }}
{
        m_data.sourceFolder = m_project.path;
}

NfArchiveProjectTask::~NfArchiveProjectTask() = default;

NfTask::TaskStatus NfArchiveProjectTask::execute()
{
        m_data.status = NfArchiveProjectTaskData::Status::Archiving;
        const auto library = m_libraryManager->getLibrary(m_options.libraryId);
        if (!library) {
                m_data.status = NfArchiveProjectTaskData::Status::Failed;
                notifyUpdated();
                return TaskStatus::Failed;
        }

        const auto photos = m_projectsManager->queryPhotos(
                NfProjectQuery{.projectId = m_project.id});

        auto status = archivePhotos(photos);
        if (status != TaskStatus::Success && !rollback())
                status = TaskStatus::Failed;

        switch (status) {
        case TaskStatus::Success:
                m_data.status = NfArchiveProjectTaskData::Status::Completed;
                break;
        case TaskStatus::Failed:
                m_data.status = NfArchiveProjectTaskData::Status::Failed;
                break;
        case TaskStatus::Cancelled:
                m_data.status = NfArchiveProjectTaskData::Status::Cancelled;
                break;
        }

        notifyUpdated();

        return status;
}

NfTask::TaskStatus
NfArchiveProjectTask::archivePhotos(const std::vector<NfPhoto>& photos)
{
        m_data.photosToArchive = photos.size();
        if (m_data.photosToArchive == 0) {
                cancel();
                return TaskStatus::Cancelled;
        }

        /*auto projectDirectory = m_project.path;
        if (!m_options.customProjectPath.empty()) {
                projectDirectory = m_options.customProjectPath;
                auto status = createProjectFolders(projectDirectory);
                if (status != TaskStatus::Success)
                        return status;
                        }*/

        notifyUpdated();

        const auto photosToArchive = photos | std::views::filter(
        [this](const NfPhoto& photo) {
                return !m_options.deleteRejectedPhotos || photo.pickStatus() >= 0;
        });

        for (const auto& photo : photosToArchive) {
                if (isCancelled())
                        return TaskStatus::Cancelled;

                const auto status = archivePhoto(photo, projectDirectory);
                if (status != TaskStatus::Success)
                        return status;

                m_data.photoArchived++;
                m_progressTimer.tick();
        }

        return TaskStatus::Success;
}

NfTask::TaskStatus
NfArchiveProjectTask::archivePhoto(const NfPhoto& photo,
                                   const std::filesystem::path &projectDirectory)
{
        auto archivedPhoto = photo;
        const auto destFile = projectDirectory
                / std::filesystem::path("originals")
                / photo.path().filename();
        std::error_code ec;
        if (!NfFileUtils::samePath(destFile, photo.path())) {
                auto copied = NfFileUtils::safeCopy(photo.path(),
                                                    destFile,
                                                    ec,
                                                    [this]() { return isCancelled(); })) {
                if (ec == std::errc::operation_canceled)
                        return TaskStatus::Cancelled;

                if (ec || !copied) {
                        NF_LOG_ERROR("failed to copy photo " << photo.path()
                                     << " to " << destFile
                                     << ": " << ec.message());
                        return TaskStatus::Failed;
                }

                // Clone photo, keep all proprierties,
                // updates only the path and photo id.
                archivedPhoto = photo.clone(destFile);
        }

        const auto library = m_libraryManager->getLibrary(m_options.libraryId);
        if (!library || !library->addPhoto(archivedPhoto))
                return TaskStatus::Failed;

        return TaskStatus::Success;
}

NfTask::TaskStatus
NfArchiveProjectTask::createProjectFolder(const std::filesystem::path &projectDirectory)
{

        if (NfFileUtils::samePath(m_projectDirectory, m_project.path))
                return TaskStatus::Success;

        const auto originalsPath = projectDirectory / std::filesystem::path("originals");
        std::error_code ec;
        std::filesystem::create_directories(originalsPath, ec);
        if (ec) {
                NF_LOG_ERROR("failed to create project originals path: "
                             << originalsPath
                             << ": " << ec.message());
                return TaskStatus::Failed;
        }

        return TaskStatus::Success;
}

bool NfArchiveProjectTask::rollback()
{
        m_data.status = NfArchiveProjectTaskData::Status::RollingBack;
        const auto library = m_libraryManager->getLibrary(m_options.libraryId);
        if (!library)
                return false;

        for (const auto& photoId : m_archivedPhotos) {
                std::error_code ec;

                // Remove the newly indexed photo.
                if (!library->removePhoto(photoId)) {
                        NF_LOG_ERROR("failed remove photo from the database");
                        return false;
                }
        }

        if (!NfFileUtils::samePath(m_projectDirectory, m_project.path)) {
                std::error_code ec;
                std::filesystem::remove_all(m_projectDirectory, ec);
                if (ec) {
                        NF_LOG_ERROR("failed to remove project directory "
                                     << m_project.path << ": " << ec.message());
                        return false;
                }
        }

        return true;
}

void NfArchiveProjectTask::notifySubmitted()
{
        notifyTaskAdded(m_data);
}

void NfArchiveProjectTask::notifyCanceled()
{
        notifyRemoved();
}

void NfArchiveProjectTask::notifyUpdated()
{
        notifyTaskUpdated(m_data);
}

void NfArchiveProjectTask::notifyRemoved()
{
        notifyTaskRemoved();
}

} // namespace NfCore
