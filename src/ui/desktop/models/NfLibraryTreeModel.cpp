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

#include "NfLibraryTreeModel.h"
#include "NfDesktopStyleResources.h"
#include "NfDesktopContext.h"
#include "NfLibraryTreeItem.h"
#include "NfLibraryTreeSnapshot.h"
#include "NfLibraryAdapter.h"
#include "core/library/NfLibrary.h"
#include "core/NfLogger.h"

#include <QIcon>
#include <QMetaObject>
#include <QPointer>

using namespace NfCore;
using namespace NfUi;

namespace NfDesktop {

NfLibraryTreeModel::NfLibraryTreeModel(const NfDesktopContext& ctx, QObject* parent)
        : QAbstractItemModel(parent)
        , m_library{ctx.library()}
{
        m_root = std::make_unique<NfLibraryTreeItem>(tr("Libraries"),
                                                     NfLibraryTreeItem::NodeType::Root);

        QObject::connect(m_library,
                         &NfLibraryAdapter::libraryTreeUpdated,
                         this,
                         &NfLibraryTreeModel::onTreeUpdated);
        QObject::connect(m_library,
                         &NfLibraryAdapter::libraryBranchUpdated,
                         this,
                         &NfLibraryTreeModel::onLibraryBranchUpdated);
        updateTree();
}

NfLibraryTreeModel::~NfLibraryTreeModel() = default;

QModelIndex NfLibraryTreeModel::index(int row,
                                      int column,
                                      const QModelIndex& parent) const
{
        if (!hasIndex(row, column, parent))
                return QModelIndex();

        auto* parentItem = itemFromIndex(parent);
        auto* childItem = parentItem->child(row);
        if (!childItem)
                return QModelIndex();

        return createIndex(row, column, childItem);
}

QModelIndex NfLibraryTreeModel::parent(const QModelIndex& index) const
{
        if (!index.isValid())
                return QModelIndex();

        auto* childItem = static_cast<NfLibraryTreeItem*>(index.internalPointer());
        auto* parentItem = childItem->parent();
        if (!parentItem || parentItem == m_root.get())
                return QModelIndex();

        return createIndex(parentItem->row(),
                           0,
                           parentItem);
}

int NfLibraryTreeModel::rowCount(const QModelIndex& parent) const
{
        auto* parentItem = itemFromIndex(parent);
        return parentItem->childCount();
}

int NfLibraryTreeModel::columnCount(const QModelIndex&) const
{
        return 1;
}

QVariant NfLibraryTreeModel::data(const QModelIndex& index, int role) const
{
        if (!index.isValid())
                return {};

        auto* item = static_cast<NfLibraryTreeItem*>(index.internalPointer());
        if (!item)
                return {};

        switch (role) {
        case Role::LibraryIdRole:
                if (item->type() == NfLibraryTreeItem::NodeType::Library) {
                        const auto value = item->value();
                        if (const auto* libraryId = std::get_if<int64_t>(&value))
                                return QVariant::fromValue<qlonglong>(
                                        static_cast<qlonglong>(*libraryId));
                }
                break;
        case Qt::DisplayRole:
                if (const auto photoCount = item->photoCount())
                        return QStringLiteral("%1 (%2)")
                                .arg(item->name())
                                .arg(*photoCount);
                return item->name();
        case Qt::DecorationRole: {
                if (item->type() == NfLibraryTreeItem::NodeType::Representation) {
                        // Safely extract the int value from std::variant
                        auto val = item->value();
                        if (const auto* valPtr = std::get_if<int>(&val)) {
                                auto repType = static_cast<NfLibraryTreeItem::RepresentationType>(*valPtr);

                                switch (repType) {
                                case NfLibraryTreeItem::RepresentationType::Canonical:
                                        return QIcon(NfDesktop::icon("folder.svg"));

                                case NfLibraryTreeItem::RepresentationType::DateTime:
                                        return QIcon(NfDesktop::icon("calendar.svg"));

                                case NfLibraryTreeItem::RepresentationType::Equipment:
                                        return QIcon(NfDesktop::icon("equipment.svg"));

                                case NfLibraryTreeItem::RepresentationType::Collections:
                                        return QIcon(NfDesktop::icon("collections.svg"));

                                case NfLibraryTreeItem::RepresentationType::Keywords:
                                        return QIcon(NfDesktop::icon("keywords.svg"));

                                default:
                                        break;
                                }
                        }
                }
                break;
        }

        default:
                break;
        }

        return {};
}

Qt::ItemFlags NfLibraryTreeModel::flags(const QModelIndex& index) const
{
        if (!index.isValid())
                return Qt::NoItemFlags;

        return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

bool NfLibraryTreeModel::addLibrary(const QString &name)
{
        auto library = m_library->addLibrary(name.toStdString());
        if (library && *library) {
                m_library->requestLibraryBranch((*library)->id());
                return true;
        }

        return false;
}

bool NfLibraryTreeModel::updateLibraryName(int64_t libraryId, const QString& name)
{
        const auto row = libraryRow(libraryId);
        if (row < 0 || !m_library->updateLibrary(libraryId, name.toStdString()))
                return false;

        auto* item = m_root->child(row);
        item->setName(name);
        const auto changedIndex = index(row, 0);
        emit dataChanged(changedIndex, changedIndex, {Qt::DisplayRole});
        return true;
}

bool NfLibraryTreeModel::removeLibrary(int64_t libraryId)
{
        // Find the library row so only its branch needs to be removed.
        const auto row = libraryRow(libraryId);
        if (row < 0)
                return false;

        if (!m_library->removeLibrary(libraryId))
                return false;

        // Notify views before changing the model's backing tree.
        beginRemoveRows(QModelIndex(), row, row);
        m_root->removeChild(row);
        endRemoveRows();
        m_libraryRows.erase(libraryId);

        for (auto& entry : m_libraryRows) {
                if (entry.second > row)
                        --entry.second;
        }

        m_timelineRanges.erase(libraryId);
        return true;
}

QModelIndex NfLibraryTreeModel::libraryIndexById(int64_t libraryId) const
{
        const auto row = libraryRow(libraryId);
        return row >= 0 ? index(row, 0) : QModelIndex{};
}

QModelIndex
NfLibraryTreeModel::indexForQuery(const NfLibraryQuery& query) const
{
        // Resolve the saved query back to its library tree item.
        const auto libraryRowIndex = libraryRow(query.libraryId);
        if (libraryRowIndex < 0)
                return {};

        const auto libraryIndex = index(libraryRowIndex, 0);
        for (int row = 0; row < rowCount(libraryIndex); ++row) {
                const auto representationIndex = index(row, 0, libraryIndex);
                const auto representationValue =
                        itemFromIndex(representationIndex)->value();
                const auto* representationType =
                        std::get_if<int>(&representationValue);
                if (!representationType
                    || static_cast<NfLibraryTreeItem::RepresentationType>(
                               *representationType)
                            != query.representationType)
                        continue;

                const auto findMatchingNode =
                        [this, &query](const auto& self,
                                       const QModelIndex& parent) -> QModelIndex {
                        for (int childRow = 0; childRow < rowCount(parent);
                             ++childRow) {
                                const auto childIndex = index(childRow, 0, parent);
                                const auto childQuery =
                                        itemFromIndex(childIndex)->makeQuery();
                                if (childQuery.libraryId == query.libraryId
                                    && childQuery.representationType
                                            == query.representationType
                                    && childQuery.queryValue == query.queryValue)
                                        return childIndex;

                                const auto nestedMatch = self(self, childIndex);
                                if (nestedMatch.isValid())
                                        return nestedMatch;
                        }
                        return {};
                };
                const auto nodeIndex =
                        findMatchingNode(findMatchingNode, representationIndex);
                if (nodeIndex.isValid())
                        return nodeIndex;

                // A query on the representation itself has no child item.
                const auto representationQuery =
                        itemFromIndex(representationIndex)->makeQuery();
                if (representationQuery.queryValue == query.queryValue)
                        return representationIndex;
                return {};
        }

        return {};
}

NfLibraryTreeModel::Equipment
NfLibraryTreeModel::getEquipment(int64_t libraryId) const
{
        using NodeType = NfLibraryTreeItem::NodeType;
        using RepresentationType = NfLibraryTreeItem::RepresentationType;

        const auto row = libraryRow(libraryId);
        if (row < 0)
                return {};

        const auto* libraryItem = m_root->child(row);

        // Find the equipment repsentation node.
        const NfLibraryTreeItem *equipmentItem{};
        for (int row = 0; row < libraryItem->childCount(); row++) {
                const auto* item = libraryItem->child(row);
                if (item->type() != NodeType::Representation)
                        continue;

                const auto value = item->value();
                const auto* type = std::get_if<int>(&value);
                if (type && static_cast<RepresentationType>(*type)
                    == RepresentationType::Equipment) {
                        equipmentItem = item;
                        break;
                }
        }

        if (!equipmentItem)
                return {};

        // Load the children of category root item
        Equipment equipmentList;
        auto loadEquipment = [&equipmentList](const NfLibraryTreeItem* categoryItem) {
                for (int row = 0; row < categoryItem->childCount(); row++) {
                        const auto* item = categoryItem->child(row);
                        const auto itemValue = item->value();
                        if (const auto* equipment = std::get_if<NfEquipmentValue>(&itemValue)) {
                                switch (equipment->kind) {
                                case NfEquipmentValue::Kind::Camera:
                                        equipmentList.cameras.emplace_back(equipment->id,
                                                                           item->name());
                                        break;
                                case NfEquipmentValue::Kind::Lens:
                                        equipmentList.lenses.emplace_back(equipment->id,
                                                                          item->name());
                                        break;
                                }
                        }
                }
        };

        // Loop over the equipment category items
        // (two items: Cameras and Lense root nodes)
        // In the core we have types defined for these two root nodes,
        // in the UI they are just NodeType::Node
        for (int row = 0; row < equipmentItem->childCount(); row++) {
                const auto* categoryItem = equipmentItem->child(row);
                if (categoryItem)
                        loadEquipment(categoryItem);
        }

        return equipmentList;
}

std::vector<NfLibraryTreeModel::KeywordInfo>
NfLibraryTreeModel::getKeywords(int64_t libraryId) const
{
        using NodeType = NfLibraryTreeItem::NodeType;
        using RepresentationType = NfLibraryTreeItem::RepresentationType;

        const auto row = libraryRow(libraryId);
        if (row < 0)
                return {};

        const auto* libraryItem = m_root->child(row);
        const NfLibraryTreeItem* keywordsItem{};
        for (int childRow = 0; childRow < libraryItem->childCount(); ++childRow) {
                const auto* item = libraryItem->child(childRow);
                if (item->type() != NodeType::Representation)
                        continue;

                const auto value = item->value();
                const auto* type = std::get_if<int>(&value);
                if (type && static_cast<RepresentationType>(*type)
                    == RepresentationType::Keywords) {
                        keywordsItem = item;
                        break;
                }
        }

        if (!keywordsItem)
                return {};

        std::vector<KeywordInfo> result;
        const auto appendKeywords = [&result](const auto& self,
                                               const NfLibraryTreeItem* parent,
                                               const QString& parentPath) -> void {
                for (int childRow = 0; childRow < parent->childCount(); ++childRow) {
                        const auto* item = parent->child(childRow);
                        const auto path = parentPath.isEmpty()
                                ? item->name()
                                : parentPath + QStringLiteral(" / ") + item->name();
                        const auto value = item->value();
                        if (const auto* id = std::get_if<int64_t>(&value))
                                result.push_back({*id, path});
                        self(self, item, path);
                }
        };
        appendKeywords(appendKeywords, keywordsItem, {});
        return result;
}

std::optional<NfDateRange>
NfLibraryTreeModel::getDateTimeRange(int64_t libraryId) const
{
        const auto row = libraryRow(libraryId);
        if (row < 0)
                return std::nullopt;

        const auto range = m_timelineRanges.find(libraryId);
        if (range == m_timelineRanges.end())
                return std::nullopt;

        return range->second;
}

int NfLibraryTreeModel::libraryRow(int64_t libraryId) const
{
        const auto row = m_libraryRows.find(libraryId);
        return row != m_libraryRows.end() ? row->second : -1;
}

void NfLibraryTreeModel::updateTree()
{
        m_library->requestLibraryTree();
}

void NfLibraryTreeModel::onTreeUpdated(const NfLibraryTreeSnapshot& snapshot)
{
        beginResetModel();
        m_root = std::make_unique<NfLibraryTreeItem>(
                tr("Libraries"), NfLibraryTreeItem::NodeType::Root);
        m_libraryRows.clear();
        m_timelineRanges.clear();
        for (const auto& library : snapshot)
                addLibrarySnapshot(library);
        endResetModel();
        emit treeLoaded();
}

void NfLibraryTreeModel::onLibraryBranchUpdated(const NfLibrarySnapshot& snapshot)
{
        const auto row = libraryRow(snapshot.id);
        if (row >= 0)
                return;

        const auto insertRow = m_root->childCount();
        beginInsertRows(QModelIndex(), insertRow, insertRow);
        addLibrarySnapshot(snapshot);
        endInsertRows();
        emit treeLoaded();
}

NfLibraryTreeItem* NfLibraryTreeModel::itemFromIndex(const QModelIndex& index) const
{
        if (index.isValid())
                return static_cast<NfLibraryTreeItem*>(index.internalPointer());

        return m_root.get();
}

void NfLibraryTreeModel::addLibrarySnapshot(const NfLibrarySnapshot& library)
{
        using NodeType = NfLibraryTreeItem::NodeType;
        const auto row = m_root->childCount();
        auto name = QString::fromUtf8(library.name.c_str());
        auto nodeType = NodeType::Library;
        auto libraryItem = std::make_unique<NfLibraryTreeItem>(name,
                                                               nodeType,
                                                               m_root.get());
        libraryItem->setValue(library.id);
        if (library.timelineRange)
                m_timelineRanges[library.id] = *library.timelineRange;
        else
                m_timelineRanges.erase(library.id);
        m_libraryRows[library.id] = row;
        for (const auto& representation : library.representations) {
                auto repItem = std::make_unique<NfLibraryTreeItem>(
                        QString::fromUtf8(representation.name.c_str()),
                        NfLibraryTreeItem::NodeType::Representation,
                        libraryItem.get());
                repItem->setValue(static_cast<int>(representation.type));
                if (representation.photoCount)
                        repItem->setPhotoCount(*representation.photoCount);
                populateChildNodes(representation.children, repItem.get());
                libraryItem->appendChild(std::move(repItem));
        }
        m_root->appendChild(std::move(libraryItem));
}

void NfLibraryTreeModel::populateChildNodes(const std::vector<NfLibraryTreeNodeSnapshot>& children,
                                            NfLibraryTreeItem* parentItem)
{
        for (const auto& child : children) {
                auto nodeType = NfLibraryTreeItem::NodeType::Node;
                auto name = QString::fromStdString(child.name);
                auto node = std::make_unique<NfLibraryTreeItem>(name,
                                                                nodeType,
                                                                parentItem);
                node->setValue(child.value);
                if (child.photoCount)
                        node->setPhotoCount(*child.photoCount);
                if (!child.children.empty())
                        populateChildNodes(child.children, node.get());

                parentItem->appendChild(std::move(node));
        }
}

} // namespace NfDesktop
