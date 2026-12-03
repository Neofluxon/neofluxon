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
        if (const auto* fsSource = std::get_if<NfFilesystemPhotoSource>(m_source))
                return importFromFileSystem(*fsSource);

        return TaskStatus::Failed;
}

void NfImportToProjectTask::importFromFileSystem(const NfFilesystemPhotoSource& source)

        const auto result = importFolder();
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

NfTask::TaskStatus NfImportToProjectTask::importFolder()
{
        NF_LOG_DEBUG("scan folder: " << m_path);

        m_data.status = NfImportToProjectTaskData::Status::Importing;
        notifyUpdated();

        NfDirectoryIterator dirIterator;
        if (const auto result = dirIterator.setPath(m_path); !result) {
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
                        NF_LOG_ERROR("failed to scan folder " << m_path << ": "
                                     << nextDirectory.error().what());
                        return TaskStatus::Failed;
                }

                // No more directories. Import finished.
                if (!nextDirectory.value()) {
                        break;
                }

                auto directory = *nextDirectory.value();
                if (const auto status = importPhotosFromDirectory(directory);
                    status != TaskStatus::Success)
                        return status;

                notifyUpdated();
        }

        NF_LOG_DEBUG("folder import finished: " << m_path);

        return TaskStatus::Success;
}

NfTask::TaskStatus
NfImportToProjectTask::importPhotosFromDirectory(const std::filesystem::path& path)
{
        NF_LOG_DEBUG("import photos from directory: " << path);

        NfPhotoDirectoryIterator photoIterator;
        std::string settingsError;
        const auto setting = NfSettings::load(&settingsError);
        if (!settingsError.empty())
                NF_LOG_ERROR(settingsError);
        std::vector<std::string> selectedExtensions(
                setting.selectedFormats.begin(), setting.selectedFormats.end());
        photoIterator.setExtensions(selectedExtensions);

        if (const auto result = photoIterator.setPath(path, false); !result) {
                NF_LOG_ERROR("failed to scan photos in folder " << path << ": "
                             << result.error().what());
                return TaskStatus::Failed;
        }

        if (m_library->addFolder(path) == -1) {
                NF_LOG_ERROR("failed to add folder: " << path);
                return TaskStatus::Failed;
        }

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

                m_library->addPhoto(photo);
                m_data.importedPhotos++;

                m_progressTimer.tick();
        }
}

} // namespace NfCore
