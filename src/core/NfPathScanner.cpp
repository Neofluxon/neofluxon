/**
 * File name: NfPathScanner.h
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

#include "NfPathScanner.h"
#include "NfDirectoryIterator.h"
#include "NfPhotoDirectoryIterator.h"
#include "NfLogger.h"

#include <utility>

namespace NfCore {

NfPathScanner::NfPathScanner(const std::filesystem::path &path,
                             std::vector<std::string> fileExtensions,
                             bool recursive)
        : m_path{path}
        , m_fileExtensions{std::move(fileExtensions)}
        , m_recursive{recursive}
{
}

bool NfPathScanner::scan(IsCancelCallback isCancelled)
{
        m_paths.clear();
        const auto failScan = [this]() {
                m_paths.clear();
                return false;
        };

        NfDirectoryIterator dirIterator;
        if (const auto result = dirIterator.setPath(m_path, m_recursive); !result) {
                NF_LOG_ERROR("failed to set directory iterator path: "
                             << m_path << ": "
                             << result.error().what());
                return failScan();
        }

        if (isCancelled && isCancelled())
                return failScan();
        if (!scanFolder(m_path, isCancelled))
                return failScan();
        if (!m_recursive)
                return true;

        while (true) {
                if (isCancelled && isCancelled())
                        return failScan();

                auto nextDirectory = dirIterator.next();
                if (!nextDirectory) {
                        NF_LOG_ERROR("failed to get the next directory "
                                     << m_path << ": "
                                     << nextDirectory.error().what());
                        return failScan();
                }

                if (!nextDirectory.value())
                        return true;

                if (!scanFolder(*nextDirectory.value(), isCancelled))
                        return failScan();
        }
}

bool NfPathScanner::scanFolder(const std::filesystem::path& folder,
                               const IsCancelCallback& isCancelled)
{
        NfPhotoDirectoryIterator photoIterator;
        if (!m_fileExtensions.empty())
                photoIterator.setExtensions(m_fileExtensions);

        if (const auto result = photoIterator.setPath(folder, false); !result) {
                NF_LOG_ERROR("failed to scan photos in folder "
                             << folder << ": " << result.error().what());
                return false;
        }

        NfFolderFiles folderFiles{folder, {}};
        while (true) {
                if (isCancelled && isCancelled())
                        return false;

                auto nextPhoto = photoIterator.next();
                if (!nextPhoto) {
                        NF_LOG_ERROR("failed to scan photos in folder "
                                     << folder << ": "
                                     << nextPhoto.error().what());
                        return false;
                }

                if (!nextPhoto.value())
                        break;

                folderFiles.files.push_back(
                        nextPhoto.value()->path().filename().string());
        }

        if (!folderFiles.files.empty())
                m_paths.push_back(std::move(folderFiles));

        return true;
}

const NfPathScanner::PathsList& NfPathScanner::paths() const
{
        return m_paths;
}

} // namespace NfCore
