/**
 * File name: NfExifMetadataExtractor.cpp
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

#include "NfExifMetadataExtractor.h"
#include "NfLimits.h"
#include "NfLogger.h"
#include "utils/NfFileUtils.h"
#include "utils/NfTimeUtils.h"

#include <exiv2/convert.hpp>
#include <exiv2/exiv2.hpp>

#include <charconv>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <initializer_list>
#include <limits>
#include <memory>
#include <sstream>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <io.h>
#include <windows.h>
#endif

namespace NfCore {

namespace {

#ifdef _WIN32
// TODO: remove this when Exiv to will
// add support for Unicode paths for Windows
class WindowsFileIo final : public Exiv2::BasicIo {
 public:
        explicit WindowsFileIo(const std::filesystem::path& path)
                : m_filePath{path}
                , m_path{NfFileUtils::pathToUtf8(path)}
        {
        }

        ~WindowsFileIo() override
        {
                close();
        }

        int open() override
        {
                close();

                m_error = false;
                m_file = _wfopen(m_filePath.c_str(), L"rb");
                if (!m_file) {
                        m_error = true;
                        return 1;
                }

                if (_fseeki64(m_file, 0, SEEK_END) != 0) {
                        close();
                        m_error = true;
                        return 1;
                }

                const auto fileSize = _ftelli64(m_file);
                if (fileSize < 0 || _fseeki64(m_file, 0, SEEK_SET) != 0) {
                        close();
                        m_error = true;
                        return 1;
                }

                m_size = static_cast<std::uint64_t>(fileSize);

                return 0;
        }

        int close() override
        {
                int result = munmap();
                if (m_file) {
                        result |= std::fclose(m_file);
                        m_file = nullptr;
                }
                m_size = 0;

                return result;
        }

        size_t write(const Exiv2::byte*, size_t) override
        {
                return 0;
        }

        size_t write(Exiv2::BasicIo&) override
        {
                return 0;
        }

        int putb(Exiv2::byte) override
        {
                return EOF;
        }

        Exiv2::DataBuf read(size_t count) override
        {
                Exiv2::DataBuf data(count);
                data.resize(read(data.data(), count));
                return data;
        }

        size_t read(Exiv2::byte* buffer, size_t count) override
        {
                if (!m_file || count == 0)
                        return 0;
                const auto bytesRead = std::fread(buffer, 1, count, m_file);
                if (bytesRead != count && std::ferror(m_file))
                        m_error = true;

                return bytesRead;
        }

        int getb() override
        {
                return m_file ? std::fgetc(m_file) : EOF;
        }

        void transfer(Exiv2::BasicIo&) override
        {
                throw Exiv2::Error(Exiv2::ErrorCode::kerTransferFailed, m_path);
        }

        int seek(int64_t offset, Position position) override
        {
                if (!m_file)
                        return 1;

                int origin = SEEK_SET;
                if (position == cur)
                        origin = SEEK_CUR;
                else if (position == end)
                        origin = SEEK_END;

                return _fseeki64(m_file, offset, origin);
        }

        Exiv2::byte* mmap(bool isWriteable = false) override
        {
                if (!m_file || isWriteable || m_size == 0)
                        throw Exiv2::Error(Exiv2::ErrorCode::kerFailedToMapFileForReadWrite,
                                           m_path);

                if (m_mappedView)
                        return static_cast<Exiv2::byte*>(m_mappedView);

                const auto fileHandle = reinterpret_cast<HANDLE>(
                        _get_osfhandle(_fileno(m_file)));
                m_mapping = CreateFileMappingW(fileHandle,
                                               nullptr,
                                               PAGE_READONLY,
                                               0, 0, nullptr);
                if (!m_mapping)
                        throw Exiv2::Error(Exiv2::ErrorCode::kerFailedToMapFileForReadWrite,
                                           m_path);

                m_mappedView = MapViewOfFile(m_mapping, FILE_MAP_READ, 0, 0, 0);
                if (!m_mappedView) {
                        CloseHandle(m_mapping);
                        m_mapping = nullptr;
                        throw Exiv2::Error(
                                Exiv2::ErrorCode::kerFailedToMapFileForReadWrite,
                                m_path);
                }

                return static_cast<Exiv2::byte*>(m_mappedView);
        }

        int munmap() override
        {
                int result = 0;
                if (m_mappedView) {
                        if (!UnmapViewOfFile(m_mappedView))
                                result = 1;
                        m_mappedView = nullptr;
                }
                if (m_mapping) {
                        if (!CloseHandle(m_mapping))
                                result = 1;
                        m_mapping = nullptr;
                }

                return result;
        }

        [[nodiscard]] size_t tell() const override
        {
                if (!m_file)
                        return std::numeric_limits<size_t>::max();
                const auto position = _ftelli64(m_file);
                return position < 0
                        ? std::numeric_limits<size_t>::max()
                        : static_cast<size_t>(position);
        }

        [[nodiscard]] size_t size() const override
        {
                return m_file
                        ? static_cast<size_t>(m_size)
                        : std::numeric_limits<size_t>::max();
        }

        [[nodiscard]] bool isopen() const override
        {
                return m_file != nullptr;
        }

        [[nodiscard]] int error() const override
        {
                return m_error || (m_file && std::ferror(m_file));
        }

        [[nodiscard]] bool eof() const override
        {
                return !m_file || std::feof(m_file);
        }

        [[nodiscard]] const std::string& path() const noexcept override
        {
                return m_path;
        }

        void populateFakeData() override
        {
        }

 private:
        std::filesystem::path m_filePath;
        std::string m_path;
        std::FILE* m_file{};
        std::uint64_t m_size{};
        HANDLE m_mapping{};
        void* m_mappedView{};
        bool m_error{};
};
#endif

const char* formatName(NfPhoto::PhotoFormat format)
{
        switch (format) {
        case NfPhoto::PhotoFormat::Jpeg:
                return "JPEG";
        case NfPhoto::PhotoFormat::Png:
                return "PNG";
        default:
                return "Unknown";
        }
}

std::string exifString(const Exiv2::ExifData& data, const char* key)
{
        const auto iterator = data.findKey(Exiv2::ExifKey(key));
        return iterator == data.end() ? std::string{} : iterator->toString();
}

std::string xmpString(const Exiv2::XmpData& data, const char* key)
{
        const auto iterator = data.findKey(Exiv2::XmpKey(key));
        return iterator == data.end() ? std::string{} : iterator->toString();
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

std::vector<std::string> iptcKeywords(const Exiv2::IptcData& data)
{
        std::vector<std::string> result;
        const auto* charset = data.detectCharset();
        for (const auto& datum : data) {
                if (datum.key() != "Iptc.Application2.Keywords")
                        continue;

                auto keyword = datum.toString();
                if (charset
                    && !Exiv2::convertStringCharset(keyword, charset, "UTF-8")) {
                        NF_LOG_ERROR("can't convert IPTC keyword from "
                                     << charset << " to UTF-8");
                }
                if (!keyword.empty())
                        result.push_back(std::move(keyword));
        }
        return result;
}

std::string iptcString(const Exiv2::IptcData& data, const char* key)
{
        const auto iterator = data.findKey(Exiv2::IptcKey(key));
        if (iterator == data.end())
                return {};

        auto value = iterator->toString();
        if (const auto* charset = data.detectCharset();
            charset && !Exiv2::convertStringCharset(value, charset, "UTF-8"))
                NF_LOG_ERROR("can't convert IPTC metadata from "
                             << charset << " to UTF-8");
        return value;
}

std::optional<double> exifNumber(const Exiv2::ExifData& data, const char* key)
{
        const auto iterator = data.findKey(Exiv2::ExifKey(key));
        return iterator == data.end()
                ? std::nullopt
                : std::optional<double>{iterator->toFloat()};
}

std::optional<int> exifInteger(const Exiv2::ExifData& data, const char* key)
{
        const auto iterator = data.findKey(Exiv2::ExifKey(key));
        return iterator == data.end()
                ? std::nullopt
                : std::optional<int>{static_cast<int>(iterator->toInt64())};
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

std::optional<std::chrono::system_clock::time_point> parseExifDate(
        const std::string& value)
{
        std::tm date{};
        std::istringstream stream(value);
        stream >> std::get_time(&date, "%Y:%m:%d %H:%M:%S");
        if (stream.fail())
                return std::nullopt;

        return NfTimeUtils::fromUtcTm(date);
}

std::optional<double> gpsCoordinate(const Exiv2::ExifData& data,
                                    const char* key,
                                    const char* referenceKey)
{
        const auto iterator = data.findKey(Exiv2::ExifKey(key));
        if (iterator == data.end() || iterator->count() < 3)
                return std::nullopt;

        auto coordinate = static_cast<double>(iterator->toFloat(0))
                + static_cast<double>(iterator->toFloat(1)) / 60.0
                + static_cast<double>(iterator->toFloat(2)) / 3600.0;
        const auto reference = exifString(data, referenceKey);
        if (reference == "S" || reference == "W")
                coordinate = -coordinate;
        return coordinate;
}

std::string firstNonEmpty(std::initializer_list<std::string> values)
{
        for (const auto& value : values) {
                if (!value.empty())
                        return value;
        }
        return {};
}

struct OpenedImage {
        Exiv2::Image::UniquePtr image;
        std::string error;
};

OpenedImage openImage(const std::filesystem::path& path)
{
        OpenedImage result;
#ifdef _WIN32
        auto io = std::make_unique<WindowsFileIo>(path);
        if (io->open() != 0) {
                result.error = "can't open image file";
                return result;
        }

        const auto fileSize = io->size();
        if (fileSize == 0 || fileSize == std::numeric_limits<size_t>::max()) {
                result.error = "image file is empty or can't be sized";
                return result;
        }
        if (fileSize > NfLimits::maxCompressedImageSize) {
                result.error = "maximum compressed image size exceeded";
                return result;
        }

        result.image = Exiv2::ImageFactory::open(std::move(io));
#else
        result.image = Exiv2::ImageFactory::open(NfFileUtils::pathToUtf8(path));
#endif
        if (!result.image && result.error.empty())
                result.error = "can't open image with Exiv2";
        return result;
}

} // namespace

NfExifMetadataExtractor::NfExifMetadataExtractor(const NfPhoto& photo)
        : m_photo{photo}
{
}

std::optional<NfPhotoMetadata> NfExifMetadataExtractor::metadata() const
{
        const auto& path = m_photo.path();

        const auto formatText = formatName(m_photo.format());
        NF_LOG_DEBUG("read " << formatText << " metadata: " << path);

        try {
                auto openedImage = openImage(path);
                if (!openedImage.image) {
                        NF_LOG_ERROR(openedImage.error << ": " << path);
                        return std::nullopt;
                }

                openedImage.image->readMetadata();
                const auto& exif = openedImage.image->exifData();
                const auto& xmp = openedImage.image->xmpData();
                const auto& iptc = openedImage.image->iptcData();

                NfPhotoMetadata metadata;
                if (const auto width = openedImage.image->pixelWidth(); width > 0)
                        metadata.width = static_cast<int>(width);
                if (const auto height = openedImage.image->pixelHeight(); height > 0)
                        metadata.height = static_cast<int>(height);
                metadata.format = formatText;

                if (const auto fileSize = m_photo.sizeOnDisk())
                        metadata.fileSize = static_cast<std::int64_t>(fileSize);

                metadata.cameraMaker = exifString(exif, "Exif.Image.Make");
                metadata.cameraModel = exifString(exif, "Exif.Image.Model");
                const auto lensName = Exiv2::lensName(exif);
                metadata.lens = lensName == exif.end()
                        ? firstNonEmpty({
                                  exifString(exif, "Exif.Photo.LensModel"),
                                  exifString(exif, "Exif.Photo.LensMake")
                          })
                        : lensName->toString();

                metadata.iso = exifInteger(exif, "Exif.Photo.ISOSpeedRatings");
                metadata.aperture = exifNumber(exif, "Exif.Photo.FNumber");
                metadata.shutterSpeed = exifNumber(exif, "Exif.Photo.ExposureTime");
                metadata.focalLength = exifNumber(exif, "Exif.Photo.FocalLength");
                metadata.dateTaken = parseExifDate(firstNonEmpty({
                        exifString(exif, "Exif.Photo.DateTimeOriginal"),
                        exifString(exif, "Exif.Photo.DateTimeDigitized"),
                        exifString(exif, "Exif.Image.DateTime")
                }));

                metadata.iptc_description = firstNonEmpty({
                        exifString(exif, "Exif.Image.ImageDescription"),
                        xmpString(xmp, "Xmp.dc.description"),
                        iptcString(iptc, "Iptc.Application2.Caption")
                });
                metadata.iptc_title = firstNonEmpty({
                        xmpString(xmp, "Xmp.dc.title"),
                        iptcString(iptc, "Iptc.Application2.Headline")
                });
                metadata.iptc_author = firstNonEmpty({
                        exifString(exif, "Exif.Image.Artist"),
                        xmpString(xmp, "Xmp.dc.creator"),
                        iptcString(iptc, "Iptc.Application2.Byline")
                });
                metadata.iptc_license = firstNonEmpty({
                        exifString(exif, "Exif.Image.Copyright"),
                        xmpString(xmp, "Xmp.dc.rights")
                });
                metadata.iptc_keywords = xmpKeywords(xmp);
                if (metadata.iptc_keywords.empty())
                        metadata.iptc_keywords = iptcKeywords(iptc);

                metadata.bitDepth = exifInteger(exif, "Exif.Image.BitsPerSample");
                const auto colorSpace = exifInteger(exif, "Exif.Photo.ColorSpace");
                metadata.colorSpace = colorSpace && *colorSpace == 1
                        ? "sRGB"
                        : colorSpace && *colorSpace == 2
                        ? "Adobe RGB"
                        : "";
                metadata.orientation = exifInteger(exif, "Exif.Image.Orientation");

                const auto latitudeRef = exifString(exif, "Exif.GPSInfo.GPSLatitudeRef");
                const auto longitudeRef = exifString(exif, "Exif.GPSInfo.GPSLongitudeRef");
                if (!latitudeRef.empty() && !longitudeRef.empty()
                    && exif.findKey(Exiv2::ExifKey("Exif.GPSInfo.GPSLatitude")) != exif.end()
                    && exif.findKey(Exiv2::ExifKey("Exif.GPSInfo.GPSLongitude")) != exif.end()) {
                        const auto latitude = gpsCoordinate(
                                exif, "Exif.GPSInfo.GPSLatitude", "Exif.GPSInfo.GPSLatitudeRef");
                        const auto longitude = gpsCoordinate(
                                exif, "Exif.GPSInfo.GPSLongitude", "Exif.GPSInfo.GPSLongitudeRef");
                        if (latitude && longitude) {
                                metadata.latitude = *latitude;
                                metadata.longitude = *longitude;
                                metadata.altitude =
                                        exifNumber(exif, "Exif.GPSInfo.GPSAltitude");
                                if (const auto altitudeRef =
                                            exifInteger(exif, "Exif.GPSInfo.GPSAltitudeRef");
                                    altitudeRef && *altitudeRef == 1
                                    && metadata.altitude)
                                        metadata.altitude = -*metadata.altitude;
                                metadata.hasGps = true;
                        }
                }

                metadata.hasExif = !exif.empty();
                return metadata;
        }
        catch (const Exiv2::Error& error) {
                NF_LOG_ERROR("can't read " << formatText << " metadata from " << path
                             << ": " << error.what());
                return std::nullopt;
        }
        catch (const std::exception& error) {
                NF_LOG_ERROR("can't parse " << formatText << " metadata from " << path
                             << ": " << error.what());
                return std::nullopt;
        }
}

std::optional<int> NfExifMetadataExtractor::orientation() const
{
        const auto& path = m_photo.path();
        try {
                auto openedImage = openImage(path);
                if (!openedImage.image) {
                        NF_LOG_ERROR(openedImage.error << ": " << path);
                        return std::nullopt;
                }

                openedImage.image->readMetadata();
                return exifInteger(openedImage.image->exifData(),
                                   "Exif.Image.Orientation");
        }
        catch (const Exiv2::Error& error) {
                NF_LOG_ERROR("can't read image orientation from " << path
                             << ": " << error.what());
        }
        catch (const std::exception& error) {
                NF_LOG_ERROR("can't parse image orientation from " << path
                             << ": " << error.what());
        }
        return std::nullopt;
}

} // namespace NfCore
