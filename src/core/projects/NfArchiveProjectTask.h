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
#include "NfPhoto.h"
#include "NfProjectData.h"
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
        enum class State {
                Initial,
                Preparing,

                // Index picked photos into the library
                IndexiPickedPhotos,

                // Unindex rejected photos from the project
                UnindexRejectedPhotos,

                // Remove rejected photo files
                RemoveRejectedFiles,

                CreateDestination,
                CopyFiles,
                VerifyFiles,
                RelocatingPhotos,
                UpdatingProject,
                Cleanup,
                RollingBack,
                Recovering,
                Completed,
                Failed,
                Cancelled
        };

        void prepare();
        void createDestination();
        void copyFiles();
        void verifyFiles();
        void relocatePhotos();
        void indexPickedPhotos();
        void unindexRejectedPhotos();
        void removeRejectedFiles();
        void updateProject();
        void cleanup();
        void rollback();
        void recover();
        std::filesystem::path archivePhotoPath(const NfPhoto& photo) const;
        void complete();
        void fail();
        void cancelTask();

        State m_state{State::Initial};
        NfProjectData m_project;
        NfArchiveProjectOptions m_options;
        NfProjectsManager* m_projectsManager;
        NfLibraryManager* m_libraryManager;
        std::vector<NfPhoto> m_photos;
        std::filesystem::path m_sourcePath;
        std::filesystem::path m_destinationPath;
        std::size_t m_relocateIndex{0};
        bool m_destinationCreated{false};
        bool m_archiveReferencesMovedFiles{false};
        bool m_projectPathUpdated{false};
        NfArchiveProjectTaskData m_data;
        NfTimer m_progressTimer;
};

} // namespace NfCore

#endif // NF_ARCHIVE_PROJECT_TASK_H
