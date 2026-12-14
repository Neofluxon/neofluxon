/**
 * File name: NfArchiveProjectTask.h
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

#ifndef NF_ARCHIVE_PROJECT_TASK_H
#define NF_ARCHIVE_PROJECT_TASK_H

#include "NfArchiveProjectTaskData.h"
#include "NfProjectData.h"
#include "NfPhoto.h"
#include "NfTimer.h"
#include "NfUserTask.h"

#include <vector>

namespace NfCore {

class NfUserTaskManager;
class NfProjectsManager;
class NfLibraryManager;

class NfArchiveProjectTask : public NfUserTask {
public:
        NfArchiveProjectTask(NfProjectData project,
                             NfArchiveProjectOptions options,
                             NfProjectsManager* projectsManager,
                             NfLibraryManager* libraryManager,
                             NfUserTaskManager* taskManager);
        NfArchiveProjectTask(NfArchiveProjectTask&&) noexcept = default;
        NfArchiveProjectTask& operator=(NfArchiveProjectTask&&) noexcept = default;
        NfArchiveProjectTask(const NfArchiveProjectTask&) = delete;
        NfArchiveProjectTask& operator=(const NfArchiveProjectTask&) = delete;
        ~NfArchiveProjectTask() override;
        TaskStatus execute() override;
        void notifySubmitted() override;
        void notifyCanceled() override;
        void notifyUpdated() override;
        void notifyRemoved() override;

private:
        TaskStatus archivePhotos(const std::vector<NfPhoto>& photos);
        TaskStatus archivePhoto(const NfPhoto& photo);
        TaskStatus createProjectFolder(std::filesystem::path &projectDirectory);
        TaskStatus removeProjectFolder(std::filesystem::path &projectDirectory);

        NfProjectData m_project;
        NfArchiveProjectOptions m_options;
        NfProjectsManager* m_projectsManager;
        NfLibraryManager* m_libraryManager;
        NfArchiveProjectTaskData m_data;
        NfTimer m_progressTimer;
};

} // namespace NfCore

#endif // NF_ARCHIVE_PROJECT_TASK_H
