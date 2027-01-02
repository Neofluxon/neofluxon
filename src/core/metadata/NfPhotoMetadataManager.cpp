/**
 * File name: NfPhotoMetadataManager.cpp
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

#include "NfPhotoMetadataManager.h"
#include "utils/NfFileUtils.h"
#include "NfScheduler.h"
#include "NfLogger.h"

namespace NfCore {

NfPhotoMetadataManager::NfPhotoMetadataManager(NfPhotoMetadataManagerContext ctx)
        : m_context {std::move(ctx)}
        , m_scheduler{m_context.scheduler}
{
}

NfPhotoMetadataManager::~NfPhotoMetadataManager()
{
        NF_LOG_DEBUG("called");
}

void NfPhotoMetadataManager::requestMetadataAsync(const NfPhoto& photo,
                                                  NfRequestType request)
{
        std::scoped_lock lock(m_mutex);

        const auto priority = NfRequestUtils::getTaskPriority(request);
        if (const auto it = m_pendingRequests.find(photo.id());
            it != m_pendingRequests.end()) {
                m_scheduler->updateTaskPriority(it->second, priority);
                return;
        }

        auto task = std::make_unique<NfPhotoMetadataTask>(photo, m_context.database);
        task->setPriority(priority);

        task->setResult([this](NfTask* result, NfTask::TaskStatus status) {
                auto* metadataTask = dynamic_cast<NfPhotoMetadataTask*>(result);
                if (!metadataTask)
                        return;

                if (status != NfTask::TaskStatus::Success) {
                        std::scoped_lock lock(m_mutex);
                        m_pendingRequests.erase(metadataTask->photoId());
                        return;
                }

                auto metadata = metadataTask->takeMetadata();
                if (!metadata) {
                        std::scoped_lock lock(m_mutex);
                        m_pendingRequests.erase(metadataTask->photoId());
                        return;
                }

                std::scoped_lock lock(m_mutex);
                NF_LOG_DEBUG("metadata ready for photo id: "
                             << metadataTask->photoId().value());
                m_metadataQueue.emplace_back(metadataTask->photoId(),
                                             std::move(*metadata));
        });

        m_pendingRequests.insert({photo.id(), task->taskId()});
        m_scheduler->submit(std::move(task));

        NF_LOG_DEBUG("metadata task submitted for photo: "
                     << NfFileUtils::pathToUtf8(photo.path()));
}

void NfPhotoMetadataManager::updateMetadataAsync(const NfPhoto& photo,
                                                 const NfPhotoMetadataUpdate& update,
                                                 NfMetadataPersistence persistence,
                                                 MetadataUpdateCallback callback,
                                                 NfRequestType request)
{
        NF_LOG_DEBUG("called");

        const auto priority = NfRequestUtils::getTaskPriority(request);
        auto task = std::make_unique<NfPhotoMetadataUpdateTask>(photo,
                                                                update,
                                                                m_context.database,
                                                                persistence);
        task->setPriority(priority);
        const auto photoId = photo.id();
        task->setResult([photoId,
                         update,
                         callback = std::move(callback)](
                                NfTask* result,
                                NfTask::TaskStatus status) mutable {
                const auto* metadataTask =
                        dynamic_cast<NfPhotoMetadataUpdateTask*>(result);
                auto error = metadataTask
                        ? metadataTask->error()
                        : NfMetadataUpdateError::Unknown;
                if (status == NfTask::TaskStatus::Cancelled)
                        error = NfMetadataUpdateError::Cancelled;
                else if (status == NfTask::TaskStatus::Failed
                         && error == NfMetadataUpdateError::None)
                        error = NfMetadataUpdateError::Unknown;
                if (callback)
                        callback(photoId, update, error);
        });

        m_scheduler->submit(std::move(task));
}

std::vector<std::pair<NfPhotoId, NfPhotoMetadata>>
NfPhotoMetadataManager::takeMetadata()
{
        std::scoped_lock lock(m_mutex);
        auto metadata = std::move(m_metadataQueue);
        for (const auto& item : metadata)
                m_pendingRequests.erase(item.first);
        return metadata;
}

} // namespace NfCore
