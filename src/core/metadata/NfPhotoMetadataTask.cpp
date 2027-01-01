/**
 * File name: NfPhotoMetadataTask.cpp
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

#include "NfPhotoMetadataTask.h"
#include "NfDatabase.h"
#include "NfPhotoMetadata.h"
#include "NfPhotoMetadataExtractor.h"
#include "NfLogger.h"

namespace NfCore {

NfPhotoMetadataTask::NfPhotoMetadataTask(const NfPhoto& photo,
                                         NfDatabase* database)
        : m_photo{photo}
        , m_database{database}
{
}

NfPhotoMetadataTask::~NfPhotoMetadataTask() = default;

NfPhotoMetadataTask::TaskStatus NfPhotoMetadataTask::execute()
{
        NfPhotoMetadataExtractor extractor(m_photo);
        auto metadata = extractor.metadata();
        if (!metadata) {
                NF_LOG_ERROR("can't extract metadata for : " << m_photo.path());
                return TaskStatus::Failed;
        }

        if (m_database) {
                NfDatabase::Transaction tx(
                        m_database, NfDatabase::Transaction::Mode::LockOnly);
                NfPhotoMetadata databaseMetadata;
                if (m_database->getImageIptcMetadata(
                            m_photo.id().value(), databaseMetadata)) {
                        if (!databaseMetadata.iptc_title.empty())
                                metadata->iptc_title = std::move(databaseMetadata.iptc_title);
                        if (!databaseMetadata.iptc_author.empty())
                                metadata->iptc_author = std::move(databaseMetadata.iptc_author);
                        if (!databaseMetadata.iptc_license.empty())
                                metadata->iptc_license = std::move(databaseMetadata.iptc_license);
                        if (!databaseMetadata.iptc_description.empty())
                                metadata->iptc_description =
                                        std::move(databaseMetadata.iptc_description);
                        metadata->keywordsPaths =
                                std::move(databaseMetadata.keywordsPaths);
                }
        }

        m_metadata = std::make_unique<NfPhotoMetadata>(std::move(*metadata));

        return TaskStatus::Success;
}

std::unique_ptr<NfPhotoMetadata> NfPhotoMetadataTask::takeMetadata()
{
        return std::move(m_metadata);
}

NfPhotoId NfPhotoMetadataTask::photoId() const
{
        return m_photo.id();
}

} // namespace NfCore
