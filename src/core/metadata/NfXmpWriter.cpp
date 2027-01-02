/**
 * File name: NfXmpWriter.cpp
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

#include "NfXmpWriter.h"

#include "NfLogger.h"
#include "NfXmpNamespace.h"

#include <exiv2/exiv2.hpp>

#include <chrono>
#include <cmath>
#include <exception>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace NfCore {

namespace {

std::string xmpDate(std::chrono::system_clock::time_point value)
{
        const auto dayPoint = std::chrono::floor<std::chrono::days>(value);
        const std::chrono::year_month_day date{dayPoint};
        const std::chrono::hh_mm_ss time{value - dayPoint};

        std::ostringstream result;
        result << std::setfill('0')
               << std::setw(4) << static_cast<int>(date.year()) << '-'
               << std::setw(2) << static_cast<unsigned>(date.month()) << '-'
               << std::setw(2) << static_cast<unsigned>(date.day()) << 'T'
               << std::setw(2) << time.hours().count() << ':'
               << std::setw(2) << time.minutes().count() << ':'
               << std::setw(2) << time.seconds().count() << 'Z';

        return result.str();
}

std::string xmpCoordinate(double coordinate,
                          char positiveDirection,
                          char negativeDirection)
{
        const auto absolute = std::abs(coordinate);
        const auto degrees = static_cast<int>(absolute);
        const auto minutes = (absolute - degrees) * 60.0;

        std::ostringstream result;
        result << degrees << ", " << std::fixed
               << std::setprecision(5) << minutes
               << (std::signbit(coordinate)
                   ? negativeDirection : positiveDirection);

        return result.str();
}

void setIfNotEmpty(Exiv2::XmpData& data,
                   const char* key,
                   const std::string& value)
{
        if (!value.empty())
                data[key] = value;
}

void setIfPositive(Exiv2::XmpData& data,
                   const char* key,
                   const std::optional<double>& value)
{
        if (value && std::isfinite(*value) && *value > 0.0)
                data[key] = *value;
}

bool setKeywords(Exiv2::XmpData& xmp,
                 const std::vector<std::string>& keywords)
{
        Exiv2::XmpArrayValue subject(Exiv2::xmpBag);
        for (const auto& keyword : keywords) {
                if (subject.read(keyword) != 0) {
                        NF_LOG_ERROR("can't add XMP keyword: " << keyword);
                        return false;
                }
        }

        const Exiv2::XmpKey key{"Xmp.dc.subject"};
        const auto existing = xmp.findKey(key);
        if (existing != xmp.end())
                xmp.erase(existing);
        if (xmp.add(key, &subject) != 0) {
                NF_LOG_ERROR("can't write XMP keyword list");
                return false;
        }
        return true;
}

bool applyMetadata(Exiv2::XmpData& xmp,
                   const NfPhotoMetadata& metadata,
                   bool replaceIptc = false)
{
        setIfNotEmpty(xmp, "Xmp.dc.format", metadata.format);
        setIfNotEmpty(xmp, "Xmp.tiff.Make", metadata.cameraMaker);
        setIfNotEmpty(xmp, "Xmp.tiff.Model", metadata.cameraModel);
        setIfNotEmpty(xmp, "Xmp.exif.LensModel", metadata.lens);
        if (replaceIptc || !metadata.title.empty())
                xmp["Xmp.dc.title"] = metadata.title;
        if (replaceIptc || !metadata.description.empty())
                xmp["Xmp.dc.description"] = metadata.description;
        if (replaceIptc || !metadata.author.empty())
                xmp["Xmp.dc.creator"] = metadata.author;
        if (replaceIptc || !metadata.license.empty())
                xmp["Xmp.dc.rights"] = metadata.license;
        if ((replaceIptc || !metadata.keywords.empty())
            && !setKeywords(xmp, metadata.keywords))
                return false;
        if (metadata.favorite)
                xmp["Xmp.nfx.Favorite"] = *metadata.favorite ? "True" : "False";
        if (metadata.rating && *metadata.rating >= 0 && *metadata.rating <= 5)
                xmp["Xmp.xmp.Rating"] = *metadata.rating;
        if (metadata.dateTaken)
                xmp["Xmp.exif.DateTimeOriginal"] = xmpDate(*metadata.dateTaken);
        if (metadata.width && *metadata.width > 0)
                xmp["Xmp.exif.PixelXDimension"] = *metadata.width;
        if (metadata.height && *metadata.height > 0)
                xmp["Xmp.exif.PixelYDimension"] = *metadata.height;
        if (metadata.orientation && *metadata.orientation >= 1 && *metadata.orientation <= 8)
                xmp["Xmp.tiff.Orientation"] = *metadata.orientation;
        if (metadata.iso && *metadata.iso > 0)
                xmp["Xmp.exif.ISOSpeedRatings"] = *metadata.iso;
        setIfPositive(xmp, "Xmp.exif.FNumber", metadata.aperture);
        setIfPositive(xmp, "Xmp.exif.ExposureTime", metadata.shutterSpeed);
        setIfPositive(xmp, "Xmp.exif.FocalLength", metadata.focalLength);
        if (metadata.bitDepth && *metadata.bitDepth > 0)
                xmp["Xmp.exif.BitsPerSample"] = *metadata.bitDepth;
        if (metadata.colorSpace == "sRGB")
                xmp["Xmp.exif.ColorSpace"] = 1;
        else if (metadata.colorSpace == "Adobe RGB")
                xmp["Xmp.exif.ColorSpace"] = 2;

        if (metadata.hasGps
            && metadata.latitude
            && metadata.longitude
            && std::isfinite(*metadata.latitude)
            && std::isfinite(*metadata.longitude)
            && std::abs(*metadata.latitude) <= 90.0
            && std::abs(*metadata.longitude) <= 180.0) {
                xmp["Xmp.exif.GPSLatitude"] =
                        xmpCoordinate(*metadata.latitude, 'N', 'S');
                xmp["Xmp.exif.GPSLongitude"] =
                        xmpCoordinate(*metadata.longitude, 'E', 'W');
                if (metadata.altitude && std::isfinite(*metadata.altitude)) {
                        xmp["Xmp.exif.GPSAltitude"] = std::abs(*metadata.altitude);
                        xmp["Xmp.exif.GPSAltitudeRef"] =
                                *metadata.altitude < 0.0 ? 1 : 0;
                }
        }
        return true;
}

bool applyMetadataUpdate(Exiv2::XmpData& xmp,
                         const NfPhotoMetadataUpdate& update)
{
        if (update.title)
                xmp["Xmp.dc.title"] = *update.title;
        if (update.description)
                xmp["Xmp.dc.description"] = *update.description;
        if (update.author)
                xmp["Xmp.dc.creator"] = *update.author;
        if (update.license)
                xmp["Xmp.dc.rights"] = *update.license;
        if (update.favorite)
                xmp["Xmp.nfx.Favorite"] = *update.favorite ? "True" : "False";
        if (update.rating && *update.rating >= 0 && *update.rating <= 5)
                xmp["Xmp.xmp.Rating"] = *update.rating;
        return true;
}

bool writePacket(const Exiv2::XmpData& xmp,
                 const std::filesystem::path& outputFile)
{
        std::string packet;
        if (Exiv2::XmpParser::encode(packet, xmp) != 0) {
                NF_LOG_ERROR("can't encode XMP metadata for "
                             << outputFile);
                return false;
        }

        std::ofstream output(outputFile,
                             std::ios::binary
                             | std::ios::trunc);
        if (!output) {
                NF_LOG_ERROR("can't open XMP output file "
                             << outputFile);
                return false;
        }

        output.write(packet.data(),
                     static_cast<std::streamsize>(packet.size()));
        if (!output) {
                NF_LOG_ERROR("can't write XMP output file " << outputFile);
                return false;
        }

        return true;
}

} // namespace

bool NfXmpWriter::write(const NfPhotoMetadata& metadata,
                        const std::filesystem::path& outputFile,
                        bool replaceIptc)
{
        try {
                registerNfXmpNamespace();
                Exiv2::XmpData xmp;
                if (!applyMetadata(xmp, metadata, replaceIptc))
                        return false;
                return writePacket(xmp, outputFile);
        }
        catch (const Exiv2::Error& error) {
                NF_LOG_ERROR("can't generate XMP metadata for "
                             << outputFile
                             << ": " << error.what());
        }
        catch (const std::exception& error) {
                NF_LOG_ERROR("can't write XMP metadata to "
                             << outputFile
                             << ": " << error.what());
        }

        return false;
}

bool NfXmpWriter::write(const NfPhotoMetadataUpdate& update,
                        const std::filesystem::path& outputFile)
{
        try {
                registerNfXmpNamespace();
                Exiv2::XmpData xmp;
                if (!applyMetadataUpdate(xmp, update))
                        return false;
                return writePacket(xmp, outputFile);
        }
        catch (const Exiv2::Error& error) {
                NF_LOG_ERROR("can't generate XMP metadata for "
                             << outputFile
                             << ": " << error.what());
        }
        catch (const std::exception& error) {
                NF_LOG_ERROR("can't write XMP metadata to "
                             << outputFile
                             << ": " << error.what());
        }

        return false;
}

bool NfXmpWriter::update(const NfPhotoMetadata& metadata,
                         const std::filesystem::path& outputFile,
                         bool replaceIptc)
{
        try {
                registerNfXmpNamespace();
                std::ifstream input(outputFile, std::ios::binary);
                if (!input) {
                        NF_LOG_ERROR("can't open XMP input file "
                                     << outputFile);
                        return false;
                }

                const std::string packet{
                        std::istreambuf_iterator<char>{input},
                        std::istreambuf_iterator<char>{}};
                if (input.bad()) {
                        NF_LOG_ERROR("can't read XMP input file "
                                     << outputFile);
                        return false;
                }
                input.close();

                Exiv2::XmpData xmp;
                if (Exiv2::XmpParser::decode(xmp, packet) != 0) {
                        NF_LOG_ERROR("can't decode XMP metadata from "
                                     << outputFile);
                        return false;
                }

                if (!applyMetadata(xmp, metadata, replaceIptc))
                        return false;

                return writePacket(xmp, outputFile);
        }
        catch (const Exiv2::Error& error) {
                NF_LOG_ERROR("can't update XMP metadata in "
                             << outputFile
                             << ": " << error.what());
        }
        catch (const std::exception& error) {
                NF_LOG_ERROR("can't update XMP metadata in "
                             << outputFile
                             << ": " << error.what());
        }

        return false;
}

bool NfXmpWriter::update(const NfPhotoMetadataUpdate& update,
                         const std::filesystem::path& outputFile)
{
        try {
                registerNfXmpNamespace();
                std::ifstream input(outputFile, std::ios::binary);
                if (!input) {
                        NF_LOG_ERROR("can't open XMP input file "
                                     << outputFile);
                        return false;
                }

                const std::string packet{
                        std::istreambuf_iterator<char>{input},
                        std::istreambuf_iterator<char>{}};
                if (input.bad()) {
                        NF_LOG_ERROR("can't read XMP input file "
                                     << outputFile);
                        return false;
                }
                input.close();

                Exiv2::XmpData xmp;
                if (Exiv2::XmpParser::decode(xmp, packet) != 0) {
                        NF_LOG_ERROR("can't decode XMP metadata from "
                                     << outputFile);
                        return false;
                }
                if (!applyMetadataUpdate(xmp, update))
                        return false;
                return writePacket(xmp, outputFile);
        }
        catch (const Exiv2::Error& error) {
                NF_LOG_ERROR("can't update XMP metadata in "
                             << outputFile
                             << ": " << error.what());
        }
        catch (const std::exception& error) {
                NF_LOG_ERROR("can't update XMP metadata in "
                             << outputFile
                             << ": " << error.what());
        }

        return false;
}

} // namespace NfCore
