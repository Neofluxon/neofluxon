/**
 * File name: NfPhoto.cpp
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

#include "NfPhoto.h"
#include "NfSupportedFormats.h"
#include "utils/NfFileUtils.h"
#include "NfPhotoMetadataExtractor.h"
#include "NfScopedTimer.h"

#include <algorithm>

namespace NfCore {

NfPhoto::NfPhoto(const std::filesystem::path &filePath)
        : m_filePath{filePath}
        , m_photoId{filePath}
{
}

const std::filesystem::path& NfPhoto::path() const
{
        return m_filePath;
}

const NfPhotoId& NfPhoto::id() const
{
        return m_photoId;
}

void NfPhoto::setName(std::string_view name)
{
        m_name = name;
}

const std::string& NfPhoto::name() const
{
        return m_name;
}

void NfPhoto::setSizeOnDisk(std::uintmax_t size)
{
        m_sizeOnDisk = size;
}

std::uintmax_t NfPhoto::sizeOnDisk() const
{
        return m_sizeOnDisk;
}

void NfPhoto::setFormat(PhotoFormat format)
{
        m_format = format;
}

NfPhoto::PhotoFormat NfPhoto::format() const
{
        return m_format;
}

void NfPhoto::setDateTaken(const std::chrono::system_clock::time_point &date)
{
        m_dateTaken = date;
}

const std::chrono::system_clock::time_point& NfPhoto::dateTaken() const
{
        return m_dateTaken;
}

void NfPhoto::setCameraMaker(std::string_view maker)
{
        m_cameraMaker = maker;
}

const std::string& NfPhoto::cameraMaker() const
{
        return m_cameraMaker;
}

void NfPhoto::setCameraModel(std::string_view model)
{
        m_cameraModel = model;
}

const std::string& NfPhoto::cameraModel() const
{
        return m_cameraModel;
}

void NfPhoto::setLens(std::string_view lens)
{
        m_lens = lens;
}

const std::string& NfPhoto::lens() const
{
        return m_lens;
}

bool NfPhoto::isValid() const
{
        return id().isValid()
                && !m_name.empty()
                && m_sizeOnDisk != 0
                && m_format != PhotoFormat::Unknown;
}

bool NfPhoto::loadSummary(bool fileSystemOnly,
                          bool loadSidecars,
                          bool overwriteExistingMetadata)
{
        NfScopedTimer timer{"NfPhoto::loadSummary: ",
                            m_filePath};
        if (m_filePath.empty() || !m_photoId.isValid())
                return false;

        std::error_code ec;
        auto exists = NfFileUtils::fileExists(m_filePath, ec);
        if (ec || !exists)
                return false;

        m_name = NfFileUtils::pathToUtf8(m_filePath.filename());
        if (m_name.empty())
                return false;

        m_sizeOnDisk = NfFileUtils::fileSize(m_filePath).value_or(0);
        if (m_sizeOnDisk == 0)
                return false;

        m_format = determineFormat(m_filePath);
        if (m_format == PhotoFormat::Unknown)
                return false;

        if (fileSystemOnly) {
                m_dateTaken = NfFileUtils::modificationTime(m_filePath).value_or(
                                         std::chrono::system_clock::time_point{}
                              );
                NfPhotoMetadataExtractor extractor(
                        *this, loadSidecars, overwriteExistingMetadata);
                if (auto summary = extractor.sidecarSummaryInfo()) {
                        setRating(summary->rating);
                        setFavorite(summary->favorite);
                        setPickStatus(summary->pickStatus);
                }
         } else {
                NfPhotoMetadataExtractor extractor(
                        *this, loadSidecars, overwriteExistingMetadata);
                auto summary = extractor.summaryInfo();
                if (summary) {
                        m_dateTaken = summary->dateTaken;
                        m_cameraMaker = summary->cameraMaker;
                        m_cameraModel = summary->cameraModel;
                        m_lens = summary->lens;
                        setRating(summary->rating);
                        setFavorite(summary->favorite);
                        setPickStatus(summary->pickStatus);
                }
        }

        return true;
}

void NfPhoto::setFavorite(bool favorite)
{
        m_favorite = favorite;
}

bool NfPhoto::isFavorite() const
{
        return m_favorite;
}

void NfPhoto::setRating(int rating)
{
        m_rating = std::clamp(rating, 0, 5);
}

int NfPhoto::rating() const
{
        return m_rating;
}

void NfPhoto::setPickStatus(int pickStatus)
{
        m_pickStatus = std::clamp(pickStatus, -1, 1);
}

int NfPhoto::pickStatus() const
{
        return m_pickStatus;
}

NfPhoto NfPhoto::relocate(const std::filesystem::path &newPath) const
{
        NfPhoto relocatedPhoto = *this;
        relocatedPhoto.m_filePath = newPath;
        relocatedPhoto.m_photoId = NfPhotoId{newPath};
        relocatedPhoto.m_name = NfFileUtils::pathToUtf8(newPath.filename());

        return relocatedPhoto;
}

NfPhoto::PhotoFormat NfPhoto::determineFormat(const std::filesystem::path& path)
{
        auto ext = path.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

        const auto supportedFormat = NfSupportedFormats::all.find(ext);
        if (supportedFormat != NfSupportedFormats::all.end())
                return supportedFormat->second;

        return PhotoFormat::Unknown;
}

} // namespace NfCore
