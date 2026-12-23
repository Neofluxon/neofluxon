/**
 * File name: NfKeywordHierarchyModel.h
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

#ifndef NF_KEYWORD_HIERARCHY_MODEL_H
#define NF_KEYWORD_HIERARCHY_MODEL_H

#include "core/metadata/NfKeywordCodecFactory.h"

#include <QStandardItemModel>

#include <cstdint>
#include <filesystem>
#include <string_view>

namespace NfUi {
class NfKeywordHierarchyAdapter;
}

namespace NfDesktop {

class NfKeywordHierarchyModel : public QStandardItemModel {
public:
        enum Role {
                KeywordIdRole = Qt::UserRole + 1,
                KeywordNameRole,
                KeywordPhotoCountRole,
                KeywordPathRole,
                KeywordAssignedRole
        };

        explicit NfKeywordHierarchyModel(
                NfUi::NfKeywordHierarchyAdapter* adapter,
                QObject* parent = nullptr);

        bool reload();
        void setPhotoId(quint64 photoId);
        quint64 photoId() const;
        int64_t addKeyword(std::string_view name, int64_t parentId = -1);
        int64_t createKeyword(std::string_view name,
                              int64_t parentId,
                              bool assignToPhoto);
        bool assignKeyword(int64_t keywordId, bool assigned);
        bool renameKeyword(int64_t keywordId, std::string_view name);
        bool moveKeyword(int64_t keywordId, int64_t parentId);
        bool removeKeyword(int64_t keywordId);
        QModelIndex indexForKeyword(int64_t keywordId) const;
        int64_t keywordId(const QModelIndex& index) const;
        QString keywordPath(const QModelIndex& index) const;
        QVector<QModelIndex> searchMatches(const QString& query) const;
        QVector<QModelIndex> recentKeywords() const;
        bool importHierarchy(const std::filesystem::path& inputFile,
                             NfCore::NfKeywordFormat format);
        bool exportHierarchy(const std::filesystem::path& outputFile,
                             NfCore::NfKeywordFormat format) const;

private:
        QModelIndex findKeyword(const QModelIndex& parent,
                                int64_t keywordId) const;
        void collectMatches(const QModelIndex& parent,
                            const QString& query,
                            QVector<QModelIndex>& matches) const;

        NfUi::NfKeywordHierarchyAdapter* m_adapter;
        quint64 m_photoId{0};
};

} // namespace NfDesktop

#endif // NF_KEYWORD_HIERARCHY_MODEL_H
