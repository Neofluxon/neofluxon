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
                                                     const NfPhotoMetadata& metadata,
                                                     NfDatabase* database,
                                                     Operation operation,
                                                     std::optional<std::int64_t> keywordId)
        : m_photo{photo}
        , m_metadata{metadata}
        , m_database{database}
        , m_operation{operation}
        , m_keywordId{keywordId}
{
}

NfPhotoMetadataUpdateTask::TaskStatus
NfPhotoMetadataUpdateTask::execute()
{
        const NfSidecar sidecar(m_photo);
        std::error_code error;
        const bool exists = NfFileUtils::fileExists(sidecar.path(), error);
        if (error) {
                NF_LOG_ERROR("can't check for XMP sidecar "
                             << sidecar.path()
                             << ": "
                             << error.message());
                return TaskStatus::Failed;
        }

        const bool updated = exists ?
                sidecar.update(m_metadata)
                : sidecar.write(m_metadata);
        if (!updated) {
                NF_LOG_ERROR("can't update XMP sidecar "
                             << sidecar.path());
                return TaskStatus::Failed;
        }

        if (!m_database) {
                NF_LOG_ERROR("can't persist edited metadata without a database");
                return TaskStatus::Failed;
        }

        NfDatabase::Transaction transaction(m_database);
        bool persisted = false;
        switch (m_operation) {
        case Operation::UpdateIptcMetadata:
                persisted = m_database->updateImageIptcMetadata(
                        m_photo.id().value(), m_metadata);
                break;
        case Operation::SetRating:
                persisted = m_metadata.rating
                        && m_database->setImagesRating(
                                {m_photo.id()}, *m_metadata.rating);
                break;
        case Operation::SetFavorite:
                persisted = m_metadata.favorite
                        && m_database->setImagesFavorite(
                                {m_photo.id()}, *m_metadata.favorite);
                break;
        case Operation::AddKeyword:
        case Operation::RemoveKeyword:
                if (m_keywordId) {
                        persisted = m_database->setImageKeyword(m_photo.id().value(),
                                                                *m_keywordId,
                                                                m_operation == Operation::AddKeyword);
                }
                break;
        case Operation::All:
                NF_LOG_ERROR("can't persist edited metadata for photo id: "
                             << m_photo.id().value());
                break;
        }

        if (!persisted) {
                NF_LOG_ERROR("can't persist edited metadata for photo id: "
                             << m_photo.id().value());
                return TaskStatus::Failed;
        }

        transaction.commit();

        return TaskStatus::Success;
}

const NfPhoto& NfPhotoMetadataUpdateTask::photo() const
{
        return m_photo;
}

} // namespace NfCore
