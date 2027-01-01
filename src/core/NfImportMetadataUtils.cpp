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

#include <cctype>
#include <filesystem>
#include <string_view>
#include <vector>

namespace NfCore {

namespace {

std::vector<std::string> splitKeywords(std::string_view keywordText)
{
        std::vector<std::string> keywords;
        std::size_t start = 0;
        while (start < keywordText.size()) {
                const auto separator = keywordText.find(',', start);
                const auto end = separator == std::string_view::npos
                        ? keywordText.size() : separator;
                auto first = keywordText.data() + start;
                auto last = keywordText.data() + end;
                while (first != last
                       && std::isspace(static_cast<unsigned char>(*first)))
                        ++first;
                while (last != first
                       && std::isspace(static_cast<unsigned char>(last[-1])))
                        --last;
                if (first != last)
                        keywords.emplace_back(first, last);
                if (separator == std::string_view::npos)
                        break;
                start = separator + 1;
        }
        return keywords;
}

void setKeywords(NfPhotoMetadata& metadata, const std::string& keywordText)
{
        metadata.iptc_keywords = splitKeywords(keywordText);
}

} // namespace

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
                metadata.iptc_title = *options.title;
        if (options.creator)
                metadata.iptc_author = *options.creator;
        if (options.copyright)
                metadata.iptc_license = *options.copyright;
        if (options.keywords)
                setKeywords(metadata, *options.keywords);
        if (options.caption)
                metadata.iptc_description = *options.caption;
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
                metadata.iptc_title = *options.title;
        if (options.creator)
                metadata.iptc_author = *options.creator;
        if (options.copyright)
                metadata.iptc_license = *options.copyright;
        if (options.keywords)
                setKeywords(metadata, *options.keywords);
        if (options.caption)
                metadata.iptc_description = *options.caption;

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
