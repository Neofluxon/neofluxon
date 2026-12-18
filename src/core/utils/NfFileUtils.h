/**
 * File name: NfFileUtils.h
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

#ifndef NF_FILE_UTILS_H
#define NF_FILE_UTILS_H

#include <filesystem>
#include <string>
#include <string_view>
#include <functional>
#include <optional>
#include <system_error>
#include <chrono>
#include <cstdint>

namespace NfCore {

class NfFileUtils {
public:
        enum class Case {
                Preserve,
                Upper,
                Lower
        };

        using IsCanceledCallback = std::function<bool()>;

        NfFileUtils() = delete;
        static std::filesystem::path pathFromUtf8(std::string_view path);
        static std::string pathToUtf8(const std::filesystem::path& path);
        static std::filesystem::path absolutePath(const std::filesystem::path& path,
                                                  std::error_code& ec);
        static std::string extension(const std::filesystem::path& path,
                                     Case casing = Case::Preserve);
        static bool fileExists(const std::filesystem::path& path,
                               std::error_code& ec);
        static bool isDirectory(const std::filesystem::path& path,
                                std::error_code& ec);
        static bool directoryExists(const std::filesystem::path& dir,
                                    std::error_code& ec);
        static std::optional<std::uintmax_t> fileSize(const std::filesystem::path& path);
        static std::optional<std::chrono::system_clock::time_point>
        modificationTime(const std::filesystem::path& path);
        static bool copy(const std::filesystem::path& srcFile,
                         const std::filesystem::path& destFile,
                         std::error_code& ec,
                         IsCanceledCallback cb);
        static std::filesystem::path safeCopy(const std::filesystem::path& srcFile,
                                              const std::filesystem::path& destFile,
                                              std::error_code& ec,
                                              IsCanceledCallback cb);
        static bool copyFolder(const std::filesystem::path& sourceFolder,
                               const std::filesystem::path& destinationFolder,
                               std::error_code& ec,
                               IsCanceledCallback cb);
        static bool removeDirSafely(const std::filesystem::path& directory,
                                    std::error_code& ec);
        static bool move(const std::filesystem::path& srcFile,
                         const std::filesystem::path& destFile,
                         std::error_code& ec,
                         IsCanceledCallback cb);
        static bool filesIdentical(const std::filesystem::path& file1,
                                   const std::filesystem::path& file2,
                                   std::error_code& ec,
                                   IsCanceledCallback cb);
        static bool rename(const std::filesystem::path& srcFile,
                           const std::filesystem::path& destFile,
                           std::error_code& ec);
        static std::filesystem::path alternativeFile(const std::filesystem::path& file);
        static bool isSubPath(const std::filesystem::path& path,
                              const std::filesystem::path& parent);
        static bool isSamePath(const std::filesystem::path& path1,
                               const std::filesystem::path& path2);
        static std::filesystem::path relativePath(const std::filesystem::path& path,
                                                  const std::filesystem::path& parent);
};

} // namespace NfCore

#endif // NF_FILE_UTILS_H
