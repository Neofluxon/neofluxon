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
        const auto status = archivePhotos(photos);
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
        notifyUpdated();

        for (const auto& photo : photos) {
                if (isCancelled())
                        return TaskStatus::Cancelled;

                if (m_options.deleteRejectedPhotos && photo.pickStatus() < 0) {
                        std::error_code ec;
                        std::filesystem::remove(photo.path(), ec);
                        if (ec) {
                                NF_LOG_ERROR("failed to delete rejected photo "
                                             << photo.path() << ": " << ec.message());
                                ++m_data.failedPhotos;
                                return TaskStatus::Failed;
                        }
                } else {
                        const auto status = archivePhoto(photo);
                        if (status != TaskStatus::Success) {
                                ++m_data.failedPhotos;
                                return status;
                        }
                }

                ++m_data.photoArchived;
                m_progressTimer.tick();
        }

        return TaskStatus::Success;
}

NfTask::TaskStatus NfArchiveProjectTask::archivePhoto(const NfPhoto& photo)
{
        auto archivedPhoto = photo;
        if (m_options.moveProjectFolder) {
                if (m_options.archivePath.empty())
                        return TaskStatus::Failed;

                std::error_code ec;
                const bool archivePathExists =
                        std::filesystem::exists(m_options.archivePath, ec);
                if (ec) {
                        NF_LOG_ERROR("failed to check archive directory "
                                     << m_options.archivePath << ": " << ec.message());
                        return TaskStatus::Failed;
                }
                if (!archivePathExists) {
                        std::filesystem::create_directories(m_options.archivePath, ec);
                        if (ec) {
                                NF_LOG_ERROR("failed to create archive directory "
                                             << m_options.archivePath << ": "
                                             << ec.message());
                                return TaskStatus::Failed;
                        }
                }

                const bool archivePathIsDirectory =
                        std::filesystem::is_directory(m_options.archivePath, ec);
                if (ec) {
                        NF_LOG_ERROR("failed to check archive directory "
                                     << m_options.archivePath << ": " << ec.message());
                        return TaskStatus::Failed;
                }
                if (!archivePathIsDirectory) {
                        NF_LOG_ERROR("archive path is not a directory: "
                                     << m_options.archivePath);
                        return TaskStatus::Failed;
                }

                const auto destination =
                        m_options.archivePath / photo.path().filename();
                if (destination != photo.path()
                    && !NfFileUtils::move(photo.path(),
                                           destination,
                                           ec,
                                           [this]() { return isCancelled(); })) {
                        if (ec == std::errc::operation_canceled)
                                return TaskStatus::Cancelled;
                        NF_LOG_ERROR("failed to move photo " << photo.path()
                                     << " to " << destination << ": " << ec.message());
                        return TaskStatus::Failed;
                }
                archivedPhoto = photo.clone(destination);
        }

        const auto library = m_libraryManager->getLibrary(m_options.libraryId);
        if (!library || !library->addPhoto(archivedPhoto))
                return TaskStatus::Failed;

        return TaskStatus::Success;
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
