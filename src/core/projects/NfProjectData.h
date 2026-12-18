/**
 * File name: NfProjectData.h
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

#ifndef NF_PROJECT_DATA_H
#define NF_PROJECT_DATA_H

#include "NfPhoto.h"

#include <cstdint>
#include <string>
#include <filesystem>
#include <chrono>
#include <optional>

namespace NfCore {

enum class NfProjectStatus {
        Active    = 0,
        Archiving = 1,
        Archived  = 2
};

struct NfProjectData {
        int64_t id{-1};
        std::string name;
        std::string description;
        /* Project folder path */
        std::filesystem::path path;
        NfProjectStatus status{};
        int numberOfPhotos{0};
        std::chrono::system_clock::time_point updated;
        NfPhoto thubnail;
};

} // namespace NfCore

#endif // NF_PROJECT_DATA_H
