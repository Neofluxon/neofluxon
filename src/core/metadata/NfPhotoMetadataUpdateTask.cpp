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

#include <filesystem>

namespace NfCore {

NfPhotoMetadataUpdateTask::NfPhotoMetadataUpdateTask(
        const NfPhoto& photo,
        const NfPhotoMetadata& metadata,
        NfDatabase* database,
        bool updateIptc)
        : m_photo{photo}
        , m_metadata{metadata}
        , m_database{database}
        , m_updateIptc{updateIptc}
{
}

NfPhotoMetadataUpdateTask::TaskStatus
NfPhotoMetadataUpdateTask::execute()
{
        const NfSidecar sidecar(m_photo);
        std::error_code error;
        const bool exists = std::filesystem::exists(sidecar.path(), error);
        if (error) {
                NF_LOG_ERROR("can't check for XMP sidecar " << sidecar.path()
                             << ": " << error.message());
                return TaskStatus::Failed;
        }

        const bool updated = exists
                ? sidecar.update(m_metadata, m_updateIptc)
                : sidecar.write(m_metadata, m_updateIptc);
        if (!updated) {
                NF_LOG_ERROR("can't update XMP sidecar " << sidecar.path());
                return TaskStatus::Failed;
        }

        if (m_updateIptc) {
                if (!m_database) {
                        NF_LOG_ERROR("can't persist edited metadata without a database");
                        return TaskStatus::Failed;
                }

                NfDatabase::Transaction transaction(m_database);
                if (!m_database->updateImageIptcMetadata(
                            m_photo.id().value(), m_metadata)
                    || (m_metadata.rating
                        && !m_database->setImagesRating(
                                {m_photo.id()}, *m_metadata.rating))
                    || (m_metadata.favorite
                        && !m_database->setImagesFavorite(
                                {m_photo.id()}, *m_metadata.favorite))) {
                        NF_LOG_ERROR("can't persist edited metadata for photo id: "
                                     << m_photo.id().value());
                        return TaskStatus::Failed;
                }
                transaction.commit();
        }

        return TaskStatus::Success;
}

NfPhotoId NfPhotoMetadataUpdateTask::photoId() const
{
        return m_photo.id();
}

} // namespace NfCore
