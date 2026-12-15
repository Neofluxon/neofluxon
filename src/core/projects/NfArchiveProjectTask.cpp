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

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <ranges>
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
        while (true) {
                if (isCancelled()
                    && m_state != State::Completed
                    && m_state != State::Failed
                    && m_state != State::Cancelled) {
                        m_state = State::Cancelled;
                }

                switch (m_state) {
                case State::Initial:
                        m_state = State::Preparing;
                        break;
                case State::Preparing:
                        prepare();
                        break;
                case State::CreateDestination:
                        createDestination();
                        break;
                case State::CopyFiles:
                        copyFiles();
                        break;
                case State::VerifyFiles:
                        verifyFiles();
                        break;
                case State::IndexiPickedPhotos:
                        indexPickedPhotos();
                        break;
                case State::UnindexRejectedPhotos:
                        unindexRejectedPhotos();
                        break;
                case State::RemoveRejectedFiles:
                        removeRejectedFiles();
                        break;
                case State::UpdatingProject:
                        updateProject();
                        break;
                case State::Cleanup:
                        cleanup();
                        break;
                case State::RollingBack:
                        rollback();
                        break;
                case State::Recovering:
                        recover();
                        break;
                case State::Completed:
                        complete();
                        m_data.status = NfArchiveProjectTaskData::Status::Completed;
                        notifyUpdated();
                        return TaskStatus::Success;
                case State::Failed:
                        fail();
                        m_data.status = NfArchiveProjectTaskData::Status::Failed;
                        notifyUpdated();
                        return TaskStatus::Failed;
                case State::Cancelled:
                        cancelTask();
                        m_data.status = NfArchiveProjectTaskData::Status::Cancelled;
                        notifyUpdated();
                        return TaskStatus::Cancelled;
                }
        }
}

void NfArchiveProjectTask::prepare()
{
        if (!m_projectsManager || !m_libraryManager) {
                NF_LOG_ERROR("archive task is missing a required manager");
                m_state = State::Failed;
                return;
        }

        m_photos = m_projectsManager->queryPhotos(
                NfProjectQuery{.projectId = m_project.id});
        m_data.photosToArchive = static_cast<uint64_t>(std::count_if(
                m_photos.begin(), m_photos.end(),
                [](const NfPhoto& photo) { return photo.pickStatus() >= 0; }));
        m_data.photoRejected = static_cast<uint64_t>(std::count_if(
                m_photos.begin(), m_photos.end(),
                [](const NfPhoto& photo) { return photo.pickStatus() < 0; }));
        notifyUpdated();

        m_state = State::CreateDestination;
}

void NfArchiveProjectTask::createDestination()
{
        if (m_options.mode != NfArchiveProjectOptions::Mode::InPlace) {
                NF_LOG_ERROR("move mode is not implemented");
                m_state = State::Failed;
                return;
        }

        m_state = State::CopyFiles;
}

void NfArchiveProjectTask::copyFiles()
{
        // In-place archiving leaves photo files at their current paths.
        m_state = State::VerifyFiles;
}

void NfArchiveProjectTask::verifyFiles()
{
        for (const auto& photo : m_photos) {
                if (isCancelled()) {
                        m_state = State::Cancelled;
                        return;
                }

                std::error_code ec;
                if (!NfFileUtils::fileExists(photo.path(), ec)) {
                        if (ec) {
                                NF_LOG_ERROR("failed to verify project photo "
                                             << photo.path() << ": "
                                             << ec.message());
                        } else {
                                NF_LOG_ERROR("project photo is missing or inaccessible: "
                                             << photo.path());
                        }
                        m_state = State::Failed;
                        return;
                }
        }

        m_state = State::IndexiPickedPhotos;
}

void NfArchiveProjectTask::indexPickedPhotos()
{
        auto library = m_libraryManager->getLibrary(m_options.libraryId);
        if (!library) {
                NF_LOG_ERROR("archive destination library does not exist: "
                             << m_options.libraryId);
                m_state = State::Failed;
                return;
        }

        if (isCancelled()) {
                m_state = State::Cancelled;
                return;
        }

        const auto isPickedPhoto = [](const NfPhoto& photo) {
                return photo.pickStatus() >= 0;
        };

        auto pickedPhotosView = m_photos | std::views::filter(isPickedPhoto);

        for (const auto& photo : pickedPhotosView) {
                if (isCancelled()) {
                        m_state = State::Cancelled;
                        return;
                }

                if (!library->addPhoto(photo)) {
                        NF_LOG_ERROR("failed to register picked project photo in library: "
                                     << photo.path());
                        m_state = State::Failed;
                        return;
                }

                m_data.photoArchived++;
                m_progressTimer.tick();
        }

        notifyUpdated();

        m_state = State::UnindexRejectedPhotos;
}

void NfArchiveProjectTask::unindexRejectedPhotos()
{
        const auto isRejectedPhoto = [](const NfPhoto& photo) {
                return photo.pickStatus() < 0;
        };
        auto rejectedPhotosView = m_photos | std::views::filter(isRejectedPhoto);
        for (const auto& photo : rejectedPhotosView) {
                if (isCancelled()) {
                        m_state = State::Cancelled;
                        return;
                }
                if (!m_projectsManager->removePhotoFromProject(m_project.id,
                                                               photo.id())) {
                        m_state = State::Failed;
                        return;
                }
        }

        m_state = State::RemoveRejectedFiles;
}

void NfArchiveProjectTask::removeRejectedFiles()
{
        if (m_options.deleteRejectedPhotos) {
                const auto isRejectedPhoto = [](const NfPhoto& photo) {
                        return photo.pickStatus() < 0;
                };
                auto rejectedPhotosView = m_photos
                        | std::views::filter(isRejectedPhoto);
                for (const auto& photo : rejectedPhotosView) {
                        if (isCancelled()) {
                                m_state = State::Cancelled;
                                return;
                        }

                        std::error_code ec;
                        if (!std::filesystem::remove(photo.path(), ec) || ec) {
                                NF_LOG_ERROR("failed to remove rejected photo "
                                             << photo.path()
                                             << (ec ? ": " + ec.message() : ""));
                                m_state = State::Failed;
                                return;
                        }
                }
        }

        m_state = State::UpdatingProject;
}

void NfArchiveProjectTask::updateProject()
{
        m_state = State::Cleanup;
}

void NfArchiveProjectTask::cleanup()
{
        m_state = State::Completed;
}

void NfArchiveProjectTask::rollback()
{
        m_state = State::Recovering;
}

void NfArchiveProjectTask::recover()
{
        m_state = State::Failed;
}

void NfArchiveProjectTask::complete() {}

void NfArchiveProjectTask::fail() {}

void NfArchiveProjectTask::cancelTask() {}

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
