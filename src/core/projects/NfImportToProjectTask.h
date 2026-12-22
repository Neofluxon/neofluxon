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
#include "NfImportOptions.h"
#include "NfPhotoSource.h"
#include "NfProjectData.h"
#include "NfFolderFiles.h"
#include "NfTimer.h"
#include "NfUserTask.h"

#include <filesystem>
#include <memory>
#include <vector>

namespace NfCore {

class NfUserTaskManager;
class NfProjectsManager;

class NfImportToProjectTask : public NfUserTask {
public:
        NfImportToProjectTask(NfPhotoSource source,
                              NfProjectData project,
                              NfImportOptions options,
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
        enum class State {
                Initial,
                Preparing,
                CreateDestination,
                Importing,
                Completed,
                Failed,
                Cancelled
        };

        void prepare();
        void createDestination();
        void importNextPhoto();
        TaskStatus importPhoto(const std::filesystem::path& srcFile,
                               const std::filesystem::path& destFile);
        TaskStatus copySidecar(const std::filesystem::path& sourcePhotoPath,
                               const std::filesystem::path& copiedPhotoPath,
                               std::filesystem::path& copiedSidecar);

        State m_state{State::Initial};
        NfPhotoSource m_source;
        NfProjectData m_project;
        NfImportOptions m_options;
        NfProjectsManager* m_projectsManager;
        NfImportToProjectTaskData m_data;
        std::vector<NfFolderFiles> m_folders;
        std::size_t m_folderIndex{0};
        std::size_t m_photoIndex{0};
        std::filesystem::path m_originalsPath;
        NfTimer m_progressTimer;
};

} // namespace NfCore

#endif // NF_IMPORT_TO_PROJECT_TASK_H
