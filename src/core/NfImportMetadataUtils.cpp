/**
 * File name: NfImportMetadataUtils.cpp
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

#include "NfImportMetadataUtils.h"

#include "NfLogger.h"
#include "metadata/NfPhotoMetadataExtractor.h"
#include "metadata/NfSidecar.h"

#include <filesystem>

namespace NfCore {

NfPhotoMetadata metadataForImport(const NfPhoto& photo,
                                  const NfImportOptions& options)
{
        NfPhotoMetadataExtractor extractor(
                photo, options.loadSidecars, options.overwriteExistingMetadata);
        return extractor.metadata().value_or(NfPhotoMetadata{});
}

void applyImportOptions(NfPhoto& photo,
                        NfPhotoMetadata& metadata,
                        const NfImportOptions& options)
{
        if (options.rating) {
                photo.setRating(*options.rating);
                metadata.rating = photo.rating();
        }
        if (options.favorite) {
                photo.setFavorite(*options.favorite);
                metadata.favorite = photo.isFavorite();
        }
        if (options.title)
                metadata.title = *options.title;
        if (options.creator)
                metadata.author = *options.creator;
        if (options.copyright)
                metadata.license = *options.copyright;
        if (options.keywords)
                metadata.tags = *options.keywords;
        if (options.caption)
                metadata.description = *options.caption;
}

bool writeImportSidecar(const NfPhoto& photo,
                        const NfImportOptions& options)
{
        if (!options.rating && !options.favorite
            && !options.title && !options.creator && !options.copyright
            && !options.keywords && !options.caption)
                return true;

        NfPhotoMetadata metadata;
        metadata.rating = options.rating;
        metadata.favorite = options.favorite;
        if (options.title)
                metadata.title = *options.title;
        if (options.creator)
                metadata.author = *options.creator;
        if (options.copyright)
                metadata.license = *options.copyright;
        if (options.keywords)
                metadata.tags = *options.keywords;
        if (options.caption)
                metadata.description = *options.caption;

        const NfSidecar sidecar(photo);
        std::error_code error;
        const bool exists = std::filesystem::exists(sidecar.path(), error);
        if (error) {
                NF_LOG_ERROR("can't check import sidecar "
                             << sidecar.path() << ": " << error.message());
                return false;
        }

        const bool written = exists
                ? sidecar.update(metadata)
                : sidecar.write(metadata);
        if (!written)
                NF_LOG_ERROR("can't apply import metadata to sidecar "
                             << sidecar.path());
        return written;
}

bool replacesImportKeywords(const NfImportOptions& options)
{
        return options.overwriteExistingMetadata || options.keywords.has_value();
}

} // namespace NfCore
