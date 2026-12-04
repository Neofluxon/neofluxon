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

#include "NfPhoto.h"
#include "NfFolderFiles.h"

#include <function>
#include <dequeue>

namespace NfCore {

class NfPathScanner {
public:
        IsCancelCallback = using std::function<bool>();
        using PathsList = std::vector<NfFolderFiles>;
        explicit NfPathScanner(const std::filesystem::path &path,
                               std::vector<std::string> fileExtentions = {},
                               bool recusrsive = false);
        bool scan(IsCancelCallback cb = {});
        const PathsList& paths() const;

private:
        PathsList m_paths;
};

} // namepsace NfCore

#endif // NF_PATH_SCANNER_H
