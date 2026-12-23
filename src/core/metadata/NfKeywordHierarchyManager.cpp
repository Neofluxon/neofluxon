/**
 * File name: NfKeywordHierarchyManager.cpp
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

#include "NfKeywordHierarchyManager.h"

#include "NfDatabase.h"
#include "NfKeywordCodec.h"
#include "NfKeywordCodecFactory.h"
#include "NfLogger.h"

#include <unordered_map>
#include <utility>

namespace NfCore {

namespace {

NfKeywordHierarchy toHierarchy(const std::vector<NfKeywordEntry>& entries)
{
        std::unordered_map<int64_t, std::vector<const NfKeywordEntry*>> children;
        for (const auto& entry : entries)
                children[entry.parentId].push_back(&entry);

        NfKeywordHierarchy hierarchy;
        const auto appendChildren = [&children](const auto& self,
                                                 int64_t parentId,
                                                 NfKeywordHierarchy& parent) -> void {
                const auto found = children.find(parentId);
                if (found == children.end())
                        return;

                for (const auto* entry : found->second) {
                        parent.push_back({entry->name, {}});
                        self(self, entry->id, parent.back().children);
                }
        };
        appendChildren(appendChildren, -1, hierarchy);
        return hierarchy;
}

} // namespace

NfKeywordHierarchyManager::NfKeywordHierarchyManager(NfDatabase* database)
        : m_database{database}
{
}

bool NfKeywordHierarchyManager::keywordEntries(
        std::vector<NfKeywordEntry>& entries) const
{
        if (!m_database)
                return false;

        NfDatabase::Transaction transaction{
                m_database, NfDatabase::Transaction::Mode::LockOnly};
        return m_database->getKeywordEntries(entries);
}

int64_t NfKeywordHierarchyManager::addKeyword(std::string_view name,
                                               int64_t parentId)
{
        if (!m_database || name.empty())
                return -1;

        NfDatabase::Transaction transaction{m_database};
        const auto keywordId = m_database->addKeyword(name, parentId);
        if (keywordId > 0)
                transaction.commit();
        return keywordId;
}

bool NfKeywordHierarchyManager::renameKeyword(int64_t keywordId,
                                               std::string_view name)
{
        if (!m_database || keywordId <= 0 || name.empty())
                return false;

        NfDatabase::Transaction transaction{m_database};
        if (!m_database->renameKeyword(keywordId, name))
                return false;
        transaction.commit();
        return true;
}

bool NfKeywordHierarchyManager::moveKeyword(int64_t keywordId,
                                             int64_t parentId)
{
        if (!m_database || keywordId <= 0 || parentId == keywordId)
                return false;

        NfDatabase::Transaction transaction{m_database};
        std::vector<NfKeywordEntry> entries;
        if (!m_database->getKeywordEntries(entries))
                return false;

        std::unordered_map<int64_t, int64_t> parents;
        for (const auto& entry : entries)
                parents.emplace(entry.id, entry.parentId);
        if (!parents.contains(keywordId)
            || (parentId >= 0 && !parents.contains(parentId)))
                return false;

        auto ancestorId = parentId;
        while (ancestorId >= 0) {
                if (ancestorId == keywordId)
                        return false;
                const auto ancestor = parents.find(ancestorId);
                if (ancestor == parents.end())
                        return false;
                ancestorId = ancestor->second;
        }

        if (!m_database->moveKeyword(keywordId, parentId))
                return false;
        transaction.commit();
        return true;
}

bool NfKeywordHierarchyManager::removeKeyword(int64_t keywordId)
{
        if (!m_database || keywordId <= 0)
                return false;

        NfDatabase::Transaction transaction{m_database};
        if (!m_database->deleteKeyword(keywordId))
                return false;
        transaction.commit();
        return true;
}

bool NfKeywordHierarchyManager::mergeNodes(
        const NfKeywordHierarchy& nodes,
        int64_t parentId)
{
        for (const auto& node : nodes) {
                if (node.name.empty())
                        return false;

                auto keywordId = m_database->findKeyword(node.name, parentId);
                if (!keywordId)
                        keywordId = m_database->addKeyword(node.name, parentId);
                if (!keywordId || *keywordId <= 0
                    || !mergeNodes(node.children, *keywordId))
                        return false;
        }
        return true;
}

bool NfKeywordHierarchyManager::importHierarchy(
        const std::filesystem::path& inputFile,
        NfKeywordFormat format)
{
        if (!m_database)
                return false;

        auto codec = NfKeywordCodecFactory::createCodec(format);
        if (!codec) {
                NF_LOG_ERROR("unsupported keyword hierarchy format");
                return false;
        }

        NfKeywordHierarchy hierarchy;
        if (!codec->decode(hierarchy, inputFile))
                return false;

        NfDatabase::Transaction transaction{m_database};
        if (!mergeNodes(hierarchy, -1)) {
                NF_LOG_ERROR("can't merge imported keyword hierarchy");
                return false;
        }
        transaction.commit();
        return true;
}

bool NfKeywordHierarchyManager::exportHierarchy(
        const std::filesystem::path& outputFile,
        NfKeywordFormat format) const
{
        if (!m_database)
                return false;

        auto codec = NfKeywordCodecFactory::createCodec(format);
        if (!codec) {
                NF_LOG_ERROR("unsupported keyword hierarchy format");
                return false;
        }

        std::vector<NfKeywordEntry> entries;
        if (!keywordEntries(entries))
                return false;

        return codec->encode(toHierarchy(entries), outputFile);
}

} // namespace NfCore
