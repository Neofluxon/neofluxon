/**
 * File name: NfImportToProjectTask.h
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

#ifndef NF_IMPORT_TO_PROJECT_TASK_H
#define NF_IMPORT_TO_PROJECT_TASK_H

#include "NfImportToProjectTaskData.h"
#include "NfPhotoSource.h"
#include "NfProjectData.h"
#include "NfFolderFiles.h"
#include "NfTimer.h"
#include "NfUserTask.h"

#include <filesystem>
#include <memory>

namespace NfCore {

class NfUserTaskManager;
class NfProjectsManager;

class NfImportToProjectTask : public NfUserTask {
public:
        NfImportToProjectTask(NfPhotoSource source,
                              NfProjectData project,
                              NfProjectsManager* projectsManager,
                              NfUserTaskManager* taskManager);
        NfImportToProjectTask(NfImportToProjectTask&&) noexcept = default;
        NfImportToProjectTask& operator=(NfImportToProjectTask&&) noexcept = default;
        NfImportToProjectTask(const NfImportToProjectTask&) = delete;
        NfImportToProjectTask& operator=(const NfImportToProjectTask&) = delete;
        ~NfImportToProjectTask() override;
        TaskStatus execute() override;
        void notifySubmitted() override;
        void notifyCanceled() override;
        void notifyUpdated() override;
        void notifyRemoved() override;

private:
        enum class PhotoImportStatus {
                Success,
                Failed,
                FatalError,
                Cancelled
        };

        TaskStatus importFromFileSystem(const NfFilesystemPhotoSource& source);
        TaskStatus importFolder(const std::filesystem::path& path,
                                bool recursive);
        TaskStatus importPhotosFromDirectory(const NfFolderFiles& folder);
        PhotoImportStatus importPhoto(const std::filesystem::path& srcFile,
                                      const std::filesystem::path& destFile);

        NfPhotoSource m_source;
        NfProjectData m_project;
        NfProjectsManager* m_projectsManager;
        NfImportToProjectTaskData m_data;
        NfTimer m_progressTimer;
};

} // namespace NfCore

#endif // NF_IMPORT_TO_PROJECT_TASK_H
