/**
 * File name: NfProjectsAdapter.h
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

#include "NfProjectsAdapter.h"
#include "core/NfPhotoId.h"

#include <vector>

using namespace NfCore;

namespace NfUi {

NfProjectsAdapter::NfProjectsAdapter(NfProjectsManager* taskManager,
                                     QObject* parent)
        : QObject(parent)
        , m_projectsManager{taskManager}
{
}

NfProjectsAdapter::~NfProjectsAdapter()
{
}

void NfProjectsAdapter::requestProjects()
{
        // TODO: there is not supposed to be too many projects, thus,
        // for now blocking request to DB will be used.
        emit projectsListUpdated(m_projectsManager->getProjects());

}

int64_t NfProjectsAdapter::addProject(NfProjectInfo info, NfErrorCode& ec)
{
        auto project = m_projectsManager->addProject(std::move(info), ec);
        if (!project || project->id < 0)
                return project->id;

        emit projectAdded(std::move(*project));
        return project->id;
}

void NfProjectsAdapter::updateProject(uint64_t id, NfProjectInfo info)
{
        auto project = m_projectsManager->updateProject(id, std::move(info));
        if (project && project->id >= 0)
                emit projectUpdated(std::move(*project));

}

bool NfProjectsAdapter::renameProject(uint64_t id, const std::string& name)
{
        auto project = m_projectsManager->renameProject(id, name);
        if (!project || project->id < 0)
                return false;

        emit projectUpdated(std::move(*project));
        return true;
}

void NfProjectsAdapter::removeProject(
        int64_t id,
        NfCore::NfRemoveProjectFolderAction folderAction)
{
        m_projectsManager->removeProject(
                id,
                folderAction,
                [this, id](bool removed) {
                        if (removed)
                                emit projectRemoved(id);
                });
}

std::optional<NfCore::NfProjectData> NfProjectsAdapter::getProject(uint64_t id) const
{
        return m_projectsManager->getProject(id);
}

void NfProjectsAdapter::archiveProject(uint64_t projectId,
                                       NfCore::NfArchiveProjectOptions options)
{
        m_projectsManager->archiveProject(projectId, std::move(options));
}

void NfProjectsAdapter::importSource(uint64_t projectId,
                                     const NfCore::NfPhotoSource& source,
                                     NfImportOptions options)
{
        m_projectsManager->importSource(projectId, source, std::move(options));
}

bool NfProjectsAdapter::setImageFavorite(uint64_t projectId,
                                         const NfCore::NfPhotoId& photoId,
                                         bool favorite)
{
        return m_projectsManager->setPhotosFavorite(projectId,
                                                    {photoId},
                                                    favorite);
}

bool NfProjectsAdapter::setImageRating(uint64_t projectId,
                                       const NfCore::NfPhotoId& photoId,
                                       int rating)
{
        return m_projectsManager->setPhotosRating(projectId,
                                                  {photoId},
                                                  rating);
}

bool NfProjectsAdapter::setImagePickStatus(uint64_t projectId,
                                           const NfCore::NfPhotoId& photoId,
                                           int pickStatus)
{
        return m_projectsManager->setPhotosPickStatus(projectId,
                                                      {photoId},
                                                      pickStatus);
}

} // namespace NfUi
