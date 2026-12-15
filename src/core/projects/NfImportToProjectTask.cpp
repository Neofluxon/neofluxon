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
#include "NfPathScanner.h"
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

NfImportToProjectTask::NfImportToProjectTask(NfPhotoSource source,
                              NfProjectData project,
                              NfProjectsManager* projectsManager,
                              NfUserTaskManager* taskManager)
        : NfUserTask{taskManager}
        , m_source{std::move(source)}
        , m_project{std::move(project)}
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
        if (const auto* fs = std::get_if<NfFilesystemPhotoSource>(&m_source))
                return importFromFileSystem(*fs);

        m_data.status = NfImportToProjectTaskData::Status::Failed;
        notifyUpdated();

        return TaskStatus::Failed;
}

NfTask::TaskStatus
NfImportToProjectTask::importFromFileSystem(const NfFilesystemPhotoSource& source)
{
        const auto result = importFolder(source.path(), source.isRecursive());
        switch (result) {
        case TaskStatus::Success:
                m_data.status = NfImportToProjectTaskData::Status::Completed;
                break;
        case TaskStatus::Failed:
                m_data.status = NfImportToProjectTaskData::Status::Failed;
                break;
        case TaskStatus::Cancelled:
                m_data.status = NfImportToProjectTaskData::Status::Cancelled;
                break;
        }

        notifyUpdated();

        return result;
}

/**
 * Imports folder into the project.
 *
 * It will import all photos found in the path
 * (and subpaths if recursive parameter is set).
 * Folders that are empty or contain only other items
 * than photos will not be registered in the database.
 *
 * @param path Path to the folder to import.
 * @param recursive Whether to include subdirectories.
 *
 * @return The status of the import operation.
 */
NfTask::TaskStatus NfImportToProjectTask::importFolder(const std::filesystem::path &path,
                                                       bool recursive)
{
        NF_LOG_DEBUG("import folder: " << path);

        m_data.status = NfImportToProjectTaskData::Status::Importing;

        notifyUpdated();

        std::string settingsError;
        const auto setting = NfSettings::load(&settingsError);
        if (!settingsError.empty())
                NF_LOG_ERROR("can't load settings: " << settingsError);

        const std::vector<std::string> extensions(setting.selectedFormats.begin(),
                                                  setting.selectedFormats.end());
        if (extensions.empty()) {
                NF_LOG_DEBUG("no photo formats are enabled");
                return TaskStatus::Success;
        }

        NfPathScanner scanner(path, extensions, recursive);
        if (!scanner.scan([this]() { return isCancelled(); }))
                return isCancelled() ? TaskStatus::Cancelled : TaskStatus::Failed;

        const auto& folders = scanner.paths();
        for (const auto& folder : folders)
                m_data.discoveredPhotos += folder.files.size();
        notifyUpdated();

        if (m_data.discoveredPhotos == 0) {
                NF_LOG_DEBUG("no photos found");
                return TaskStatus::Success;
        }

        for (const auto& folder : folders) {
                if (isCancelled())
                        return TaskStatus::Cancelled;

                if (const auto status = importPhotosFromDirectory(folder);
                    status != TaskStatus::Success) {
                        return status;
                }

                notifyUpdated();
        }

        NF_LOG_DEBUG("folder import finished: " << path);

        return TaskStatus::Success;
}

/**
 * Imports the photos found in one directory during the scan phase.
 *
 * It will import ony all photos found at the level the directory
 * stored in the folder parameter. If the folder contains
 * photos it will be registered into the DB folders table.
 * For projects there is no need to store
 * paths that are scanned by the import
 * but donot contain photos.
 *
 * It will not check duplicates,
 * duplicates will be added as new photos.
 *
 * @param folder Folder and discovered photo filenames to import.
 *
 * @return The status of the import operation.
 */
NfTask::TaskStatus
NfImportToProjectTask::importPhotosFromDirectory(const NfFolderFiles& folder)
{
        NF_LOG_DEBUG("import photos from directory: " << folder.folder);

        const auto originalsPath = m_project.path / "originals";
        std::error_code ec;
        auto dirExists = NfFileUtils::directoryExists(originalsPath, ec);
        if (ec) {
                NF_LOG_ERROR("I/O error on: "  << originalsPath
                             << ": " << ec.message());
                return TaskStatus::Failed;
        }

        if (!dirExists) {
                std::filesystem::create_directories(originalsPath, ec);
                if (ec) {
                        NF_LOG_ERROR("can't create project originals directory "
                                     << originalsPath << ": " << ec.message());
                        return TaskStatus::Failed;
                }

                NF_LOG_DEBUG("project directory created: " << originalsPath);
        } else {
                NF_LOG_DEBUG("project directory already exists: " << originalsPath);
        }

        for (const auto& filename : folder.files) {
                if (isCancelled())
                        return TaskStatus::Cancelled;

                const auto relativeFilename = NfFileUtils::pathFromUtf8(filename);
                const auto srcFile = folder.folder / relativeFilename;
                const auto destFile = originalsPath / relativeFilename;
                switch (importPhoto(srcFile, destFile)) {
                case PhotoImportStatus::Success:
                        m_data.importedPhotos++;
                        break;
                case PhotoImportStatus::Failed:
                        m_data.failedPhotos++;
                        return TaskStatus::Failed;
                case PhotoImportStatus::Cancelled:
                        return TaskStatus::Cancelled;
                }

                m_progressTimer.tick();
        }

        return TaskStatus::Success;
}

NfImportToProjectTask::PhotoImportStatus
NfImportToProjectTask::importPhoto(const std::filesystem::path& srcFile,
                                   const std::filesystem::path& destFile)
{
        if (srcFile.empty() || destFile.empty())
                return PhotoImportStatus::Failed;

        const auto uniqueDestFile = NfFileUtils::alternativeFile(destFile);
        if (uniqueDestFile.empty()) {
                NF_LOG_ERROR("can't get a destination file path for source file: "
                             << srcFile);
                return PhotoImportStatus::Failed;
        }

        auto temporaryFile = uniqueDestFile;
        temporaryFile += ".tmp";
        temporaryFile = NfFileUtils::alternativeFile(temporaryFile);
        if (temporaryFile.empty()) {
                NF_LOG_ERROR("can't get a temporary file path for source file: "
                             << srcFile);
                return PhotoImportStatus::Failed;
        }

        auto cleanUp = [&](const std::filesystem::path &file) {
                std::error_code cleanupError;
                std::filesystem::remove(file, cleanupError);
                if (cleanupError) {
                        NF_LOG_ERROR("can't remove file: "
                                     << file << ": "
                                     << cleanupError.message());
                }
        };

        std::error_code ec;
        const auto copied = NfFileUtils::copy(srcFile,
                                              temporaryFile,
                                              ec,
                                              [this]() { return isCancelled(); });
        if (ec == std::errc::operation_canceled)
                return PhotoImportStatus::Cancelled;

        if (ec || !copied) {
                NF_LOG_ERROR("error on copy source "
                             << srcFile << " to " << temporaryFile
                             << ": " << ec.message());
                return PhotoImportStatus::Failed;
        }

        if (isCancelled()) {
                cleanUp(temporaryFile);
                return PhotoImportStatus::Cancelled;
        }

        NF_LOG_DEBUG("file compied to temporary file: "
                     << srcFile
                     << " to " << temporaryFile);

        if (!NfFileUtils::rename(temporaryFile, uniqueDestFile, ec)) {
                NF_LOG_ERROR("can't rename temporary file "
                             << temporaryFile << " to " << uniqueDestFile
                             << ": " << ec.message());
                cleanUp(temporaryFile);
                return PhotoImportStatus::Failed;
        }

        NF_LOG_DEBUG("file renamed: "
                     << temporaryFile
                     << " to " << uniqueDestFile);

        NfPhoto photo{uniqueDestFile};
        if (!photo.loadSummary()) {
                NF_LOG_ERROR("failed to load photo summary: "
                             << photo.path());
                cleanUp(photo.path());
                return PhotoImportStatus::Failed;
        }

        if (isCancelled()) {
                cleanUp(photo.path());
                return PhotoImportStatus::Cancelled;
        }

        if (!m_projectsManager->addPhotoToProject(m_project.id, photo)) {
                NF_LOG_ERROR("failed to add photo to project: "
                             << photo.path());
                cleanUp(photo.path());
                return PhotoImportStatus::Failed;
        }

        return PhotoImportStatus::Success;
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
