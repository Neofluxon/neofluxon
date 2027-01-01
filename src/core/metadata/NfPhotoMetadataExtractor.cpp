/**
 * File name: NfPhotoMetadataExtractor.cpp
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

#include "NfPhotoMetadataExtractor.h"
#include "NfImageDecoderFactory.h"
#include "NfImageDecoder.h"
#include "NfLogger.h"
#include "NfSidecar.h"
#include "NfStringUtils.h"

#include <chrono>
#include <filesystem>

namespace NfCore {

namespace {

template<typename T>
void fillIfMissing(std::optional<T>& destination,
                   const std::optional<T>& source)
{
        if (!destination && source)
                destination = source;
}

void fillIfMissing(std::string& destination, const std::string& source)
{
        if (destination.empty())
                destination = source;
}

void mergeSidecarMetadata(NfPhotoMetadata& metadata,
                          const NfPhotoMetadata& sidecarMetadata,
                          bool overwriteExisting)
{
        const auto merge = [overwriteExisting](auto& destination,
                                               const auto& source) {
                if (source && (overwriteExisting || !destination))
                        destination = source;
        };
        const auto mergeString = [overwriteExisting](std::string& destination,
                                                     const std::string& source) {
                if (!source.empty() && (overwriteExisting || destination.empty()))
                        destination = source;
        };
        merge(metadata.width, sidecarMetadata.width);
        merge(metadata.height, sidecarMetadata.height);
        mergeString(metadata.format, sidecarMetadata.format);
        merge(metadata.fileSize, sidecarMetadata.fileSize);
        merge(metadata.dateTaken, sidecarMetadata.dateTaken);
        mergeString(metadata.cameraMaker, sidecarMetadata.cameraMaker);
        mergeString(metadata.cameraModel, sidecarMetadata.cameraModel);
        mergeString(metadata.lens, sidecarMetadata.lens);
        merge(metadata.cameraAspectRatio, sidecarMetadata.cameraAspectRatio);
        merge(metadata.iso, sidecarMetadata.iso);
        merge(metadata.aperture, sidecarMetadata.aperture);
        merge(metadata.shutterSpeed, sidecarMetadata.shutterSpeed);
        merge(metadata.focalLength, sidecarMetadata.focalLength);
        merge(metadata.latitude, sidecarMetadata.latitude);
        merge(metadata.longitude, sidecarMetadata.longitude);
        merge(metadata.altitude, sidecarMetadata.altitude);
        merge(metadata.rating, sidecarMetadata.rating);
        if (!sidecarMetadata.iptc_keywords.empty()
            && (overwriteExisting || metadata.iptc_keywords.empty()))
                metadata.iptc_keywords = sidecarMetadata.iptc_keywords;
        merge(metadata.favorite, sidecarMetadata.favorite);
        merge(metadata.pickStatus, sidecarMetadata.pickStatus);
        mergeString(metadata.iptc_title, sidecarMetadata.iptc_title);
        mergeString(metadata.iptc_description, sidecarMetadata.iptc_description);
        mergeString(metadata.iptc_author, sidecarMetadata.iptc_author);
        mergeString(metadata.iptc_license, sidecarMetadata.iptc_license);
        merge(metadata.bitDepth, sidecarMetadata.bitDepth);
        mergeString(metadata.colorSpace, sidecarMetadata.colorSpace);
        merge(metadata.orientation, sidecarMetadata.orientation);
        metadata.hasGps = metadata.hasGps || sidecarMetadata.hasGps;
}

std::optional<NfPhotoMetadata> readSidecarMetadata(const NfPhoto& photo)
{
        const NfSidecar sidecar(photo);
        std::error_code error;
        if (sidecar.path().empty()
            || !std::filesystem::exists(sidecar.path(), error)) {
                if (error)
                        NF_LOG_ERROR("can't check for XMP sidecar " << sidecar.path()
                                     << ": " << error.message());
                return std::nullopt;
        }

        NfPhotoMetadata sidecarMetadata;
        if (sidecar.read(sidecarMetadata))
                return sidecarMetadata;

        return std::nullopt;
}

void loadSidecarMetadata(const NfPhoto& photo,
                         NfPhotoMetadata& metadata,
                         bool overwriteExisting)
{
        if (auto sidecarMetadata = readSidecarMetadata(photo))
                mergeSidecarMetadata(metadata, *sidecarMetadata, overwriteExisting);
}

} // namespace

NfPhotoMetadataExtractor::NfPhotoMetadataExtractor(
        const NfPhoto& photo,
        bool loadSidecars,
        bool overwriteExistingMetadata)
        : m_photo{photo}
        , m_loadSidecars{loadSidecars}
        , m_overwriteExistingMetadata{overwriteExistingMetadata}
{
}

std::optional<NfPhotoSummary> NfPhotoMetadataExtractor::summaryInfo() const
{
        auto photoMetadata = metadata();
        if (!photoMetadata)
                return std::nullopt;

        NfPhotoSummary info;
        info.dateTaken = photoMetadata->dateTaken.value_or(
                std::chrono::system_clock::time_point{});
        info.cameraMaker = std::move(photoMetadata->cameraMaker);
        info.cameraModel = std::move(photoMetadata->cameraModel);
        info.lens = std::move(photoMetadata->lens);
        info.iso = photoMetadata->iso.value_or(-1);
        info.aperture = photoMetadata->aperture.value_or(0.0);
        info.shutterSpeed = photoMetadata->shutterSpeed.value_or(0.0);
        info.focalLength = photoMetadata->focalLength.value_or(0.0);
        info.rating = photoMetadata->rating.value_or(0);
        info.favorite = photoMetadata->favorite.value_or(false);
        info.pickStatus = photoMetadata->pickStatus.value_or(0);
        info.hasExif = photoMetadata->hasExif;

        return info;
}

std::optional<NfPhotoSummary> NfPhotoMetadataExtractor::sidecarSummaryInfo() const
{
        if (!m_loadSidecars)
                return std::nullopt;
        auto photoMetadata = readSidecarMetadata(m_photo);
        if (!photoMetadata)
                return std::nullopt;

        NfPhotoSummary info;
        info.rating = photoMetadata->rating.value_or(0);
        info.favorite = photoMetadata->favorite.value_or(false);
        info.pickStatus = photoMetadata->pickStatus.value_or(0);

        return info;
}

std::optional<NfPhotoMetadata> NfPhotoMetadataExtractor::metadata() const
{
        auto decoder = NfImageDecoderFactory::createDecoder(m_photo);
        if (!decoder)
                return std::nullopt;

        auto metadata = decoder->metadata();
        if (!metadata)
                return std::nullopt;

        if (metadata->cameraMaker == "--" || metadata->cameraMaker == "-") {
                metadata->cameraMaker = "";
                metadata->cameraModel = "";
        }

        if (m_loadSidecars)
                loadSidecarMetadata(m_photo, *metadata, m_overwriteExistingMetadata);
        metadata->cameraMaker = NfStringUtils::trim(metadata->cameraMaker);
        metadata->cameraModel = NfStringUtils::trim(metadata->cameraModel);
        metadata->cameraModel = NfStringUtils::removePrefix(metadata->cameraModel,
                                                            metadata->cameraMaker);
        metadata->cameraModel = NfStringUtils::trim(metadata->cameraModel);

        return metadata;
}

} // namespace NfCore
