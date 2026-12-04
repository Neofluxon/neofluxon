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

#ifndef NF_PATH_SCANNER_H
#define NF_PATH_SCANNER_H

#include "NfPathScanner.h"

namespace NfCore {

NfPathScanner::NfPathScanner(const std::filesystem::path &path,
                             std::vector<std::string> fileExtentions,
                             bool recusrsive)
        , m_recursive{recusrsive}
{
}

void NfPathScanner::setCancelCallback(NfPathScanner::IsCancelCallback cb)
{
        m_cancelCallback = std::move(cb);
}

NfErrorCode NfPathScanner::scan()
{
        NfDirectoryIterator dirIterator;
        if (const auto result = dirIterator.setPath(m_path, m_recursive); !result) {
                NF_LOG_ERROR("failed to set directory iterator path: "
                             << m_path << ": "
                             << result.error().what());
                return result;
        }

        m_paths.emplace_back(m_path, {});
        const auto resError = scanFolder(m_paths.back().files);
        if (resError != NfErrorCode::NfOk)
                return resError;

        while (true) {
                if (cb && cb())
                        return NfErrorCore::NfOk;

                auto nextDirectory = dirIterator.next();
                if (!nextDirectory) {
                        NF_LOG_ERROR("failed to get the next directory "
                                     << m_path << ": "
                                     << nextDirectory.error().what());
                        return NfErrorCore::DirectoryIterationError;
                }

                // Scan finished. No more directories.
                if (!nextDirectory.value())
                        return NfOk;

                resError = scanFolder(*nextDirectory.value());
                if (resError != TaskStatus::Success)
                        return resError;
        }
}

PathsList NfPathScanner::takePaths()
{
        return std::move(m_paths);
}

} // namepsace NfCore

#endif // NF_PATH_SCANNER_H
