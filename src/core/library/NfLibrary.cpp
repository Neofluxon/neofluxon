/**
 * File name: NfLibrary.cpp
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

#include "NfLibrary.h"
#include "NfSourceRecords.h"
#include "NfLibraryRepresentation.h"
#include "NfDatabase.h"
#include "NfPhoto.h"
#include "NfPhotoMetadataExtractor.h"
#include "NfLibraryQuery.h"
#include "NfPhotoSummary.h"
#include "NfLogger.h"

#include <algorithm>

namespace NfCore {

NfLibrary::NfLibrary(NfDatabase *db, int64_t id)
        : m_db{db}
        , m_id{id}
{
}

NfLibrary::~NfLibrary()
{
}

int64_t NfLibrary::id() const
{
        return m_id;
}

std::string NfLibrary::name() const noexcept
{
        using Mode = NfDatabase::Transaction::Mode;
        NfDatabase::Transaction tx(m_db, Mode::LockOnly);
        return m_db->library(m_id)->name;
}

std::vector<std::unique_ptr<NfLibraryRepresentation>>NfLibrary::representations() const
{
        std::vector<std::unique_ptr<NfLibraryRepresentation>> reps;
        using RepT = NfLibraryRepresentation::RepresentationType;

        reps.push_back(std::make_unique<NfLibraryRepresentation>(m_db, m_id,
                                                                 RepT::DateTime));
        reps.push_back(std::make_unique<NfLibraryRepresentation>(m_db, m_id,
                                                                 RepT::Canonical));
        reps.push_back(std::make_unique<NfLibraryRepresentation>(m_db, m_id,
                                                                 RepT::Equipment));
        reps.push_back(std::make_unique<NfLibraryRepresentation>(m_db, m_id,
                                                                 RepT::Keywords));
        //reps.push_back(std::make_unique<NfLibraryRepresentation>(m_db, m_id,
        //                                                         RepT::Collections));

        return reps;
}

std::optional<NfDateRange> NfLibrary::dateTimeRange() const
{
        return m_db->getDateTimeRange(m_id);
}

bool NfLibrary::addFolder(const std::filesystem::path& folder)
{
        NfDatabase::Transaction tx(m_db);
        auto folderId = m_db->addFolder(folder, id());
        if (folderId < 0) {
                NF_LOG_ERROR("Failed to add folder: " << folder);
                return false;
        }

        tx.commit();

        return true;
}

bool NfLibrary::addPhoto(const NfPhoto& photo)
{
        NF_LOG_DEBUG("add photo: " << photo.path());
        if (!photo.isValid()) {
                NF_LOG_ERROR("invalid photo: " << photo.path());
                return false;
        }

        NfDatabase::Transaction tx(m_db);
        const auto folderId = m_db->addFolder(photo.path().parent_path(), id());
        if (folderId < 0) {
                NF_LOG_ERROR("Failed to add folder: " << photo.path());
                return false;
        }

        NF_LOG_DEBUG("folder id: " << folderId);

        int cameraId = storeCamera(photo.cameraMaker(),
                                   photo.cameraModel());
        int lensId   = storeLens(photo.lens());
        const auto photoId = m_db->addImage(photo.id().value(),
                                            folderId,
                                            photo.name(),
                                            photo.format(),
                                            photo.sizeOnDisk(),
                                            photo.dateTaken().time_since_epoch().count(),
                                            cameraId,
                                            lensId,
                                            photo.isFavorite(),
                                            photo.rating(),
                                            id());

        if (photoId < 0) {
                NF_LOG_ERROR("Failed to add photo entry: " << photo.path());
                return false;
        }

        tx.commit();

        NF_LOG_DEBUG("photo added: " << photo.path());

        return true;
}

bool NfLibrary::savePhotoIptcMetadata(
        std::uint64_t photoId,
        const NfPhotoMetadata& metadata,
        bool overwriteExisting,
        bool replaceKeywords)
{
        NfDatabase::Transaction tx(m_db);
        if (!m_db->saveImageIptcMetadata(
                    photoId, metadata, overwriteExisting, replaceKeywords)) {
                NF_LOG_ERROR("failed to save IPTC metadata for photo id: "
                             << photoId);
                return false;
        }
        tx.commit();
        return true;
}

std::vector<NfPhoto> NfLibrary::queryPhotos(const NfLibraryQuery &query) const
{
        using RepresentationType = NfLibraryRepresentation::RepresentationType;

        std::vector<NfPhoto> result;
        auto repType = query.representationType;

        switch (repType) {
        case RepresentationType::DateTime:
        case RepresentationType::Canonical:
        case RepresentationType::Equipment:
        case RepresentationType::Collections:
        case RepresentationType::Keywords:
                break;
        default:
                break;
        }

        NF_LOG_DEBUG("library id: " << m_id);
        NF_LOG_DEBUG("repType: " << static_cast<int>(repType));

        auto rep = std::make_unique<NfLibraryRepresentation>(m_db, m_id, repType);
        auto photos = rep->queryPhotos(query);

        result.insert(result.end(),
                      std::make_move_iterator(photos.begin()),
                      std::make_move_iterator(photos.end()));

        return result;
}

bool NfLibrary::folderExists(std::filesystem::path &folder) const
{
        using Mode = NfDatabase::Transaction::Mode;
        NfDatabase::Transaction tx(m_db, Mode::LockOnly);
        return m_db->getFolderIdByPath(folder, id()) != -1;
}

bool NfLibrary::setImageFavorite(const NfPhotoId& photoId, bool favorite)
{
        NfDatabase::Transaction tx(m_db);
        if (!m_db->setImagesFavorite({photoId}, favorite)) {
                NF_LOG_ERROR("Failed to set favorite for photo id: "
                             << photoId.value());
                return false;
        }

        tx.commit();

        return true;
}

bool NfLibrary::setImageRating(const NfPhotoId& photoId, int rating)
{
        NfDatabase::Transaction tx(m_db);
        if (!m_db->setImagesRating({photoId}, rating)) {
                NF_LOG_ERROR("Failed to set rating for photo id: "
                             << photoId.value());
                return false;
        }

        tx.commit();
        return true;
}

int64_t NfLibrary::storeCamera(std::string_view maker,
                               std::string_view model)
{
        if (maker.empty())
                return -1;

        auto cameraId = m_db->addCamera(maker, model);
        if (cameraId < 0) {
                NF_LOG_ERROR("Database error writing camera details: "
                             << maker << " " << model);
                return -2;
        }

        return cameraId;
}

int64_t NfLibrary::storeLens(std::string_view lensName)
{
        if (lensName.empty())
                return -1;

        auto lensId = m_db->addLens(lensName);
        if (lensId < 0) {
                NF_LOG_ERROR("Database error writing lens details: " << lensName);
                return -2;
        }

        return lensId;
}

} // namespace NfCore
