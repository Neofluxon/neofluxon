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
#include "NfLogger.h"
#include "NfStringUtils.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <utility>
#include <fstream>
#include <vector>
#include <limits>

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

std::filesystem::path NfFileUtils::absolutePath(const std::filesystem::path& path,
                                                std::error_code& ec)
{
        ec.clear();
        if (path.empty()) {
                ec = std::make_error_code(std::errc::invalid_argument);
                return {};
        }

        auto result = std::filesystem::absolute(path, ec);
        if (ec)
                return {};

        return result.lexically_normal();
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

bool NfFileUtils::fileExists(const std::filesystem::path& path,
                             std::error_code& ec)
{
        ec.clear();
        const auto res = std::filesystem::is_regular_file(path, ec);
        if (ec == std::errc::no_such_file_or_directory)
                ec.clear();

        return !ec && res;
}

bool NfFileUtils::isDirectory(const std::filesystem::path& path,
                              std::error_code& ec)
{
        ec.clear();
        if (path.empty()) {
                ec = std::make_error_code(std::errc::invalid_argument);
                return false;
        }

        return std::filesystem::is_directory(path, ec);
}

bool NfFileUtils::directoryExists(const std::filesystem::path& dir,
                                  std::error_code& ec)
{
        ec.clear();
        const auto res = std::filesystem::is_directory(dir, ec);
        if (ec == std::errc::no_such_file_or_directory)
                ec.clear();

        return !ec && res;
}

std::optional<std::uintmax_t> NfFileUtils::fileSize(const std::filesystem::path& path)
{
        std::error_code ec;
        const auto size = std::filesystem::file_size(path, ec);
        if (ec)
                return std::nullopt;

        return size;
}

/**
 * Copies a file from the source path to the destination path in chuncks.
 * Supports cancellation through the provided callback.
 *
 * Returns true if the file is copied successfully. Returns false if the
 * paths are invalid, the destination already exists, the operation is
 * canceled, or an I/O error occurs. The error parameter is cleared at
 * the beginning and contains the corresponding error on failure.
 *
 * If the operation fails after the destination file has been created,
 * the incomplete destination file is removed.
 *
 * @param srcFile  Path to the source file.
 * @param destFile Path to the destination file.
 * @param ec       The error code if the operation fails.
 * @param cb       Optional callback used to check if the operation is canceled.
 * @return true if the file was copied successfully; false otherwise.
 */
bool NfFileUtils::copy(const std::filesystem::path& srcFile,
                       const std::filesystem::path& destFile,
                       std::error_code& ec,
                       IsCanceledCallback cb)
{
        ec.clear();

        if (srcFile.empty() || destFile.empty()) {
                ec = std::make_error_code(std::errc::invalid_argument);
                return false;
        }

        if (cb && cb()) {
                ec = std::make_error_code(std::errc::operation_canceled);
                return false;
        }

        const bool exists = fileExists(destFile, ec);
        if (ec)
                return false;

        if (exists) {
                ec = std::make_error_code(std::errc::file_exists);
                return false;
        }

        std::ifstream srcFileStream{srcFile, std::ios::binary};
        if (!srcFileStream) {
                ec = std::make_error_code(std::errc::io_error);
                return false;
        }

        // Allocate 1 MiB buffer.
        constexpr std::size_t bufferSize = 1024 * 1024;
        std::vector<std::byte> buffer(bufferSize);

        std::ofstream destFileStream{destFile, std::ios::binary};
        if (!destFileStream) {
                ec = std::make_error_code(std::errc::io_error);
                return false;
        }

        auto fail = [&](std::error_code error) {
                if (destFileStream.is_open())
                        destFileStream.close();

                std::error_code cleanupError;
                std::filesystem::remove(destFile, cleanupError);

                ec = error;

                return false;
        };

        while (true) {
                if (cb && cb())
                        return fail(std::make_error_code(std::errc::operation_canceled));

                srcFileStream.read(reinterpret_cast<char*>(buffer.data()),
                                   static_cast<std::streamsize>(buffer.size()));

                if (srcFileStream.bad()
                    || (srcFileStream.fail() && !srcFileStream.eof())) {
                        return fail(std::make_error_code(std::errc::io_error));
                }

                const auto bytesRead = srcFileStream.gcount();
                if (bytesRead > 0) {
                        destFileStream.write(reinterpret_cast<const char*>(buffer.data()),
                                             bytesRead);

                        if (!destFileStream)
                                return fail(std::make_error_code(std::errc::io_error));
                }

                if (srcFileStream.eof())
                        break;
        }

        destFileStream.flush();
        if (!destFileStream)
                return fail(std::make_error_code(std::errc::io_error));

        destFileStream.close();
        if (!destFileStream)
                return fail(std::make_error_code(std::errc::io_error));

        if (cb && cb())
                return fail(std::make_error_code(std::errc::operation_canceled));

        return true;
}

/**
 * Copies a file to a unique destination and verifies the copy.
 *
 * The file is copied to a temporary path, renamed to the destination, and
 * verified against the source. Returns the actual destination path on
 * success, or an empty path on failure. The error parameter is cleared at
 * the beginning and contains the corresponding error on failure.
 *
 * If the operation fails after creating a file, the incomplete file is
 * removed.
 *
 * @param srcFile  Path to the source file.
 * @param destFile Desired destination path; a numeric suffix is added if needed.
 * @param ec       The error code if the operation fails.
 * @param cb       Optional callback used to check if the operation is canceled.
 * @return The actual destination path, or an empty path on failure.
 */
std::filesystem::path NfFileUtils::safeCopy(const std::filesystem::path& srcFile,
                                            const std::filesystem::path& destFile,
                                            std::error_code& ec,
                                            IsCanceledCallback cb)
{
        ec.clear();

        const auto uniqueDestFile = NfFileUtils::alternativeFile(destFile);
        if (uniqueDestFile.empty()) {
                ec = std::make_error_code(std::errc::io_error);
                NF_LOG_ERROR("failed to select destination for " << srcFile
                             << " -> " << destFile << ": " << ec.message());
                return {};
        }

        auto temporaryFile = uniqueDestFile;
        temporaryFile += ".tmp";
        temporaryFile = NfFileUtils::alternativeFile(temporaryFile);
        if (temporaryFile.empty()) {
                ec = std::make_error_code(std::errc::io_error);
                NF_LOG_ERROR("failed to select temporary destination for " << srcFile
                             << ": " << ec.message());
                return {};
        }

        const auto copied = NfFileUtils::copy(srcFile,
                                              temporaryFile,
                                              ec,
                                              cb);
        if (ec || !copied) {
                NF_LOG_ERROR("failed to copy "
                             << srcFile << " to "
                             << temporaryFile
                             << ": " << ec.message());
                return {};
        }

        auto cleanUp = [](const std::filesystem::path& file) {
                std::error_code cleanupError;
                std::filesystem::remove(file, cleanupError);
                if (cleanupError) {
                        NF_LOG_ERROR("failed to remove incomplete file "
                                     << file << ": " << cleanupError.message());
                }
        };

        auto renamed = NfFileUtils::rename(temporaryFile, uniqueDestFile, ec);
        if (ec || !renamed) {
                NF_LOG_ERROR("failed to rename " << temporaryFile << " to "
                             << uniqueDestFile << ": " << ec.message());
                cleanUp(temporaryFile);
                return {};
        }

        auto identical = NfFileUtils::filesIdentical(srcFile, uniqueDestFile, ec, cb);
        if (ec || !identical) {
                if (!ec)
                        ec = std::make_error_code(std::errc::io_error);
                NF_LOG_ERROR("file are not identical " << temporaryFile << " to "
                             << uniqueDestFile << ": " << ec.message());

                cleanUp(uniqueDestFile);
                return {};
        }

        return uniqueDestFile;
}

/**
 * Safely copies a folder tree to a new destination.
 *
 * Directories are recreated, and each regular file is copied and verified
 * with safeCopy. Symbolic links and other unsupported entries fail the
 * operation. Cancellation or any copy error removes the partial destination.
 *
 * @param sourceFolder      Folder to copy.
 * @param destinationFolder New destination folder, which must not exist.
 * @param ec                The error code if the operation fails.
 * @param cb                Optional callback used to check if the operation is canceled.
 * @return true if the folder is copied successfully; false otherwise.
 */
bool NfFileUtils::copyFolder(const std::filesystem::path& sourceFolder,
                             const std::filesystem::path& destinationFolder,
                             std::error_code& ec,
                             IsCanceledCallback cb)
{
        ec.clear();

        const auto source = absolutePath(sourceFolder, ec);
        if (ec)
                return false;

        const auto destination = absolutePath(destinationFolder, ec);
        if (ec)
                return false;

        if (!isDirectory(source, ec)) {
                if (!ec)
                        ec = std::make_error_code(std::errc::not_a_directory);
                return false;
        }

        const auto relativeDestination = destination.lexically_relative(source);
        if (destination == source
            || (!relativeDestination.empty()
                && *relativeDestination.begin() != "..")) {
                ec = std::make_error_code(std::errc::invalid_argument);
                return false;
        }

        if (std::filesystem::exists(destination, ec)) {
                ec = std::make_error_code(std::errc::file_exists);
                return false;
        }
        if (ec)
                return false;

        std::filesystem::create_directories(destination.parent_path(), ec);
        if (ec)
                return false;

        std::vector<std::filesystem::path> files;
        std::vector<std::filesystem::path> directories;
        std::filesystem::recursive_directory_iterator it{source, ec};
        const std::filesystem::recursive_directory_iterator end;
        while (!ec && it != end) {
                if (cb && cb()) {
                        ec = std::make_error_code(std::errc::operation_canceled);
                        return false;
                }

                const auto entryStatus = it->symlink_status(ec);
                if (ec)
                        break;

                const auto relativePath = it->path().lexically_relative(source);
                if (relativePath.empty() || relativePath.is_absolute()) {
                        ec = std::make_error_code(std::errc::invalid_argument);
                        break;
                }

                if (std::filesystem::is_symlink(entryStatus)) {
                        ec = std::make_error_code(std::errc::operation_not_supported);
                        return false;
                }

                if (std::filesystem::is_directory(entryStatus))
                        directories.push_back(relativePath);
                else if (std::filesystem::is_regular_file(entryStatus))
                        files.push_back(it->path());
                else {
                        ec = std::make_error_code(std::errc::operation_not_supported);
                        return false;
                }

                it.increment(ec);
        }
        if (ec)
                return false;

        if (cb && cb()) {
                ec = std::make_error_code(std::errc::operation_canceled);
                return false;
        }

        if (!std::filesystem::create_directory(destination, ec) || ec) {
                if (!ec)
                        ec = std::make_error_code(std::errc::file_exists);
                return false;
        }

        auto fail = [&](std::error_code error) {
                ec = error;
                std::error_code cleanupError;
                if (!removeDirSafely(destination, cleanupError)) {
                        NF_LOG_ERROR("failed to remove incomplete copied folder "
                                     << destination << ": "
                                     << cleanupError.message());
                }
                return false;
        };

        for (const auto& directory : directories) {
                if (cb && cb())
                        return fail(std::make_error_code(std::errc::operation_canceled));

                std::filesystem::create_directories(destination / directory, ec);
                if (ec)
                        return fail(ec);
        }

        for (const auto& file : files) {
                if (cb && cb())
                        return fail(std::make_error_code(std::errc::operation_canceled));

                const auto relativePath = file.lexically_relative(source);
                const auto destinationFile = destination / relativePath;
                const auto copiedFile = safeCopy(file, destinationFile, ec, cb);
                if (ec || copiedFile.empty())
                        return fail(ec ? ec : std::make_error_code(std::errc::io_error));

                if (copiedFile != destinationFile) {
                        std::error_code cleanupError;
                        std::filesystem::remove(copiedFile, cleanupError);
                        if (cleanupError) {
                                NF_LOG_ERROR("failed to remove unexpected copied file "
                                             << copiedFile << ": "
                                             << cleanupError.message());
                        }
                        return fail(std::make_error_code(std::errc::file_exists));
                }
        }

        return true;
}

bool NfFileUtils::removeDirSafely(const std::filesystem::path& directory,
                                  std::error_code& ec)
{
        ec.clear();
        const auto target = absolutePath(directory, ec);
        if (ec)
                return false;

        if (target == target.root_path()) {
                ec = std::make_error_code(std::errc::invalid_argument);
                return false;
        }

        const auto rootStatus = std::filesystem::symlink_status(target, ec);
        if (ec)
                return false;

        if (!std::filesystem::is_directory(rootStatus)) {
                ec = std::make_error_code(std::errc::not_a_directory);
                return false;
        }

        std::vector<std::filesystem::path> files;
        std::vector<std::filesystem::path> directories;
        std::filesystem::recursive_directory_iterator it{target, ec};
        const std::filesystem::recursive_directory_iterator end;
        while (!ec && it != end) {
                const auto status = it->symlink_status(ec);
                if (ec)
                        return false;

                if (std::filesystem::is_directory(status))
                        directories.push_back(it->path());
                else
                        files.push_back(it->path());

                it.increment(ec);
        }
        if (ec)
                return false;

        for (const auto& file : files) {
                std::filesystem::remove(file, ec);
                if (ec)
                        return false;
        }

        std::reverse(directories.begin(), directories.end());
        for (const auto& subdirectory : directories) {
                std::filesystem::remove(subdirectory, ec);
                if (ec)
                        return false;
        }

        if (!std::filesystem::remove(target, ec)) {
                if (!ec)
                        ec = std::make_error_code(std::errc::directory_not_empty);
                return false;
        }

        return true;
}

/**
 * Compares the contents of two files in fixed-size chunks to determine
 * whether they are identical.
 *
 * Returns true if both files have the same size and identical contents.
 * Returns false if the files differ, the operation is canceled, or an
 * I/O error occurs. The error parameter is cleared at the beginning
 * and contains the corresponding error on failure.
 *
 * @param file1 First file to compare.
 * @param file2 Second file to compare.
 * @param ec    Receives the error code if the operation fails.
 * @param cb    Optional callback used to check whether the operation
 *              should be canceled.
 * @return true if the files are identical; false otherwise.
 */
bool NfFileUtils::filesIdentical(const std::filesystem::path& file1,
                                 const std::filesystem::path& file2,
                                 std::error_code &ec,
                                 IsCanceledCallback cb)
{
        ec.clear();
        if (cb && cb()) {
                ec = std::make_error_code(std::errc::operation_canceled);
                return false;
        }

        auto size1 = fileSize(file1);
        if (!size1) {
                ec = std::make_error_code(std::errc::io_error);
                return false;
        }

        auto size2 = fileSize(file2);
        if (!size2) {
                ec = std::make_error_code(std::errc::io_error);
                return false;
        }

        if (*size1 != *size2)
                return false;

        std::ifstream fileStream1{file1, std::ios::binary};
        if (!fileStream1) {
                ec = std::make_error_code(std::errc::io_error);
                return false;
        }

        std::ifstream fileStream2{file2, std::ios::binary};
        if (!fileStream2) {
                ec = std::make_error_code(std::errc::io_error);
                return false;
        }

        constexpr std::size_t chunkSize = 1024 * 1024;
        std::vector<std::byte> buffer1(chunkSize);
        std::vector<std::byte> buffer2(chunkSize);

        while (true) {
                if (cb && cb()) {
                        ec = std::make_error_code(std::errc::operation_canceled);
                        return false;
                }

                fileStream1.read(reinterpret_cast<char*>(buffer1.data()),
                                 static_cast<std::streamsize>(chunkSize));
                const auto bytesRead1 = fileStream1.gcount();

                fileStream2.read(reinterpret_cast<char*>(buffer2.data()),
                                 static_cast<std::streamsize>(chunkSize));
                const auto bytesRead2 = fileStream2.gcount();

                if (fileStream1.bad()
                    || (fileStream1.fail() && !fileStream1.eof())
                    || fileStream2.bad()
                    || (fileStream2.fail() && !fileStream2.eof())) {
                        ec = std::make_error_code(std::errc::io_error);
                        return false;
                }

                if (bytesRead1 != bytesRead2)
                        return false;

                if (bytesRead1 == 0)
                        break;

                if (std::memcmp(buffer1.data(), buffer2.data(),
                                static_cast<std::size_t>(bytesRead1)) != 0)
                        return false;

                if (fileStream1.eof() || fileStream2.eof())
                        break;
        }

        if (cb && cb()) {
                ec = std::make_error_code(std::errc::operation_canceled);
                return false;
        }

        return true;
}

bool NfFileUtils::rename(const std::filesystem::path& srcFile,
                         const std::filesystem::path& destFile,
                         std::error_code& ec)
{
        ec.clear();
        if (srcFile.empty() || destFile.empty()) {
                ec = std::make_error_code(std::errc::invalid_argument);
                return false;
        }

        // Fail if file directories are different.
        const auto srcNorm = srcFile.parent_path().lexically_normal();
        const auto destNorm = destFile.parent_path().lexically_normal();
        if (srcNorm != destNorm) {
                ec = std::make_error_code(std::errc::invalid_argument);
                return false;
        }

        auto exists = fileExists(destNorm, ec);
        if (ec)
                return false;

        if (exists) {
                ec = std::make_error_code(std::errc::file_exists);
                return false;
        }

        std::filesystem::rename(srcFile, destFile, ec);

        return !ec;
}

/**
 * Generates an alternative file path by appending a numeric suffix to the
 * filename if a file with the original name already exists.
 *
 * Returns the original path if it is available, or an alternative path
 * with an incrementing numeric suffix.
 * Returns an empty path if a filesystem error occurs or no available
 * alternative path can be found.
 *
 * @param file Original file path.
 */
std::filesystem::path NfFileUtils::alternativeFile(const std::filesystem::path& file)
{
        if (file.empty())
                return {};

        std::error_code ec;
        int suffixNumber = 0;
        const auto filePath = file.parent_path();
        auto fileName = file.filename();
        while (suffixNumber < std::numeric_limits<int>::max()) {
                const auto alternativeFile = filePath / fileName;
                const auto exists = fileExists(alternativeFile, ec);
                if (ec)
                        return {};

                if (!exists)
                        return alternativeFile;

                suffixNumber++;
                fileName = file.stem();
                fileName += std::filesystem::path("_" + std::to_string(suffixNumber));
                fileName += file.extension();
        }

        return {};
}

bool NfFileUtils::isSubPath(const std::filesystem::path& path,
                            const std::filesystem::path& parent)
{
        const auto relativePath = path.lexically_relative(parent);
        return !relativePath.empty()
                && *relativePath.begin() != "..";
}

bool NfFileUtils::isSamePath(const std::filesystem::path& path1,
                             const std::filesystem::path& path2)
{
        return path1.lexically_normal() == path2.lexically_normal();
}

std::filesystem::path NfFileUtils::relativePath(const std::filesystem::path& path,
                                                const std::filesystem::path& parent)
{
        const auto relativePath = path.lexically_relative(parent);

        if (relativePath.empty() || relativePath.is_absolute()
            || *relativePath.begin() == "..") {
                return {};
        }

        return relativePath;
}


} // namespace NfCore
