/**
 * File name: NfRemoveProjectTask.h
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

#ifndef NF_REMOVE_PROJECT_TASK_H
#define NF_REMOVE_PROJECT_TASK_H

#include "NfProjectData.h"
#include "NfRemoveProjectTaskData.h"
#include "NfUserTask.h"

namespace NfCore {

class NfProjectsManager;

class NfRemoveProjectTask : public NfUserTask {
public:
        NfRemoveProjectTask(NfProjectData project,
                            NfRemoveProjectFolderAction folderAction,
                            NfProjectsManager* projectsManager,
                            NfUserTaskManager* taskManager);
        NfRemoveProjectTask(NfRemoveProjectTask&&) noexcept = default;
        NfRemoveProjectTask& operator=(NfRemoveProjectTask&&) noexcept = default;
        NfRemoveProjectTask(const NfRemoveProjectTask&) = delete;
        NfRemoveProjectTask& operator=(const NfRemoveProjectTask&) = delete;
        ~NfRemoveProjectTask() override = default;
        TaskStatus execute() override;
        void notifySubmitted() override;
        void notifyCanceled() override;
        void notifyUpdated() override;
        void notifyRemoved() override;

private:
        bool removeProjectFolder();
        bool cleanProjectFolder(const std::filesystem::path& projectPath);

        NfProjectData m_project;
        NfRemoveProjectFolderAction m_folderAction;
        NfProjectsManager* m_projectsManager;
        NfRemoveProjectTaskData m_data;
};

} // namespace NfCore

#endif // NF_REMOVE_PROJECT_TASK_H
