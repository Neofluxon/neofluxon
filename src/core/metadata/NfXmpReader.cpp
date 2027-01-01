/**
 * File name: NfXmpReader.cpp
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

#include "NfXmpReader.h"

#include "NfLogger.h"
#include "NfXmpNamespace.h"
#include "utils/NfTimeUtils.h"

#include <exiv2/exiv2.hpp>

#include <charconv>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace NfCore {

namespace {

std::string xmpString(const Exiv2::XmpData& data, const char* key)
{
        const auto iterator = data.findKey(Exiv2::XmpKey(key));
        return iterator == data.end() ? std::string{} : iterator->toString(0);
}

std::vector<std::string> xmpKeywords(const Exiv2::XmpData& data)
{
        const auto iterator = data.findKey(Exiv2::XmpKey("Xmp.dc.subject"));
        if (iterator == data.end())
                return {};

        std::vector<std::string> result;
        for (long i = 0; i < iterator->count(); ++i) {
                const auto keyword = iterator->toString(i);
                if (!keyword.empty())
                        result.push_back(keyword);
        }
        return result;
}

std::optional<int> parseInteger(const std::string& value)
{
        int result{};
        const auto* first = value.data();
        const auto* last = first + value.size();
        const auto conversion = std::from_chars(first, last, result);
        if (conversion.ec != std::errc{} || conversion.ptr != last)
                return std::nullopt;
        return result;
}

std::optional<bool> parseBoolean(std::string value)
{
        for (auto& character : value)
                character = static_cast<char>(
                        std::tolower(static_cast<unsigned char>(character)));

        if (value == "true" || value == "1")
                return true;
        if (value == "false" || value == "0")
                return false;
        return std::nullopt;
}

std::optional<double> xmpNumber(const Exiv2::XmpData& data, const char* key)
{
        const auto iterator = data.findKey(Exiv2::XmpKey(key));
        if (iterator == data.end())
                return std::nullopt;

        const auto value = iterator->toFloat();
        return std::isfinite(value) ? std::optional<double>{value} : std::nullopt;
}

std::optional<std::chrono::system_clock::time_point> parseXmpDate(
        const std::string& value)
{
        if (value.size() < 19)
                return std::nullopt;

        std::tm date{};
        std::istringstream stream(value.substr(0, 19));
        stream >> std::get_time(&date, "%Y-%m-%dT%H:%M:%S");
        if (stream.fail())
                return std::nullopt;

        int offsetSeconds = 0;
        const std::string_view zone{value.data() + 19, value.size() - 19};
        if (!zone.empty() && zone != "Z") {
                if (zone.size() != 6 || (zone[0] != '+' && zone[0] != '-')
                    || zone[3] != ':')
                        return std::nullopt;

                int hours{};
                int minutes{};
                const auto hourParse = std::from_chars(
                        zone.data() + 1, zone.data() + 3, hours);
                const auto minuteParse = std::from_chars(
                        zone.data() + 4, zone.data() + 6, minutes);
                if (hourParse.ec != std::errc{}
                    || minuteParse.ec != std::errc{}
                    || hours > 23 || minutes > 59)
                        return std::nullopt;

                offsetSeconds = (hours * 60 + minutes) * 60;
                if (zone[0] == '-')
                        offsetSeconds = -offsetSeconds;
        }

        const auto utcTime = NfTimeUtils::fromUtcTm(date);
        if (!utcTime)
                return std::nullopt;
        return *utcTime - std::chrono::seconds{offsetSeconds};
}

std::optional<double> parseCoordinate(std::string value,
                                      double maxDegrees,
                                      char positiveDirection,
                                      char negativeDirection)
{
        if (value.empty())
                return std::nullopt;

        bool negative = false;
        const char last = value.back();
        if (last == positiveDirection || last == negativeDirection
            || last == static_cast<char>(std::tolower(positiveDirection))
            || last == static_cast<char>(std::tolower(negativeDirection))) {
                negative = last == negativeDirection
                        || last == static_cast<char>(std::tolower(negativeDirection));
                value.pop_back();
        }

        for (auto& character : value) {
                if (character == ',')
                        character = ' ';
        }

        std::istringstream stream(value);
        double degrees{};
        if (!(stream >> degrees))
                return std::nullopt;

        double minutes{};
        const bool hasMinutes = static_cast<bool>(stream >> minutes);
        stream >> std::ws;
        if (!stream.eof() || (hasMinutes && (minutes < 0.0 || minutes >= 60.0)))
                return std::nullopt;

        double coordinate = hasMinutes
                ? std::abs(degrees) + minutes / 60.0
                : std::abs(degrees);
        if (negative || degrees < 0.0)
                coordinate = -coordinate;
        if (std::abs(coordinate) > maxDegrees)
                return std::nullopt;
        return coordinate;
}

void setStringIfPresent(const Exiv2::XmpData& xmp,
                        const char* key,
                        std::string& destination)
{
        const auto value = xmpString(xmp, key);
        if (!value.empty())
                destination = value;
}

void setPositiveIntegerIfPresent(const Exiv2::XmpData& xmp,
                                 const char* key,
                                 std::optional<int>& destination)
{
        if (const auto value = parseInteger(xmpString(xmp, key));
            value && *value > 0)
                destination = *value;
}

void setPositiveNumberIfPresent(const Exiv2::XmpData& xmp,
                                const char* key,
                                std::optional<double>& destination)
{
        if (const auto value = xmpNumber(xmp, key); value && *value > 0.0)
                destination = *value;
}

} // namespace

bool NfXmpReader::read(const std::filesystem::path& inputFile,
                       NfPhotoMetadata& metadata)
{
        try {
                registerNfXmpNamespace();
                std::ifstream input(inputFile, std::ios::binary);
                if (!input) {
                        NF_LOG_ERROR("can't open XMP input file " << inputFile);
                        return false;
                }

                const std::string packet{
                        std::istreambuf_iterator<char>{input},
                        std::istreambuf_iterator<char>{}};
                if (input.bad()) {
                        NF_LOG_ERROR("can't read XMP input file " << inputFile);
                        return false;
                }

                Exiv2::XmpData xmp;
                if (Exiv2::XmpParser::decode(xmp, packet) != 0) {
                        NF_LOG_ERROR("can't decode XMP metadata from " << inputFile);
                        return false;
                }

                auto result = metadata;
                setStringIfPresent(xmp, "Xmp.dc.format", result.format);
                setStringIfPresent(xmp, "Xmp.tiff.Make", result.cameraMaker);
                setStringIfPresent(xmp, "Xmp.tiff.Model", result.cameraModel);
                setStringIfPresent(xmp, "Xmp.exif.LensModel", result.lens);
                setStringIfPresent(xmp, "Xmp.dc.title", result.iptc_title);
                setStringIfPresent(xmp, "Xmp.dc.description", result.iptc_description);
                setStringIfPresent(xmp, "Xmp.dc.creator", result.iptc_author);
                setStringIfPresent(xmp, "Xmp.dc.rights", result.iptc_license);
                if (xmp.findKey(Exiv2::XmpKey("Xmp.dc.subject")) != xmp.end()) {
                        result.iptc_keywords = xmpKeywords(xmp);
                }
                if (const auto value = parseBoolean(xmpString(xmp, "Xmp.nfx.Favorite")))
                        result.favorite = *value ? 1 : 0;
                if (const auto value = parseInteger(xmpString(xmp, "Xmp.nfx.PickStatus"));
                    value && *value >= -1 && *value <= 1)
                        result.pickStatus = *value;

                if (const auto value = parseInteger(xmpString(xmp, "Xmp.xmp.Rating"));
                    value && *value >= 0 && *value <= 5)
                        result.rating = *value;
                if (const auto date = parseXmpDate(
                            xmpString(xmp, "Xmp.exif.DateTimeOriginal")))
                        result.dateTaken = *date;

                setPositiveIntegerIfPresent(
                        xmp, "Xmp.exif.PixelXDimension", result.width);
                setPositiveIntegerIfPresent(
                        xmp, "Xmp.exif.PixelYDimension", result.height);
                setPositiveIntegerIfPresent(
                        xmp, "Xmp.tiff.Orientation", result.orientation);
                setPositiveIntegerIfPresent(
                        xmp, "Xmp.exif.ISOSpeedRatings", result.iso);
                setPositiveIntegerIfPresent(
                        xmp, "Xmp.exif.BitsPerSample", result.bitDepth);
                setPositiveNumberIfPresent(xmp, "Xmp.exif.FNumber", result.aperture);
                setPositiveNumberIfPresent(
                        xmp, "Xmp.exif.ExposureTime", result.shutterSpeed);
                setPositiveNumberIfPresent(
                        xmp, "Xmp.exif.FocalLength", result.focalLength);

                if (const auto colorSpace = parseInteger(
                            xmpString(xmp, "Xmp.exif.ColorSpace"))) {
                        if (*colorSpace == 1)
                                result.colorSpace = "sRGB";
                        else if (*colorSpace == 2)
                                result.colorSpace = "Adobe RGB";
                }

                const auto latitude = parseCoordinate(
                        xmpString(xmp, "Xmp.exif.GPSLatitude"), 90.0, 'N', 'S');
                const auto longitude = parseCoordinate(
                        xmpString(xmp, "Xmp.exif.GPSLongitude"), 180.0, 'E', 'W');
                if (latitude && longitude) {
                        result.latitude = *latitude;
                        result.longitude = *longitude;
                        if (const auto altitude = xmpNumber(xmp, "Xmp.exif.GPSAltitude")) {
                                result.altitude = std::abs(*altitude);
                                if (const auto reference = parseInteger(
                                            xmpString(xmp, "Xmp.exif.GPSAltitudeRef"));
                                    reference && *reference == 1)
                                        result.altitude = -*result.altitude;
                        }
                        result.hasGps = true;
                }

                metadata = std::move(result);
                return true;
        }
        catch (const Exiv2::Error& error) {
                NF_LOG_ERROR("can't read XMP metadata from " << inputFile
                             << ": " << error.what());
        }

        return false;
}

} // namespace NfCore
