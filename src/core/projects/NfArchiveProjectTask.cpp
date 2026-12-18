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
                case State::RelocatingPhotos:
                        relocatePhotos();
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
        if (m_options.mode == NfArchiveProjectOptions::Mode::InPlace) {
                m_state = State::CopyFiles;
                return;
        }

        if (m_options.customProjectPath.empty() || m_project.path.empty()) {
                NF_LOG_ERROR("move mode requires source and destination paths");
                m_state = State::Failed;
                return;
        }

        std::error_code ec;
        m_sourcePath = NfFileUtils::absolutePath(m_project.path, ec);
        if (ec) {
                NF_LOG_ERROR("failed to resolve project path " << m_project.path
                             << ": " << ec.message());
                m_state = State::Failed;
                return;
        }

        if (!NfFileUtils::isDirectory(m_sourcePath, ec)) {
                NF_LOG_ERROR("project path is not an accessible directory: "
                             << m_sourcePath
                             << (ec ? ": " + ec.message() : ""));
                m_state = State::Failed;
                return;
        }

        const auto archiveRoot =
                NfFileUtils::absolutePath(m_options.customProjectPath, ec);
        if (ec) {
                NF_LOG_ERROR("failed to resolve archive path "
                             << m_options.customProjectPath
                             << ": " << ec.message());
                m_state = State::Failed;
                return;
        }

        const auto projectFolderName = m_sourcePath.filename();
        if (projectFolderName.empty()) {
                NF_LOG_ERROR("can't determine project folder name: "
                             << m_sourcePath);
                m_state = State::Failed;
                return;
        }

        m_destinationPath = (archiveRoot / projectFolderName).lexically_normal();
        if (NfFileUtils::isSamePath(m_destinationPath, m_sourcePath)
            || NfFileUtils::isSubPath(m_destinationPath, m_sourcePath)) {
                NF_LOG_ERROR("archive destination cannot be inside the project folder: "
                             << m_destinationPath);
                m_state = State::Failed;
                return;
        }

        std::filesystem::create_directories(archiveRoot, ec);
        if (ec) {
                NF_LOG_ERROR("can't create archive directory "
                             << archiveRoot
                             << ": " << ec.message());
                m_state = State::Failed;
                return;
        }

        // TODO: in the future there is no need to fial if it exist
        if (NfFileUtils::fileExists(m_destinationPath, ec)) {
                NF_LOG_ERROR("archive project destination already exists: "
                             << m_destinationPath);
                m_state = State::Failed;
                return;
        }

        if (ec) {
                NF_LOG_ERROR("can't check archive destination "
                             << m_destinationPath
                             << ": " << ec.message());
                m_state = State::Failed;
                return;
        }

        m_state = State::CopyFiles;
}

void NfArchiveProjectTask::copyFiles()
{
        if (m_options.mode == NfArchiveProjectOptions::Mode::InPlace) {
                m_state = State::VerifyFiles;
                return;
        }

        // TODO: avoid to copy event at this stage the rejected files
        std::error_code ec;
        if (!NfFileUtils::copyFolder(
                    m_sourcePath,
                    m_destinationPath,
                    ec,
                    [this]() { return isCancelled(); })) {
                NF_LOG_ERROR("failed to copy project folder "
                             << m_sourcePath << " to " << m_destinationPath
                             << ": " << ec.message());
                m_state = ec == std::errc::operation_canceled
                        ? State::Cancelled
                        : State::Failed;
                return;
        }

        m_destinationCreated = true;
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

        m_relocateIndex = 0;
        m_state = m_options.mode == NfArchiveProjectOptions::Mode::Move
                ? State::RelocatingPhotos
                : State::IndexiPickedPhotos;
}

std::filesystem::path
NfArchiveProjectTask::archivePhotoPath(const NfPhoto& photo) const
{
        std::error_code ec;
        const auto photoPath = NfFileUtils::absolutePath(photo.path(), ec);
        if (ec)
                return {};

        const auto relativePath = NfFileUtils::relativePath(photoPath, m_sourcePath);
        if (relativePath.empty())
                return {};

        return m_destinationPath / relativePath;
}

void NfArchiveProjectTask::relocatePhotos()
{
        if (m_relocateIndex == m_photos.size()) {
                m_state = State::IndexiPickedPhotos;
                return;
        }

        if (isCancelled()) {
                m_state = State::Cancelled;
                return;
        }

        auto& photo = m_photos[m_relocateIndex];
        const auto archivedPath = archivePhotoPath(photo);
        if (archivedPath.empty()) {
                NF_LOG_ERROR("can't determine archived photo path for "
                             << photo.path());
                m_state = State::Failed;
                return;
        }

        // This updates the image path and the photo ID (also in the DB)
        // to new file location.
        auto relocatedPhoto = photo.relocate(archivedPath);
        if (!m_projectsManager->relocatePhoto(photo.id(), relocatedPhoto)) {
                m_state = State::Failed;
                return;
        }

        photo = std::move(relocatedPhoto);
        m_archiveReferencesMovedFiles = true;
        ++m_relocateIndex;
        m_progressTimer.tick();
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

        const auto projectPath =
                m_options.mode == NfArchiveProjectOptions::Mode::InPlace
                ? m_project.path
                : m_destinationPath;

        if (projectPath.empty() || !library->addFolder(projectPath)) {
                NF_LOG_ERROR("failed to register archived project folder in library: "
                             << projectPath);
                m_state = State::Failed;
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
        NfProjectInfo info{.name = m_project.name,
                           .description = m_project.description,
                           .path = m_destinationPath,
                           .status = NfProjectStatus::Archived};
        const auto updatedProject = m_projectsManager->updateProject(m_project.id,
                                                                     std::move(info));
        if (!updatedProject) {
                NF_LOG_ERROR("failed to update archived project path: "
                             << m_destinationPath);
                m_state = State::Failed;
                return;
        }

        m_project = *updatedProject;

        if (m_options.mode == NfArchiveProjectOptions::Mode::Move)
                m_projectPathUpdated = true;

        m_libraryManager->notifyLibraryTreeUpdated();
        m_state = State::Cleanup;
}

void NfArchiveProjectTask::cleanup()
{
        if (m_destinationCreated
            && !m_archiveReferencesMovedFiles
            && !m_projectPathUpdated
            m_options.mode == NfArchiveProjectOptions::Mode::Move) {
                std::error_code ec;
                std::filesystem::remove_all(m_sourcePath, ec);
                if (ec) {
                        NF_LOG_ERROR("failed to clean up original project folder "
                                     << m_sourcePath << ": " << ec.message());
                        m_state = State::Failed;
                        return;
                }
        }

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

void NfArchiveProjectTask::fail()
{
        if (m_destinationCreated
            && !m_archiveReferencesMovedFiles
            && !m_projectPathUpdated) {
                std::error_code ec;
                std::filesystem::remove_all(m_destinationPath, ec);
                if (ec) {
                        NF_LOG_ERROR("failed to remove incomplete archive folder "
                                     << m_destinationPath << ": " << ec.message());
                }
        }
}

void NfArchiveProjectTask::cancelTask()
{
        if (m_destinationCreated
            && !m_archiveReferencesMovedFiles
            && !m_projectPathUpdated) {
                std::error_code ec;
                std::filesystem::remove_all(m_destinationPath, ec);
                if (ec) {
                        NF_LOG_ERROR("failed to remove cancelled archive folder "
                                     << m_destinationPath << ": " << ec.message());
                }
        }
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
