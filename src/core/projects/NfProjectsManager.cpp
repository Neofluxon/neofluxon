/**
 * File name: NfProjectsManager.cpp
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

#include "NfProjectsManager.h"
#include "NfDatabase.h"
#include "NfPhoto.h"
#include "NfProjectQuery.h"
#include "NfLogger.h"

#include <fstream>

namespace NfCore {

NfProjectsManager::NfProjectsManager(NfDatabase *db)
        : m_db{db}
{
}

std::optional<NfProjectData>
NfProjectsManager::getProject(int64_t id) const
{
        using Mode = NfDatabase::Transaction::Mode;
        NfDatabase::Transaction tx(m_db, Mode::LockOnly);
        return m_db->getProjectById(id);
}

std::vector<NfProjectData>
NfProjectsManager::getProjects() const
{
        using Mode = NfDatabase::Transaction::Mode;
        NfDatabase::Transaction tx(m_db, Mode::LockOnly);
        return m_db->getProjects();
}

std::optional<NfProjectData>
NfProjectsManager::addProject(NfProjectInfo info,
                              NfErrorCode &ec)
{
        if (projectExists(info)) {
                ec = NfErrorCode::ProjectExists;
                return std::nullopt;
        }

        if (!createProjectPath(info)) {
                NF_LOG_ERROR("can't create project path: "
                             << info.path);
                ec = NfErrorCode::CreatePathError;
                return std::nullopt;
        }

        NfDatabase::Transaction tx(m_db);
        auto project = m_db->addProject(std::move(info));
        if (!project || project->id < 0) {
                NF_LOG_ERROR("can't add project: " << info.name);
                ec = NfErrorCode::DbError;
                return std::nullopt;
        }

        tx.commit();

        ec = NfErrorCode::NoError;

        return project;
}

std::optional<NfProjectData>
NfProjectsManager::updateProject(uint64_t id, NfCore::NfProjectInfo info)
{
        NfDatabase::Transaction tx(m_db);
        auto project = m_db->updateProject(id, std::move(info));
        if (!project || project->id < 0) {
                NF_LOG_ERROR("can't update project [id = " << id << "]: "
                             << info.name);
                return std::nullopt;
        }

        tx.commit();

        return project;
}

bool NfProjectsManager::removeProject(uint64_t id)
{
        return m_db->removeProject(id);
}

std::vector<NfPhoto>
NfProjectsManager::queryPhotos(const NfProjectQuery &query) const
{
        return {};
}

bool NfProjectsManager::createProjectPath(const NfProjectInfo& info)
{
        std::error_code ec;

        std::filesystem::create_directories(info.path, ec);
        if (ec) {
                NF_LOG_ERROR("Can't create project directory " << info.path
                             << ": " << ec.message());
                return false;
        }

        const auto markerPath = info.path
                / ("." + std::string(NEOFLUXON_APP_NAME) + "-project");
        std::ofstream marker(markerPath);
        if (!marker) {
                NF_LOG_ERROR("Can't create project marker file "
                             << markerPath);
                std::filesystem::remove_all(info.path, ec);
                if (ec) {
                        NF_LOG_ERROR("Can't remove incomplete project directory "
                                     << info.path << ": " << ec.message());
                }

                return false;
        }

        return true;
}

bool NfProjectsManager::projectExists(const NfProjectInfo& info)
{
        using Mode = NfDatabase::Transaction::Mode;
        NfDatabase::Transaction tx(m_db, Mode::LockOnly);
        return m_db->getProjectByName(info.name) != std::nullopt;
}

void NfProjectsManager::importSource(uint64_t projectId, const NfPhotoSource& source)
{
        if (const auto* fileSystemSource = std::get_if<NfFilesystemPhotoSource>(&source))
                importFromFileSystem(projectId, *fileSystemSource);
}

void NfProjectsManager::importFromFileSystem(int64_t projectId,
                                             const NfFilesystemPhotoSource& source)
{
        auto project = getProject(projectId);
        if (!project) {
                NF_LOG_ERROR("projct doesn't exist, id = " << id);
                return;
        }

        auto task = std::make_unique<NfImportToProjectTask>(source,
                                                            std::move(project),
                                                            m_userTaskManager);
        task->setResult([this](NfTask* result, NfTask::TaskStatus status) {
                auto* importTask = dynamic_cast<NfImportToProjectTask*>(result);
                if (!importTask) {
                        NF_LOG_ERROR("not an import folder task");
                        return;
                }

                if (status != NfTask::TaskStatus::Success) {
                        NF_LOG_ERROR("import to project task failed");
                        importTask->notifyRemoved();
                        return;
                }

                importTask->notifyRemoved();

                NF_LOG_DEBUG("import to project task finished");
        });

        task->notifySubmitted();
        m_backgroundScheduler->submit(std::move(task));

        NF_LOG_DEBUG("import to project task submitted for project ID : "
                     << projectId);
}

} // namespace NfCore
