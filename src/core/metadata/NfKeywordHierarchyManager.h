/**
 * File name: NfKeywordHierarchyManager.h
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
 * Neofluxon is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef NF_KEYWORD_HIERARCHY_MANAGER_H
#define NF_KEYWORD_HIERARCHY_MANAGER_H

#include "NfKeywordCodec.h"
#include "NfKeywordCodecFactory.h"
#include "NfPhoto.h"
#include "NfSourceRecords.h"

#include <filesystem>
#include <cstdint>
#include <string_view>
#include <vector>

namespace NfCore {

class NfDatabase;

class NfKeywordHierarchyManager {
public:
        explicit NfKeywordHierarchyManager(NfDatabase* database);

        bool keywordEntries(std::vector<NfKeywordEntry>& entries) const;
        bool assignedKeywordIds(std::uint64_t photoId,
                                std::vector<int64_t>& keywordIds) const;
        int64_t addKeyword(std::string_view name, int64_t parentId = -1);
        int64_t createKeyword(std::string_view name,
                              int64_t parentId,
                              std::uint64_t photoId,
                              bool assignToPhoto);
        bool assignKeyword(std::uint64_t photoId,
                           int64_t keywordId,
                           bool assigned);
        bool renameKeyword(int64_t keywordId, std::string_view name);
        bool moveKeyword(int64_t keywordId, int64_t parentId);
        bool removeKeyword(int64_t keywordId);
        bool importHierarchy(const std::filesystem::path& inputFile,
                             NfKeywordFormat format);
        bool exportHierarchy(const std::filesystem::path& outputFile,
                             NfKeywordFormat format) const;

private:
        bool mergeNodes(const NfKeywordHierarchy& nodes, int64_t parentId);

        NfDatabase* m_database;
};

} // namespace NfCore

#endif // NF_KEYWORD_HIERARCHY_MANAGER_H
