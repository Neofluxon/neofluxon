/**
 * File name: NfLibraryTreeModel.h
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

#ifndef NF_LIBRARY_TREE_MODEL_H
#define NF_LIBRARY_TREE_MODEL_H

#include <QAbstractItemModel>

#include "core/library/NfLibraryTreeTask.h"
#include "core/utils/NfTimeUtils.h"

#include <QStringList>

#include <cstdint>
#include <memory>
#include <optional>
#include <unordered_map>
#include <utility>

namespace NfCore {
class NfLibrary;
class NfLibraryRepresentation;
class NfLibraryTreeNode;
struct NfLibraryQuery;
}

namespace NfUi {
class NfLibraryAdapter;
}

namespace NfDesktop {

class NfDesktopContext;
class NfLibraryTreeItem;

class NfLibraryTreeModel : public QAbstractItemModel {
        Q_OBJECT

 public:
        enum Role {
                LibraryIdRole = Qt::UserRole + 1
        };

        struct EquipmentInfo {
                int64_t id{-1};
                QString name;
        };

        struct Equipment {
                std::vector<EquipmentInfo> cameras;
                std::vector<EquipmentInfo> lenses;
        };

        struct KeywordInfo {
                int64_t id{-1};
                QString path;
        };

        explicit NfLibraryTreeModel(const NfDesktopContext& ctx,
                                    QObject* parent = nullptr);
        ~NfLibraryTreeModel() override;

 public:
        QModelIndex index(int row,
                          int column,
                          const QModelIndex& parent = QModelIndex()) const override;
        QModelIndex parent(const QModelIndex& index) const override;
        int rowCount(const QModelIndex& parent = QModelIndex()) const override;
        int columnCount(const QModelIndex& parent = QModelIndex()) const override;
        QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
        Qt::ItemFlags flags(const QModelIndex& index) const override;
        bool addLibrary(const QString &name);
        bool updateLibraryName(int64_t libraryId, const QString& name);
        bool removeLibrary(int64_t libraryId);
        int libraryRow(int64_t libraryId) const;
        QModelIndex libraryIndexById(int64_t libraryId) const;
        QModelIndex indexForQuery(const NfCore::NfLibraryQuery& query) const;
        Equipment getEquipment(int64_t libraryId) const;
        std::vector<KeywordInfo> getKeywords(int64_t libraryId) const;
        std::optional<NfCore::NfDateRange> getDateTimeRange(int64_t libraryId) const;

protected slots:
        void onTreeUpdated(const NfCore::NfLibraryTreeSnapshot& snapshot);
        void onLibraryBranchUpdated(const NfCore::NfLibrarySnapshot& snapshot);

signals:
        void treeLoaded();

 private:
        NfLibraryTreeItem* itemFromIndex(const QModelIndex& index) const;
        void updateTree();
        void installTree(const NfCore::NfLibraryTreeSnapshot& snapshot);
        void addLibrarySnapshot(const NfCore::NfLibrarySnapshot& library);
        void populateChildNodes(const std::vector<NfCore::NfLibraryTreeNodeSnapshot>& children,
                                NfLibraryTreeItem* parentItem);

        NfUi::NfLibraryAdapter* m_library;
        std::unique_ptr<NfLibraryTreeItem> m_root;
        std::unordered_map<int64_t, int> m_libraryRows;
        std::unordered_map<int64_t, NfCore::NfDateRange> m_timelineRanges;
        uint64_t m_loadGeneration{0};
};

} // namespace NfDesktop

#endif // NF_LIBRARY_TREE_MODEL_H
