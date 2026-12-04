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
#include "NfFilesystemPhotoSource.h"
#include "NfDirectoryIterator.h"
#include "NfPhotoDirectoryIterator.h"
#include "NfUserTaskManager.h"
#include "NfUserTaskData.h"
#include "library/NfLibrary.h"
#include "NfPhoto.h"
#include "NfSettings.h"
#include "NfLogger.h"

#include <chrono>
#include <utility>

namespace NfCore {

NfImportToProjectTask::NfImportToProjectTask(NfPhotoSource source,
                              NfPorjectData project,
                              NfUserTaskManager* taskManager)
        : NfUserTask{taskManager}
        , m_source{source}
        , m_project{std::move(project)}
        , m_progressTimer{std::chrono::milliseconds{500},
                          [this]() { notifyUpdated(); }}
{
}

NfImportToProjectTask::~NfImportToProjectTask() = default;

NfTask::TaskStatus NfImportToProjectTask::execute()
{
        if (const auto* fs = std::get_if<NfFilesystemPhotoSource>(m_source))
                return importFromFileSystem(*fs);

        return TaskStatus::Failed;
}

void NfImportToProjectTask::importFromFileSystem(const NfFilesystemPhotoSource& source)

        const auto result = importFolder(source.path, source.isRecursive);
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
                                                       bool recusrsive)
{
        NF_LOG_DEBUG("import folder: " << path);

        m_data.status = NfImportFolderTaskData::Status::Importing;
        notifyUpdated();

        std::string settingsError;
        const auto setting = NfSettings::load(&settingsError);
        if (!settingsError.empty()) {
                NF_LOG_ERROR("can't load settings: " << settingsError);
                return TaskStatus::Failed;
        }
        m_extensions = std::vector<std::string>(setting.selectedFormats.begin(),
                                                setting.selectedFormats.end());

        auto res = scanForPhotos(path, recursive);
        if (res != TaskStatus::Success)
                return res;

        if (m_foundPhotos.empty()) {
                NF_LOG_DEBUG("no photos found");
                return TaskStatus::Success;
        }

        NfDirectoryIterator dirIterator;
        if (const auto result = dirIterator.setPath(m_path, recursive); !result) {
                NF_LOG_ERROR("failed to scan folder " << m_path << ": "
                             << result.error().what());
                return TaskStatus::Failed;
        }

        // First import photos from the root directory.
        if (const auto status = importPhotosFromDirectory(m_path);
            status != TaskStatus::Success) {
                return status;
        }

        // Import photos from the directory tree.
        while (true) {
                if (isCancelled())
                        return TaskStatus::Cancelled;

                auto nextDirectory = dirIterator.next();
                if (!nextDirectory) {
                        NF_LOG_ERROR("failed to scan folder "
                                     << m_path << ": "
                                     << nextDirectory.error().what());
                        return TaskStatus::Failed;
                }

                // No more directories. Import finished.
                if (!nextDirectory.value())
                        break;

                auto directory = *nextDirectory.value();
                if (const auto status = importPhotosFromDirectory(directory);
                    status != TaskStatus::Success) {
                        return status;
                }

                notifyUpdated();
        }

        NF_LOG_DEBUG("folder import finished: " << path);

        return TaskStatus::Success;
}

NfTask::TaskStatus NfImportToProjectTask::scanForPhotos(const std::filesystem::path &path,
                                                        bool recusrsive)
{
        NF_LOG_ERROR("error on scanning paths");
        return TaskStatus::Success;
}

/**
 * Imports photos from a directory.
 *
 * It will import ony all photos found at the level the directory
 * stored in the path parameter. If the folder contains
 * photos it will be registered into the DB folders table.
 * For projects there is no need to store
 * paths that are 'taouched' by the import
 * but donot contain photos.
 *
 * @param path path to the folder.
 *
 * @return The status of the import operation.
 */
NfTask::TaskStatus
NfImportToProjectTask::importPhotosFromDirectory(const std::filesystem::path &path,
                                                 bool recusrsive)
{
        NF_LOG_DEBUG("import photos from directory: " << path);

        NfPhotoDirectoryIterator photoIterator;
        photoIterator->setRecursive(false);
        photoIterator.setExtensions(m_extensions);

        // Set the path as non-recursive. Scan only the specified directory,
        // excluding its subdirectories.
        if (const auto result = photoIterator.setPath(path, false); !result) {
                NF_LOG_ERROR("failed to scan photos in folder " << path << ": "
                             << result.error().what());
                return TaskStatus::Failed;
        }

        const std::filesystem::path addedFolder;
        while (true) {
                if (isCancelled())
                        return TaskStatus::Cancelled;

                auto nextPhoto = photoIterator.next();
                if (!nextPhoto) {
                        NF_LOG_ERROR("failed to scan photos in folder "
                                     << path << ": "
                                     << nextPhoto.error().what());
                        return TaskStatus::Failed;
                }

                // No more photos found return success.
                if (!nextPhoto.value())
                        return TaskStatus::Success;

                m_data.discoveredPhotos++;

                auto& photo = *nextPhoto.value();
                if (!photo.loadSummary()) {
                        NF_LOG_ERROR("failed to load photo summary: "
                                     << photo.path());
                        m_data.failedPhotos++;
                        m_progressTimer.tick();
                        continue;
                }

                if (!m_project->addPhoto(photo, folderId)) {
                        NF_LOG_ERROR("failed to add photo: " << path);
                        return TaskStatus::Failed;
                }

                m_data.importedPhotos++;
                m_progressTimer.tick();
        }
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
