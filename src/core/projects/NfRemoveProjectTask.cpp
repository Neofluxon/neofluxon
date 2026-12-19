/**
 * File name: NfRemoveProjectTask.cpp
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

#include "NfRemoveProjectTask.h"

#include "NfDirectoryIterator.h"
#include "NfFileUtils.h"
#include "NfLogger.h"
#include "NfProjectsManager.h"
#include "NfUserTaskData.h"

#include <filesystem>
#include <system_error>
#include <utility>
#include <vector>

namespace NfCore {

NfRemoveProjectTask::NfRemoveProjectTask(NfProjectData project,
                                         NfRemoveProjectFolderAction folderAction,
                                         NfProjectsManager* projectsManager,
                                         NfUserTaskManager* taskManager)
        : NfUserTask{taskManager}
        , m_project{std::move(project)}
        , m_folderAction{folderAction}
        , m_projectsManager{projectsManager}
{
        m_data.projectFolder = m_project.path;
}

NfTask::TaskStatus NfRemoveProjectTask::execute()
{
        if (isCancelled()) {
                m_data.status = NfRemoveProjectTaskData::Status::Cancelled;
                notifyUpdated();
                return TaskStatus::Cancelled;
        }

        if (!removeProjectFolder()) {
                m_data.status = NfRemoveProjectTaskData::Status::Failed;
                notifyUpdated();
                return TaskStatus::Failed;
        }

        if (!m_projectsManager->removeProjectFromDatabase(m_project.id)) {
                NF_LOG_ERROR("failed to remove project from database: "
                             << m_project.id);
                m_data.status = NfRemoveProjectTaskData::Status::Failed;
                notifyUpdated();
                return TaskStatus::Failed;
        }

        m_data.status = NfRemoveProjectTaskData::Status::Completed;
        notifyUpdated();

        return TaskStatus::Success;
}

bool NfRemoveProjectTask::removeProjectFolder()
{
        if (m_folderAction == NfRemoveProjectFolderAction::Keep)
                return true;

        std::error_code ec;
        const auto projectPath = NfFileUtils::absolutePath(m_project.path, ec);
        if (ec) {
                NF_LOG_ERROR("cannot resolve project folder "
                             << m_project.path
                             << ": " << ec.message());
                return false;
        }

        if (projectPath == projectPath.root_path()) {
                NF_LOG_ERROR("refusing to remove filesystem root as a project folder");
                return false;
        }

        const auto status = std::filesystem::symlink_status(projectPath, ec);
        if (ec == std::errc::no_such_file_or_directory
            || status.type() == std::filesystem::file_type::not_found)
                return true;
        if (ec) {
                NF_LOG_ERROR("cannot inspect project folder "
                             << projectPath
                             << ": " << ec.message());
                return false;
        }

        if (std::filesystem::is_symlink(status)) {
                NF_LOG_ERROR("project folder is not a real directory: "
                             << projectPath);
                return false;
        }
        if (!NfFileUtils::isDirectory(projectPath, ec)) {
                NF_LOG_ERROR("project folder is not accessible: "
                             << projectPath
                             << (ec ? ": " + ec.message() : ""));
                return false;
        }

        if (m_folderAction == NfRemoveProjectFolderAction::Delete) {
                if (!NfFileUtils::removeDirSafely(projectPath, ec)) {
                        NF_LOG_ERROR("failed to delete project folder "
                                     << projectPath
                                     << ": " << ec.message());
                        return false;
                }
                return true;
        }

        return cleanProjectFolder(projectPath);
}

bool NfRemoveProjectTask::cleanProjectFolder(const std::filesystem::path& projectPath)
{
        std::error_code ec;

        bool originalsKept = false;
        std::vector<std::filesystem::path> directories;
        NfDirectoryIterator directoryIterator;
        if (const auto result = directoryIterator.setPath(projectPath, false);
            !result) {
                NF_LOG_ERROR("failed to inspect project folder "
                             << projectPath
                             << ": " << result.error().what());
                return false;
        }

        while (true) {
                const auto nextDirectory = directoryIterator.next();
                if (!nextDirectory) {
                        NF_LOG_ERROR("failed to inspect project folder "
                                     << projectPath << ": "
                                     << nextDirectory.error().what());
                        return false;
                }

                if (!nextDirectory.value())
                        break;

                const auto directory = *nextDirectory.value();
                if (directory.filename() == "originals")
                        originalsKept = true;
                else
                        directories.push_back(directory);
        }

        for (const auto& directory : directories) {
                const auto status = std::filesystem::symlink_status(directory, ec);
                if (ec) {
                        NF_LOG_ERROR("failed to inspect project directory "
                                     << directory << ": " << ec.message());
                        return false;
                }

                const bool removed = std::filesystem::is_symlink(status)
                        ? std::filesystem::remove(directory, ec)
                        : NfFileUtils::removeDirSafely(directory, ec);
                if (!removed || ec) {
                        NF_LOG_ERROR("failed to remove project directory "
                                     << directory
                                     << (ec ? ": " + ec.message() : ""));
                        return false;
                }
        }

        std::vector<std::filesystem::path> files;
        std::filesystem::directory_iterator it{projectPath, ec};
        const std::filesystem::directory_iterator end;
        while (!ec && it != end) {
                const auto child = it->path();
                if (child.filename() == "originals") {
                        originalsKept = true;
                } else {
                        const auto status = it->symlink_status(ec);
                        if (ec)
                                break;
                        if (std::filesystem::is_directory(status)) {
                                NF_LOG_ERROR("project directory was not removed: "
                                             << child);
                                return false;
                        }
                        files.push_back(child);
                }
                it.increment(ec);
        }
        if (ec) {
                NF_LOG_ERROR("failed to clean project folder "
                             << projectPath << ": " << ec.message());
                return false;
        }

        for (const auto& file : files) {
                if (!std::filesystem::remove(file, ec) || ec) {
                        NF_LOG_ERROR("failed to remove project file "
                                     << file << (ec ? ": " + ec.message() : ""));
                        return false;
                }
        }

        if (!originalsKept && !NfFileUtils::removeDirSafely(projectPath, ec)) {
                NF_LOG_ERROR("failed to remove cleaned project folder "
                             << projectPath << ": " << ec.message());
                return false;
        }

        return true;
}

void NfRemoveProjectTask::notifySubmitted()
{
        notifyTaskAdded(m_data);
}

void NfRemoveProjectTask::notifyCanceled()
{
        notifyRemoved();
}

void NfRemoveProjectTask::notifyUpdated()
{
        notifyTaskUpdated(m_data);
}

void NfRemoveProjectTask::notifyRemoved()
{
        notifyTaskRemoved();
}

} // namespace NfCore
