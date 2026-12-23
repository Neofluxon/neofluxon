/**
 * File name: NfKeywordHierarchyAdapter.cpp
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

#include "NfKeywordHierarchyAdapter.h"

#include "core/metadata/NfKeywordHierarchyManager.h"

#include <algorithm>

namespace NfUi {

NfKeywordHierarchyAdapter::NfKeywordHierarchyAdapter(
        NfCore::NfKeywordHierarchyManager* manager,
        QObject* parent)
        : QObject{parent}
        , m_manager{manager}
{
}

bool NfKeywordHierarchyAdapter::keywordEntries(
        std::vector<NfCore::NfKeywordEntry>& entries) const
{
        return m_manager && m_manager->keywordEntries(entries);
}

bool NfKeywordHierarchyAdapter::assignedKeywordIds(
        quint64 photoId,
        std::vector<int64_t>& keywordIds) const
{
        return m_manager && m_manager->assignedKeywordIds(photoId, keywordIds);
}

std::vector<int64_t> NfKeywordHierarchyAdapter::recentKeywordIds() const
{
        return m_recentKeywordIds;
}

int64_t NfKeywordHierarchyAdapter::addKeyword(std::string_view name,
                                               int64_t parentId)
{
        const auto keywordId = m_manager
                ? m_manager->addKeyword(name, parentId) : -1;
        if (keywordId > 0)
                emit hierarchyChanged();
        return keywordId;
}

int64_t NfKeywordHierarchyAdapter::createKeyword(
        std::string_view name,
        int64_t parentId,
        quint64 photoId,
        bool assignToPhoto)
{
        const auto keywordId = m_manager
                ? m_manager->createKeyword(name, parentId, photoId, assignToPhoto)
                : -1;
        if (keywordId <= 0)
                return keywordId;

        emit hierarchyChanged();
        if (assignToPhoto) {
                m_recentKeywordIds.erase(
                        std::remove(m_recentKeywordIds.begin(),
                                    m_recentKeywordIds.end(),
                                    keywordId),
                        m_recentKeywordIds.end());
                m_recentKeywordIds.insert(m_recentKeywordIds.begin(), keywordId);
                if (m_recentKeywordIds.size() > 8)
                        m_recentKeywordIds.resize(8);
                emit photoKeywordsChanged(photoId);
        }
        return keywordId;
}

bool NfKeywordHierarchyAdapter::assignKeyword(quint64 photoId,
                                               int64_t keywordId,
                                               bool assigned)
{
        if (!m_manager || !m_manager->assignKeyword(photoId, keywordId, assigned))
                return false;

        if (assigned) {
                m_recentKeywordIds.erase(
                        std::remove(m_recentKeywordIds.begin(),
                                    m_recentKeywordIds.end(),
                                    keywordId),
                        m_recentKeywordIds.end());
                m_recentKeywordIds.insert(m_recentKeywordIds.begin(), keywordId);
                if (m_recentKeywordIds.size() > 8)
                        m_recentKeywordIds.resize(8);
        }
        emit photoKeywordsChanged(photoId);
        return true;
}

bool NfKeywordHierarchyAdapter::renameKeyword(int64_t keywordId,
                                               std::string_view name)
{
        const bool renamed = m_manager
                && m_manager->renameKeyword(keywordId, name);
        if (renamed)
                emit hierarchyChanged();
        return renamed;
}

bool NfKeywordHierarchyAdapter::moveKeyword(int64_t keywordId,
                                             int64_t parentId)
{
        const bool moved = m_manager
                && m_manager->moveKeyword(keywordId, parentId);
        if (moved)
                emit hierarchyChanged();
        return moved;
}

bool NfKeywordHierarchyAdapter::removeKeyword(int64_t keywordId)
{
        const bool removed = m_manager
                && m_manager->removeKeyword(keywordId);
        if (removed)
                emit hierarchyChanged();
        return removed;
}

bool NfKeywordHierarchyAdapter::importHierarchy(
        const std::filesystem::path& inputFile,
        NfCore::NfKeywordFormat format)
{
        const bool imported = m_manager
                && m_manager->importHierarchy(inputFile, format);
        if (imported)
                emit hierarchyChanged();
        return imported;
}

bool NfKeywordHierarchyAdapter::exportHierarchy(
        const std::filesystem::path& outputFile,
        NfCore::NfKeywordFormat format) const
{
        return m_manager && m_manager->exportHierarchy(outputFile, format);
}

} // namespace NfUi
