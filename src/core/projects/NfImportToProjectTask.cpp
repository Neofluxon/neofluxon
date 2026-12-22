/**
 * File name: NfImportToProjectTask.cpp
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

#include "NfImportToProjectTask.h"
#include "NfImportMetadataUtils.h"
#include "NfPathScanner.h"
#include "NfFilesystemPhotoSource.h"
#include "NfProjectsManager.h"
#include "NfUserTaskManager.h"
#include "NfUserTaskData.h"
#include "NfPhoto.h"
#include "NfSettings.h"
#include "NfLogger.h"
#include "NfFileUtils.h"
#include "metadata/NfSidecar.h"

#include <chrono>
#include <utility>

namespace NfCore {

NfImportToProjectTask::NfImportToProjectTask(NfPhotoSource source,
                              NfProjectData project,
                              NfImportOptions options,
                              NfProjectsManager* projectsManager,
                              NfUserTaskManager* taskManager)
        : NfUserTask{taskManager}
        , m_source{std::move(source)}
        , m_project{std::move(project)}
        , m_options{std::move(options)}
        , m_projectsManager{projectsManager}
        , m_progressTimer{std::chrono::milliseconds{500},
                          [this]() { notifyUpdated(); }}
{
        if (const auto* source = std::get_if<NfFilesystemPhotoSource>(&m_source))
                m_data.sourceFolder = source->path();
}

NfImportToProjectTask::~NfImportToProjectTask() = default;

NfTask::TaskStatus NfImportToProjectTask::execute()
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
                case State::Importing:
                        importNextPhoto();
                        break;
                case State::Completed:
                        m_data.status = NfImportToProjectTaskData::Status::Completed;
                        notifyUpdated();
                        return TaskStatus::Success;
                case State::Failed:
                        m_data.status = NfImportToProjectTaskData::Status::Failed;
                        notifyUpdated();
                        return TaskStatus::Failed;
                case State::Cancelled:
                        m_data.status = NfImportToProjectTaskData::Status::Cancelled;
                        notifyUpdated();
                        return TaskStatus::Cancelled;
                }
        }
}

void NfImportToProjectTask::prepare()
{
        if (!m_projectsManager) {
                NF_LOG_ERROR("import task is missing a required projects manager");
                m_state = State::Failed;
                return;
        }

        const auto* source = std::get_if<NfFilesystemPhotoSource>(&m_source);
        if (!source) {
                NF_LOG_ERROR("unsupported photo source for project import");
                m_state = State::Failed;
                return;
        }

        NF_LOG_DEBUG("import folder: " << source->path());

        std::string settingsError;
        const auto setting = NfSettings::load(&settingsError);
        if (!settingsError.empty())
                NF_LOG_ERROR("can't load settings: " << settingsError);

        const std::vector<std::string> extensions(setting.selectedFormats.begin(),
                                                  setting.selectedFormats.end());
        if (extensions.empty()) {
                NF_LOG_DEBUG("no photo formats are enabled");
                m_state = State::Completed;
                return;
        }

        NfPathScanner scanner(source->path(),
                              extensions,
                              source->isRecursive());
        if (!scanner.scan([this]() { return isCancelled(); })) {
                m_state = isCancelled()
                        ? State::Cancelled
                        : State::Failed;
                return;
        }

        m_folders = scanner.paths();
        for (const auto& folder : m_folders)
                m_data.discoveredPhotos += folder.files.size();
        notifyUpdated();

        if (m_data.discoveredPhotos == 0) {
                NF_LOG_DEBUG("no photos found");
                m_state = State::Completed;
                return;
        }

        m_state = State::CreateDestination;
}

void NfImportToProjectTask::createDestination()
{
        m_originalsPath = m_project.path / "originals";
        std::error_code ec;
        if (!NfFileUtils::directoryExists(m_originalsPath, ec)) {
                if (ec) {
                        NF_LOG_ERROR("I/O error on: " << m_originalsPath
                                     << ": " << ec.message());
                        m_state = State::Failed;
                        return;
                }

                std::filesystem::create_directories(m_originalsPath, ec);
                if (ec) {
                        NF_LOG_ERROR("can't create project originals directory "
                                     << m_originalsPath
                                     << ": " << ec.message());
                        m_state = State::Failed;
                        return;
                }

                NF_LOG_DEBUG("project directory created: "
                             << m_originalsPath);
        } else {
                NF_LOG_DEBUG("project directory already exists: "
                             << m_originalsPath);
        }

        m_state = State::Importing;
}

void NfImportToProjectTask::importNextPhoto()
{
        while (m_folderIndex < m_folders.size()
               && m_photoIndex >= m_folders[m_folderIndex].files.size()) {
                m_folderIndex++;
                m_photoIndex = 0;
        }

        if (m_folderIndex == m_folders.size()) {
                NF_LOG_DEBUG("folder import finished: "
                             << m_data.sourceFolder);
                m_state = State::Completed;
                return;
        }

        const auto& folder = m_folders[m_folderIndex];
        const auto relativeFilename =
                NfFileUtils::pathFromUtf8(folder.files[m_photoIndex]);
        const auto srcFile = folder.folder / relativeFilename;
        const auto destFile = m_originalsPath / relativeFilename;
        m_photoIndex++;

        switch (importPhoto(srcFile, destFile)) {
        case TaskStatus::Success:
                m_data.importedPhotos++;
                m_progressTimer.tick();
                break;
        case TaskStatus::Failed:
                m_data.failedPhotos++;
                m_state = State::Failed;
                break;
        case TaskStatus::Cancelled:
                m_state = State::Cancelled;
                break;
        }
}

NfTask::TaskStatus
NfImportToProjectTask::copySidecar(
        const std::filesystem::path& sourcePhotoPath,
        const std::filesystem::path& copiedPhotoPath,
        std::filesystem::path& copiedSidecar)
{
        const NfSidecar sourceSidecar{sourcePhotoPath};
        std::error_code error;
        if (!NfFileUtils::fileExists(sourceSidecar.path(), error)) {
                if (error) {
                        NF_LOG_ERROR("can't check for XMP sidecar "
                                     << sourceSidecar.path() << ": "
                                     << error.message());
                        return TaskStatus::Failed;
                }
                return TaskStatus::Success;
        }

        const NfSidecar destinationSidecar{copiedPhotoPath};
        copiedSidecar = NfFileUtils::safeCopy(
                sourceSidecar.path(),
                destinationSidecar.path(),
                error,
                [this]() { return isCancelled(); });
        if (error == std::errc::operation_canceled)
                return TaskStatus::Cancelled;

        if (error || copiedSidecar.empty()) {
                NF_LOG_ERROR("error on copy sidecar "
                             << sourceSidecar.path() << " to "
                             << destinationSidecar.path() << ": "
                             << error.message());
                return TaskStatus::Failed;
        }

        if (copiedSidecar != destinationSidecar.path()) {
                NF_LOG_ERROR("copied XMP sidecar to unexpected path: "
                             << copiedSidecar);
                std::error_code cleanupError;
                std::filesystem::remove(copiedSidecar, cleanupError);
                if (cleanupError) {
                        NF_LOG_ERROR("can't remove unexpected XMP sidecar "
                                     << copiedSidecar << ": "
                                     << cleanupError.message());
                }
                copiedSidecar.clear();
                return TaskStatus::Failed;
        }

        return TaskStatus::Success;
}

NfTask::TaskStatus
NfImportToProjectTask::importPhoto(const std::filesystem::path& srcFile,
                                   const std::filesystem::path& destFile)
{
        if (srcFile.empty() || destFile.empty())
                return TaskStatus::Failed;

        std::filesystem::path copiedSidecar;
        auto cleanUp = [&](const std::filesystem::path &file) {
                std::error_code cleanupError;
                std::filesystem::remove(file, cleanupError);
                if (cleanupError) {
                        NF_LOG_ERROR("can't remove file: "
                                     << file << ": "
                                     << cleanupError.message());
                }
                if (!copiedSidecar.empty()) {
                        cleanupError.clear();
                        std::filesystem::remove(copiedSidecar, cleanupError);
                        if (cleanupError) {
                                NF_LOG_ERROR("can't remove file: "
                                             << copiedSidecar << ": "
                                             << cleanupError.message());
                        }
                }
        };

        std::error_code ec;
        const auto copiedFile = NfFileUtils::safeCopy(
                srcFile,
                destFile,
                ec,
                [this]() { return isCancelled(); });
        if (ec == std::errc::operation_canceled)
                return TaskStatus::Cancelled;

        if (ec || copiedFile.empty()) {
                NF_LOG_ERROR("error on copy source "
                             << srcFile << " to " << destFile
                             << ": " << ec.message());
                return TaskStatus::Failed;
        }

        if (isCancelled()) {
                cleanUp(copiedFile);
                return TaskStatus::Cancelled;
        }

        NF_LOG_DEBUG("file copied to project: "
                     << srcFile
                     << " to " << copiedFile);

        const auto sidecarStatus = copySidecar(srcFile,
                                               copiedFile,
                                               copiedSidecar);
        if (sidecarStatus == TaskStatus::Cancelled) {
                cleanUp(copiedFile);
                return sidecarStatus;
        }

        if (sidecarStatus != TaskStatus::Success) {
                NF_LOG_DEBUG("import photo without XMP sidecar: "
                             << srcFile);
        }

        if (isCancelled()) {
                cleanUp(copiedFile);
                return TaskStatus::Cancelled;
        }

        NfPhoto photo{copiedFile};
        if (!photo.loadSummary(false,
                               m_options.loadSidecars,
                               m_options.overwriteExistingMetadata)) {
                NF_LOG_ERROR("failed to load photo summary: "
                             << photo.path());
                cleanUp(photo.path());
                return TaskStatus::Failed;
        }

        if (isCancelled()) {
                cleanUp(photo.path());
                return TaskStatus::Cancelled;
        }

        auto metadata = metadataForImport(photo, m_options);
        applyImportOptions(photo, metadata, m_options);
        if (!writeImportSidecar(photo, m_options)) {
                cleanUp(photo.path());
                return TaskStatus::Failed;
        }

        if (!m_projectsManager->addPhotoToProject(m_project.id, photo)) {
                NF_LOG_ERROR("failed to add photo to project: "
                             << photo.path());
                cleanUp(photo.path());
                return TaskStatus::Failed;
        }

        if (!m_projectsManager->savePhotoIptcMetadata(
                    photo.id().value(),
                    metadata,
                    m_options.overwriteExistingMetadata,
                    replacesImportKeywords(m_options))) {
                return TaskStatus::Failed;
        }

        return TaskStatus::Success;
}

void NfImportToProjectTask::notifySubmitted()
{
        notifyTaskAdded(m_data);
}

void NfImportToProjectTask::notifyCanceled()
{
        // TODO: for now canceled is qualified as removed too
        // Implement cancel nofication for UI
        notifyRemoved();
}

void NfImportToProjectTask::notifyUpdated()
{
        notifyTaskUpdated(m_data);
}

void NfImportToProjectTask::notifyRemoved()
{
        notifyTaskRemoved();
}

} // namespace NfCore
