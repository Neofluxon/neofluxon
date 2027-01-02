/**
 * File name: NfPhotoMetadata.h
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

#ifndef NF_PHOTO_METADATA_H
#define NF_PHOTO_METADATA_H

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace NfCore {

struct NfKeywordPath
{
        std::int64_t id{};
        std::string path;
};

enum class NfMetadataPersistence {
        SidecarOnly,
        SidecarAndDatabase
};

enum class NfMetadataUpdateError {
        None,
        SidecarAccess,
        SidecarWrite,
        DatabaseRatingUpdate,
        DatabaseFavoriteUpdate,
        DatabaseIptcUpdate,
        KeywordUpdate,
        Cancelled,
        Unknown
};

struct NfPhotoMetadata
{
        // Image
        std::optional<int> width;
        std::optional<int> height;
        std::string format{};
        std::optional<std::int64_t> fileSize;

        // Capture
        std::optional<std::chrono::system_clock::time_point> dateTaken;
        std::string cameraMaker{};
        std::string cameraModel{};
        std::string lens{};
        std::optional<double> cameraAspectRatio;
        std::optional<int> iso;
        std::optional<double> aperture;
        std::optional<double> shutterSpeed;
        std::optional<double> focalLength;

        // Location
        std::optional<double> latitude;
        std::optional<double> longitude;
        std::optional<double> altitude;
        bool hasGps = false;

        // Organization
        std::optional<int> rating;
        std::optional<bool> favorite;
        std::optional<int> pickStatus;
        std::vector<std::string> keywords;
        std::vector<NfKeywordPath> keywordsPaths;

        // Description
        std::string title{};
        std::string description{};
        std::string author{};
        std::string license{};

        // Technical
        std::optional<int> bitDepth;
        std::string colorSpace{};
        std::optional<int> orientation;

        // Availability
        bool hasExif = false;
};

struct NfPhotoMetadataUpdate
{
        std::optional<int> rating;
        std::optional<bool> favorite;
        std::optional<std::string> title;
        std::optional<std::string> description;
        std::optional<std::string> author;
        std::optional<std::string> license;
        std::vector<NfKeywordPath> keywordPaths;
        bool addKeywords{false};
};

} // namespace NfCore

#endif // NF_PHOTO_METADATA_H
