/**
 * File name: NfPhotoMetadataUpdateTask.h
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

#ifndef NF_PHOTO_METADATA_UPDATE_TASK_H
#define NF_PHOTO_METADATA_UPDATE_TASK_H

#include "NfPhoto.h"
#include "NfPhotoMetadata.h"
#include "NfTask.h"

#include <cstdint>
#include <optional>

namespace NfCore {

class NfDatabase;

class NfPhotoMetadataUpdateTask : public NfTask {
public:
        enum class Operation {
                UpdateIptcMetadata,
                SetRating,
                SetFavorite,
                AddKeyword,
                RemoveKeyword,
                All
        };

        NfPhotoMetadataUpdateTask(const NfPhoto& photo,
                                  const NfPhotoMetadata& metadata,
                                  NfDatabase* database,
                                  Operation operation = Operation::All,
                                  std::optional<std::int64_t> keywordId = std::nullopt);
        TaskStatus execute() override;
        const NfPhoto& photo() const;

private:
        NfPhoto m_photo;
        NfPhotoMetadata m_metadata;
        NfDatabase* m_database;
        Operation m_operation;
        std::optional<std::int64_t> m_keywordId;
};

} // namespace NfCore

#endif // NF_PHOTO_METADATA_UPDATE_TASK_H
