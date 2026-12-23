/**
 * File name: NfKeywordCodec.h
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

#ifndef NF_KEYWORD_CODEC_H
#define NF_KEYWORD_CODEC_H

#include <filesystem>
#include <string>
#include <vector>

namespace NfCore {

struct NfKeywordHierarchyNode {
        std::string name;
        std::vector<NfKeywordHierarchyNode> children;

        bool operator==(const NfKeywordHierarchyNode&) const = default;
};

using NfKeywordHierarchy = std::vector<NfKeywordHierarchyNode>;

class NfKeywordCodec {
public:
        virtual ~NfKeywordCodec() = default;

        virtual bool decode(NfKeywordHierarchy& hierarchy,
                            const std::filesystem::path& inputFile) const = 0;
        virtual bool
        encode(const NfKeywordHierarchy& hierarchy,
               const std::filesystem::path& outputFile) const = 0;
};

} // namespace NfCore

#endif // NF_KEYWORD_CODEC_H
