/**
 * File name: NfImportOptions.h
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
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef NF_IMPORT_OPTIONS_H
#define NF_IMPORT_OPTIONS_H

#include <optional>
#include <string>

namespace NfCore {

struct NfImportOptions
{
        bool loadSidecars{true};
        bool overwriteExistingMetadata{false};
        std::optional<int> rating;
        std::optional<bool> favorite;
        std::optional<std::string> title;
        std::optional<std::string> creator;
        std::optional<std::string> copyright;
        std::optional<std::string> keywords;
        std::optional<std::string> caption;
};

} // namespace NfCore

#endif // NF_IMPORT_OPTIONS_H
