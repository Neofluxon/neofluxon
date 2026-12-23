/**
 * File name: NfKeywordHierarchyAdapter.h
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

#ifndef NF_KEYWORD_HIERARCHY_ADAPTER_H
#define NF_KEYWORD_HIERARCHY_ADAPTER_H

#include "core/NfPhoto.h"
#include "core/library/NfSourceRecords.h"
#include "core/metadata/NfKeywordCodecFactory.h"

#include <QObject>

#include <cstdint>
#include <filesystem>
#include <string_view>
#include <vector>

namespace NfCore {
class NfKeywordHierarchyManager;
}

namespace NfUi {

class NfKeywordHierarchyAdapter : public QObject {
        Q_OBJECT

public:
        explicit NfKeywordHierarchyAdapter(
                NfCore::NfKeywordHierarchyManager* manager,
                QObject* parent = nullptr);

        bool keywordEntries(std::vector<NfCore::NfKeywordEntry>& entries) const;
        bool assignedKeywordIds(quint64 photoId,
                                std::vector<int64_t>& keywordIds) const;
        std::vector<int64_t> recentKeywordIds() const;
        int64_t addKeyword(std::string_view name, int64_t parentId = -1);
        int64_t createKeyword(std::string_view name,
                              int64_t parentId,
                              quint64 photoId,
                              bool assignToPhoto);
        bool assignKeyword(quint64 photoId,
                           int64_t keywordId,
                           bool assigned);
        bool renameKeyword(int64_t keywordId, std::string_view name);
        bool moveKeyword(int64_t keywordId, int64_t parentId);
        bool removeKeyword(int64_t keywordId);
        bool importHierarchy(const std::filesystem::path& inputFile,
                             NfCore::NfKeywordFormat format);
        bool exportHierarchy(const std::filesystem::path& outputFile,
                             NfCore::NfKeywordFormat format) const;

signals:
        void hierarchyChanged();
        void photoKeywordsChanged(quint64 photoId);

private:
        NfCore::NfKeywordHierarchyManager* m_manager;
        std::vector<int64_t> m_recentKeywordIds;
};

} // namespace NfUi

#endif // NF_KEYWORD_HIERARCHY_ADAPTER_H
