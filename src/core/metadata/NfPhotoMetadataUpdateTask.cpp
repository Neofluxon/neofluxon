/**
 * File name: NfPhotoMetadataUpdateTask.cpp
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
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "NfPhotoMetadataUpdateTask.h"

#include "NfDatabase.h"
#include "NfLogger.h"
#include "NfSidecar.h"
#include "NfFileUtils.h"

#include <filesystem>

namespace NfCore {

NfPhotoMetadataUpdateTask::NfPhotoMetadataUpdateTask(const NfPhoto& photo,
                                                     const NfPhotoMetadataUpdate& update,
                                                     NfDatabase* database,
                                                     NfMetadataPersistence persistence)
        : m_photo{photo}
        , m_update{update}
        , m_database{database}
        , m_persistence{persistence}
{
}

NfPhotoMetadataUpdateTask::TaskStatus
NfPhotoMetadataUpdateTask::execute()
{
        m_error = NfMetadataUpdateError::None;
        const bool hasSidecarUpdate = m_update.rating
                || m_update.favorite
                || m_update.title
                || m_update.description
                || m_update.author
                || m_update.license;

        if (hasSidecarUpdate) {
                const NfSidecar sidecar(m_photo);
                std::error_code error;
                const bool exists = NfFileUtils::fileExists(sidecar.path(), error);
                if (error) {
                        NF_LOG_ERROR("can't check for XMP sidecar "
                                     << sidecar.path()
                                     << ": "
                                     << error.message());
                        m_error = NfMetadataUpdateError::SidecarAccess;
                        return TaskStatus::Failed;
                }

                const bool updated = exists ?
                        sidecar.update(m_update)
                        : sidecar.write(m_update);
                if (!updated) {
                        NF_LOG_ERROR("can't update XMP sidecar "
                                     << sidecar.path());
                        m_error = NfMetadataUpdateError::SidecarWrite;
                        return TaskStatus::Failed;
                }
        }

        const bool updateDatabase = m_persistence
                == NfMetadataPersistence::SidecarAndDatabase
                && hasSidecarUpdate;
        const bool updateKeywords = !m_update.keywordPaths.empty();
        if (!updateDatabase && !updateKeywords)
                return TaskStatus::Success;

        NfDatabase::Transaction transaction(m_database);

        if (updateDatabase && m_update.rating
            && !m_database->setImagesRating(
                    {m_photo.id()}, *m_update.rating)) {
                NF_LOG_ERROR("can't update rating for photo id: "
                             << m_photo.id().value());
                m_error = NfMetadataUpdateError::DatabaseRatingUpdate;
                return TaskStatus::Failed;
        }

        if (updateDatabase && m_update.favorite
            && !m_database->setImagesFavorite(
                    {m_photo.id()}, *m_update.favorite)) {
                NF_LOG_ERROR("can't update favorite for photo id: "
                             << m_photo.id().value());
                m_error = NfMetadataUpdateError::DatabaseFavoriteUpdate;
                return TaskStatus::Failed;
        }

        if (updateDatabase
            && (m_update.title || m_update.description
                || m_update.author || m_update.license)
            && !m_database->updateImageIptcMetadata(
                    m_photo.id().value(), m_update)) {
                NF_LOG_ERROR("can't update IPTC metadata for photo id: "
                             << m_photo.id().value());
                m_error = NfMetadataUpdateError::DatabaseIptcUpdate;
                return TaskStatus::Failed;
        }

        if (!updateKeywordAssignments())
                return TaskStatus::Failed;

        transaction.commit();

        return TaskStatus::Success;
}

const NfPhoto& NfPhotoMetadataUpdateTask::photo() const
{
        return m_photo;
}

NfMetadataUpdateError NfPhotoMetadataUpdateTask::error() const
{
        return m_error;
}

bool NfPhotoMetadataUpdateTask::updateKeywordAssignments()
{
        for (const auto& keyword : m_update.keywordPaths) {
                auto keywordId = keyword.id;
                if (m_update.addKeywords && keywordId <= 0) {
                        const auto foundKeywordId =
                                m_database->findKeywordByPath(keyword.path);
                        if (!foundKeywordId) {
                                NF_LOG_ERROR("keyword path does not exist: "
                                             << keyword.path);
                                m_error = NfMetadataUpdateError::KeywordUpdate;
                                return false;
                        }
                        keywordId = *foundKeywordId;
                }

                if (keywordId <= 0
                    || !m_database->setImageKeyword(
                            m_photo.id().value(),
                            keywordId,
                            m_update.addKeywords)) {
                        NF_LOG_ERROR("can't update photo keyword assignment for photo id: "
                                     << m_photo.id().value());
                        m_error = NfMetadataUpdateError::KeywordUpdate;
                        return false;
                }
        }

        return true;
}

} // namespace NfCore
