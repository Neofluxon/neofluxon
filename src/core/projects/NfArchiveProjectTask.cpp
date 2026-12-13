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
#include "NfFilesystemPhotoSource.h"
#include "NfProjectsManager.h"
#include "NfUserTaskManager.h"
#include "NfUserTaskData.h"
#include "NfPhoto.h"
#include "NfSettings.h"
#include "NfLogger.h"
#include "NfFileUtils.h"

#include <chrono>
#include <utility>

namespace NfCore {

NfArchiveProjectTask::NfArchiveProjectTask(NfProjectData project,
                                           int64_t libraryId,
                                           NfProjectsManager* projectsManager,
                                           NfLibraryManager* libraryManager,
                                           NfUserTaskManager* taskManager)
        : NfUserTask{taskManager}
        , m_project{std::move(project)}
        , m_libraryId{libraryId}
        , m_projectsManager{projectsManager}
        , m_libraryManager{libraryManager}
        , m_progressTimer{std::chrono::milliseconds{500},
                          [this]() { notifyUpdated(); }}
{
}

NfArchiveProjectTask::~NfArchiveProjectTask() = default;

NfTask::TaskStatus NfArchiveProjectTask::execute()
{
        m_data.status = NfArchiveProjectTaskData::Status::Archiving;
        const auto library = m_libraryManager->getLibrary(m_libraryId);
        if (!library) {
                m_data.status = NfArchiveProjectTaskData::Status::Failed;
                notifyUpdated();
                return TaskStatus::Failed;
        }

        NfPhotoFilter filter;
        filter.pickFlag = NfPhoto::PhotoFlags::Pick |
                          NfPhoto::PhotoFlags::Unpick;
        NfProjectQuery query {
                .projectId = m_project.id;
                .filter = filter;
        };

        auto finalUpdate = [](TaskStatus status) {
                switch (status) {
                case TaskStatus::Success:
                        m_data.status = Status::Completed;
                        break;
                case TaskStatus::Failed:
                        m_data.status = Status::Failed;
                        break;
                case TaskStatus::Cancelled:
                        m_data.status = Status::Cancelled;
                        break;
                }

                notifyUpdated();
        }

        const auto photos = getPhotos();
        const auto status = archivePhotos(std::move(photos));
        if (status != TaskStatus::Success) {
                finalUpdate(status);
                return status;
        }

        const auto status = cleaupProject();
        if (status != TaskStatus::Success) {
                finalUpdate(status);
                return status;
        }

        return status;
}

NfTask::TaskStatus NfArchiveProjectTask::archivePhotos(std::vector<NfPhoto> photos)
{
        if (isCanceled())
                return NfTask::TaskStatus::Cancelled;

        if (photos.empty()) {
                cancel();
                return NfTask::TaskStatus::Cancelled;
        }

        m_data.photosToArchive = photos.size();
        notifyUpdated();

        for (const auto& photo: photos) {
                auto status = archivePhoto(photo);
                if (status != NfTask::TaskStatus::Success)
                        return status;
                m_data.photoArchived++;
                m_progressTimer.tick();
        }

        return NfTask::TaskStatus::Success;
}

NfTask::TaskStatus NfArchiveProjectTask::archivePhotos(const NfPhoto &photo)
{
        if (m_archiveOptions.movePhotos
            && m_archiveOptions.movePath != photo.path) {
                std::error_code ec;
                auto moved = FileUtils::move(photo.path,
                                             m_archiveOptions.movePath,
                                             ec,
                                             [this]() { return isCancelled(); });
                if (ec == std::errc::operation_canceled)
                        return NfTask::TaskStatus::Cancelled;

                if (ec || !moved) {
                        NF_LOG_ERROR("error on moving file: " << photo.path
                                     << " to " << m_archiveOptions.movePath
                                     << " : " << ec.message());
                        return NfTask::TaskStatus::Failed;
                }
        }

        auto movedPhoto = photo.clone(m_archiveOptions.movePath / photo.path().filename());
        if (!m_library->addPhoto(movedPhoto))
                return NfTask::TaskStatus::Failed;

        return NfTask::TaskStatus::Success;
}


NfTask::TaskStatus NfArchiveProjectTask::cleaUpProject()
{
        return cleaupRejectedPhotos();
}

void NfArchiveProjectTask::notifySubmitted()
{
        notifyTaskAdded(m_data);
}

void NfArchiveProjectTask::notifyCanceled()
{
        // TODO: for now canceled is qualified as removed too
        // Implement cancel nofication for UI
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
