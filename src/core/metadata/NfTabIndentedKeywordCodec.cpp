/**
 * File name: NfTabIndentedKeywordCodec.cpp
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

#include "NfTabIndentedKeywordCodec.h"

#include "NfLogger.h"

#include <expected>
#include <fstream>
#include <string_view>
#include <utility>

namespace NfCore {

namespace {

std::expected<NfKeywordHierarchy, std::string>
decodeTabIndentedKeywords(std::istream& input)
{
        NfKeywordHierarchy hierarchy;
        std::vector<NfKeywordHierarchyNode*> ancestors;
        std::string line;
        std::size_t lineNumber{};

        while (std::getline(input, line)) {
                ++lineNumber;
                if (!line.empty() && line.back() == '\r')
                        line.pop_back();
                if (lineNumber == 1
                    && line.starts_with("\xEF\xBB\xBF"))
                        line.erase(0, 3);
                if (line.empty())
                        continue;

                const auto indent = line.find_first_not_of('\t');
                const auto depth = indent == std::string::npos
                        ? line.size() : indent;
                const auto name = indent == std::string::npos
                        ? std::string_view{}
                        : std::string_view{line}.substr(indent);
                if (name.empty()) {
                        return std::unexpected(
                                "empty keyword at line "
                                + std::to_string(lineNumber));
                }
                if (name.find('\t') != std::string_view::npos) {
                        return std::unexpected(
                                "tab inside keyword at line "
                                + std::to_string(lineNumber));
                }
                if (depth > ancestors.size()) {
                        return std::unexpected(
                                "indentation skips a hierarchy level at line "
                                + std::to_string(lineNumber));
                }

                ancestors.resize(depth);
                if (depth == 0) {
                        hierarchy.push_back({std::string{name}, {}});
                        ancestors.push_back(&hierarchy.back());
                } else {
                        auto& parent = *ancestors[depth - 1];
                        parent.children.push_back({std::string{name}, {}});
                        ancestors.push_back(&parent.children.back());
                }
        }

        if (input.bad())
                return std::unexpected("failed to read keyword hierarchy");

        return hierarchy;
}

std::expected<void, std::string>
encodeTabIndentedKeywords(const NfKeywordHierarchy& hierarchy,
                          std::ostream& output)
{
        const auto writeNode = [&](const auto& self,
                                   const NfKeywordHierarchyNode& node,
                                   std::size_t depth) -> bool {
                if (node.name.empty()
                    || node.name.find_first_of("\t\r\n") != std::string::npos)
                        return false;

                for (std::size_t level = 0; level < depth; ++level)
                        output.put('\t');
                output << node.name << '\n';
                if (!output)
                        return false;

                for (const auto& child : node.children) {
                        if (!self(self, child, depth + 1))
                                return false;
                }
                return true;
        };

        for (const auto& root : hierarchy) {
                if (!writeNode(writeNode, root, 0)) {
                        if (!output)
                                return std::unexpected(
                                        "failed to write keyword hierarchy");
                        return std::unexpected(
                                "keyword names must be non-empty and cannot "
                                "contain tabs or line breaks");
                }
        }

        if (!output)
                return std::unexpected("failed to write keyword hierarchy");

        return {};
}

} // namespace

bool NfTabIndentedKeywordCodec::decode(
        NfKeywordHierarchy& hierarchy,
        const std::filesystem::path& inputFile) const
{
        std::ifstream input{inputFile, std::ios::binary};
        if (!input) {
                NF_LOG_ERROR("can't open keyword hierarchy file "
                             << inputFile);
                return false;
        }

        auto decoded = decodeTabIndentedKeywords(input);
        if (!decoded) {
                NF_LOG_ERROR("can't decode keyword hierarchy from "
                             << inputFile << ": " << decoded.error());
                return false;
        }

        hierarchy = std::move(*decoded);
        return true;
}

bool NfTabIndentedKeywordCodec::encode(
        const NfKeywordHierarchy& hierarchy,
        const std::filesystem::path& outputFile) const
{
        std::ofstream output{outputFile,
                             std::ios::binary | std::ios::trunc};
        if (!output) {
                NF_LOG_ERROR("can't open keyword hierarchy file for writing "
                             << outputFile);
                return false;
        }

        const auto result = encodeTabIndentedKeywords(hierarchy, output);
        if (!result) {
                NF_LOG_ERROR("can't encode keyword hierarchy to "
                             << outputFile << ": " << result.error());
                return false;
        }

        output.flush();
        if (!output) {
                NF_LOG_ERROR("can't write keyword hierarchy file "
                             << outputFile);
                return false;
        }

        return true;
}

} // namespace NfCore
