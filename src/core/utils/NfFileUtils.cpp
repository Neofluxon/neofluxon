/**
 * File name: NfFileUtils.cpp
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

#include "NfFileUtils.h"
#include "NfStringUtils.h"

#include <cstring>
#include <utility>
#include <fstream>
#include <vector>

namespace NfCore {

std::filesystem::path NfFileUtils::pathFromUtf8(std::string_view path)
{
        if (path.empty())
                return {};

        const auto* utf8Path = reinterpret_cast<const char8_t*>(path.data());
        return std::filesystem::path{std::u8string{utf8Path, path.size()}};
}

std::string NfFileUtils::pathToUtf8(const std::filesystem::path& path)
{
        const auto utf8Path = path.u8string();
        return {reinterpret_cast<const char*>(utf8Path.data()), utf8Path.size()};
}

std::string NfFileUtils::extension(const std::filesystem::path& path, Case casing)
{
        auto result = path.extension().string();
        if (!result.empty() && result.front() == '.')
                result.erase(0, 1);

        switch (casing) {
        case Case::Upper:
                return NfStringUtils::toUpper(std::move(result));
        case Case::Lower:
                return NfStringUtils::toLower(std::move(result));
        case Case::Preserve:
                return result;
        }

        return result;
}

bool NfFileUtils::fileExists(const std::filesystem::path& path)
{
        std::error_code ec;
        return std::filesystem::is_regular_file(path, ec);
}

std::optional<std::uintmax_t> NfFileUtils::fileSize(const std::filesystem::path& path)
{
        std::error_code error;
        const auto size = std::filesystem::file_size(path, error);
        if (error)
                return std::nullopt;

        return size;
}

std::optional<std::chrono::system_clock::time_point>
NfFileUtils::modificationTime(const std::filesystem::path& path)
{
        namespace fs = std::filesystem;
        std::error_code err;
        auto modTime = fs::last_write_time(path, err);
        if (err)
                return std::nullopt;

        return std::chrono::time_point_cast<
                std::chrono::system_clock::duration>(
                modTime - fs::file_time_type::clock::now()
                + std::chrono::system_clock::now());
}

static std::optional<CopyResult> copy(const std::filesystem::path &srcFile,
                                      const std::filesystem::path &destFile,
                                      IsCanceledCallback cb)
{
        if (srcFile.empty() || destFile.empty())
                return std::nullopt;

        auto destFile = destDir / srcFilePath.filename();
        if (fileExists(destFile) && fileIdentical(srcFilePath, destFile))
                return 


        std::fstream srcFileStream {srcFilePath, std::ios::binary};
        if (!srcFileStream)
                return std::nullopt;

        // Allocate 1MB of memory.
        std::vector<std::byte> buffer(1024 * 1024);

        while (srcFileStream.read(reinterpret_cast<char*>(buffer.data()),
                                  static_cast<std::streamsize>(buffer.size())) ||
               srcFileStream.gcount() > 0) {

                if (cb && cb()) {
                        cleaup();
                        return {{}, {}, true};
                }

                const auto bytesRead = file.gcount();
                

                // Write chunk to destination.
                // Update checksum.
        }

        return {}
}

static std::expected<NfFileUtils::FileComparisonResult, std::error_code>
NfFileUtils::filesIdentical(const std::filesystem::path& file1,
                            const std::filesystem::path& file2,
                            IsCanceledCallback canceledCb)
{
        if (canceledCb && canceledCb())
                return FileComparisonResult::Canceled;

        auto size1 = fileSize(file1);
        if (!size1)
                return std::unexpected(std::make_error_code(std::errc::io_error));

        auto size2 = fileSize(file2);
        if (!size2)
                return std::unexpected(std::make_error_code(std::errc::io_error));

        if (*size1 != *size2)
                return FileComparisonResult::Different;

        std::ifstream fileStream1{file1, std::ios::binary};
        if (!fileStream1)
                return std::unexpected(std::make_error_code(std::errc::io_error));

        std::ifstream fileStream2{file2, std::ios::binary};
        if (!fileStream2)
                return std::unexpected(std::make_error_code(std::errc::io_error));

        constexpr std::size_t chunkSize = 1024 * 1024;
        std::vector<std::byte> buffer1(chunkSize);
        std::vector<std::byte> buffer2(chunkSize);

        while (true)
                {
                        if (canceledCb && canceledCb())
                                return FileComparisonResult::Canceled;

                        fileStream1.read(reinterpret_cast<char*>(buffer1.data()),
                                         static_cast<std::streamsize>(chunkSize));
                        const auto bytesRead1 = fileStream1.gcount();

                        fileStream2.read(reinterpret_cast<char*>(buffer2.data()),
                                         static_cast<std::streamsize>(chunkSize));
                        const auto bytesRead2 = fileStream2.gcount();

                        if (fileStream1.bad() || fileStream2.bad())
                                return std::unexpected(std::make_error_code(std::errc::io_error));

                        if (bytesRead1 != bytesRead2)
                                return FileComparisonResult::Different;

                        if (bytesRead1 == 0)
                                break;

                        if (std::memcmp(buffer1.data(), buffer2.data(),
                                        static_cast<std::size_t>(bytesRead1)) != 0)
                                return FileComparisonResult::Different;
                }

        return FileComparisonResult::Identical;
}

} // namespace NfCore
