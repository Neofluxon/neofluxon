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

#include "NfLogger.h"
#include "NfSidecar.h"

#include <filesystem>

namespace NfCore {

NfPhotoMetadataUpdateTask::NfPhotoMetadataUpdateTask(
        const NfPhoto& photo,
        const NfPhotoMetadata& metadata)
        : m_photo{photo}
        , m_metadata{metadata}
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
                ? sidecar.update(m_metadata)
                : sidecar.write(m_metadata);
        if (!updated) {
                NF_LOG_ERROR("can't update XMP sidecar " << sidecar.path());
                return TaskStatus::Failed;
        }

        return TaskStatus::Success;
}

NfPhotoId NfPhotoMetadataUpdateTask::photoId() const
{
        return m_photo.id();
}

} // namespace NfCore
