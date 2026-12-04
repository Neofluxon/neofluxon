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

#include "NfFolderFiles.h"

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace NfCore {

class NfPathScanner {
public:
        using IsCancelCallback = std::function<bool()>;
        using PathsList = std::vector<NfFolderFiles>;
        explicit NfPathScanner(const std::filesystem::path &path,
                               std::vector<std::string> fileExtensions = {},
                               bool recursive = false);
        bool scan(IsCancelCallback isCancelled = {});
        const PathsList& paths() const;

private:
        bool scanFolder(const std::filesystem::path& folder,
                        const IsCancelCallback& isCancelled);

        std::filesystem::path m_path;
        std::vector<std::string> m_fileExtensions;
        bool m_recursive{false};
        PathsList m_paths;
};

} // namepsace NfCore

#endif // NF_PATH_SCANNER_H
