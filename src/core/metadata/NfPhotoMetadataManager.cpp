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

namespace {

void mergeSidecarUpdate(NfPhotoMetadata& queued,
                        const NfPhotoMetadata& update,
                        bool updateIptc)
{
        if (updateIptc) {
                queued.author = update.author;
                queued.license = update.license;
                queued.description = update.description;
        }
        if (update.keywordsChanged) {
                queued.keywords = update.keywords;
                queued.keywordsChanged = true;
        }
        if (update.rating)
                queued.rating = update.rating;
        if (update.favorite)
                queued.favorite = update.favorite;
        if (update.pickStatus)
                queued.pickStatus = update.pickStatus;
}

} // namespace

NfPhotoMetadataManager::NfPhotoMetadataManager(NfPhotoMetadataManagerContext ctx)
        : m_context {std::move(ctx)}
        , m_scheduler{m_context.scheduler}
{
}

NfPhotoMetadataManager::~NfPhotoMetadataManager()
{
        NF_LOG_DEBUG("called");
}

void NfPhotoMetadataManager::requestMetadata(const NfPhoto &photo,
                                             NfRequestType request)
{
        std::scoped_lock lock(m_mutex);

        const auto priority = NfRequestUtils::getTaskPriority(request);
        if (const auto it = m_pendingRequests.find(photo.id());
            it != m_pendingRequests.end()) {
                m_scheduler->updateTaskPriority(it->second, priority);
                return;
        }

        auto task = std::make_unique<NfPhotoMetadataTask>(
                photo, m_context.database);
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

void NfPhotoMetadataManager::updateMetadata(const NfPhoto& photo,
                                            const NfPhotoMetadata& metadata,
                                            bool updateIptc)
{
        NF_LOG_DEBUG("called");

        std::scoped_lock lock(m_mutex);
        const auto [it, inserted] = m_pendingSidecarUpdates.try_emplace(
                photo.id(),
                PendingSidecarUpdate{photo, std::nullopt, false});
        if (!inserted) {
                if (!it->second.queuedMetadata) {
                        it->second.queuedMetadata = metadata;
                        it->second.queuedIptcUpdate = updateIptc;
                } else {
                        mergeSidecarUpdate(*it->second.queuedMetadata,
                                           metadata,
                                           updateIptc);
                        it->second.queuedIptcUpdate |= updateIptc;
                }
                return;
        }

        submitSidecarUpdateTask(photo, metadata, updateIptc);
}

void NfPhotoMetadataManager::submitSidecarUpdateTask(
        const NfPhoto& photo,
        const NfPhotoMetadata& metadata,
        bool updateIptc)
{
        auto task = std::make_unique<NfPhotoMetadataUpdateTask>(photo,
                                                                metadata,
                                                                m_context.database,
                                                                updateIptc);
        task->setPriority(NfTask::Priority::Immediate);
        const auto photoId = photo.id();
        task->setResult([this, photoId, metadata](
                                NfTask* result,
                                NfTask::TaskStatus status) {
                if (!dynamic_cast<NfPhotoMetadataUpdateTask*>(result))
                        return;

                std::scoped_lock lock(m_mutex);
                m_metadataUpdateQueue.push_back(
                        {photoId, metadata, status == NfTask::TaskStatus::Success});
                const auto it = m_pendingSidecarUpdates.find(photoId);
                if (it == m_pendingSidecarUpdates.end())
                        return;

                if (!it->second.queuedMetadata) {
                        m_pendingSidecarUpdates.erase(it);
                        return;
                }

                auto queuedMetadata = std::move(*it->second.queuedMetadata);
                const auto queuedIptcUpdate = it->second.queuedIptcUpdate;
                it->second.queuedMetadata.reset();
                it->second.queuedIptcUpdate = false;
                submitSidecarUpdateTask(it->second.photo,
                                        queuedMetadata,
                                        queuedIptcUpdate);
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

std::vector<NfPhotoMetadataUpdateResult>
NfPhotoMetadataManager::takeMetadataUpdates()
{
        std::scoped_lock lock(m_mutex);
        auto updates = std::move(m_metadataUpdateQueue);
        m_metadataUpdateQueue.clear();
        return updates;
}

} // namespace NfCore
