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
                          const NfPhotoMetadata& sidecarMetadata)
{
        fillIfMissing(metadata.width, sidecarMetadata.width);
        fillIfMissing(metadata.height, sidecarMetadata.height);
        fillIfMissing(metadata.format, sidecarMetadata.format);
        fillIfMissing(metadata.fileSize, sidecarMetadata.fileSize);
        fillIfMissing(metadata.dateTaken, sidecarMetadata.dateTaken);
        fillIfMissing(metadata.cameraMaker, sidecarMetadata.cameraMaker);
        fillIfMissing(metadata.cameraModel, sidecarMetadata.cameraModel);
        fillIfMissing(metadata.lens, sidecarMetadata.lens);
        fillIfMissing(metadata.cameraAspectRatio, sidecarMetadata.cameraAspectRatio);
        fillIfMissing(metadata.iso, sidecarMetadata.iso);
        fillIfMissing(metadata.aperture, sidecarMetadata.aperture);
        fillIfMissing(metadata.shutterSpeed, sidecarMetadata.shutterSpeed);
        fillIfMissing(metadata.focalLength, sidecarMetadata.focalLength);
        fillIfMissing(metadata.latitude, sidecarMetadata.latitude);
        fillIfMissing(metadata.longitude, sidecarMetadata.longitude);
        fillIfMissing(metadata.altitude, sidecarMetadata.altitude);
        fillIfMissing(metadata.rating, sidecarMetadata.rating);
        fillIfMissing(metadata.tags, sidecarMetadata.tags);
        fillIfMissing(metadata.favorite, sidecarMetadata.favorite);
        fillIfMissing(metadata.pickStatus, sidecarMetadata.pickStatus);
        fillIfMissing(metadata.title, sidecarMetadata.title);
        fillIfMissing(metadata.description, sidecarMetadata.description);
        fillIfMissing(metadata.author, sidecarMetadata.author);
        fillIfMissing(metadata.license, sidecarMetadata.license);
        fillIfMissing(metadata.bitDepth, sidecarMetadata.bitDepth);
        fillIfMissing(metadata.colorSpace, sidecarMetadata.colorSpace);
        fillIfMissing(metadata.orientation, sidecarMetadata.orientation);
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

void loadSidecarMetadata(const NfPhoto& photo, NfPhotoMetadata& metadata)
{
        if (auto sidecarMetadata = readSidecarMetadata(photo))
                mergeSidecarMetadata(metadata, *sidecarMetadata);
}

} // namespace

NfPhotoMetadataExtractor::NfPhotoMetadataExtractor(const NfPhoto& photo)
        : m_photo{photo}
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

        loadSidecarMetadata(m_photo, *metadata);
        metadata->cameraMaker = NfStringUtils::trim(metadata->cameraMaker);
        metadata->cameraModel = NfStringUtils::trim(metadata->cameraModel);
        metadata->cameraModel = NfStringUtils::removePrefix(metadata->cameraModel,
                                                            metadata->cameraMaker);
        metadata->cameraModel = NfStringUtils::trim(metadata->cameraModel);

        return metadata;
}

} // namespace NfCore
