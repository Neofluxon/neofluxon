/**
 * File name: NfKeywordHierarchyModel.cpp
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

#include "NfKeywordHierarchyModel.h"
#include "NfDesktopStyleResources.h"

#include "NfKeywordHierarchyAdapter.h"
#include "core/NfLogger.h"

#include <QIcon>
#include <QStandardItem>

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

namespace NfDesktop {

NfKeywordHierarchyModel::NfKeywordHierarchyModel(
        NfUi::NfKeywordHierarchyAdapter* adapter,
        QObject* parent)
        : QStandardItemModel{parent}
        , m_adapter{adapter}
{
        setHorizontalHeaderLabels({tr("Keyword")});
        reload();
}

bool NfKeywordHierarchyModel::reload()
{
        if (!m_adapter)
                return false;

        std::vector<NfCore::NfKeywordEntry> entries;
        if (!m_adapter->keywordEntries(entries))
                return false;

        std::unordered_set<int64_t> assigned;
        if (m_photoId != 0) {
                std::vector<int64_t> assignedIds;
                if (!m_adapter->assignedKeywordIds(m_photoId, assignedIds))
                        return false;
                assigned.insert(assignedIds.begin(), assignedIds.end());
        }

        beginResetModel();
        clear();
        setHorizontalHeaderLabels({tr("Keyword")});
        std::unordered_map<int64_t, QStandardItem*> items;
        for (const auto& entry : entries) {
                const auto name = QString::fromStdString(entry.name);
                auto* item = new QStandardItem;
                item->setData(QVariant::fromValue<qlonglong>(entry.id),
                              KeywordIdRole);
                item->setData(name, KeywordNameRole);
                item->setData(QVariant::fromValue<qlonglong>(entry.photoCount),
                              KeywordPhotoCountRole);
                const bool isAssigned = assigned.contains(entry.id);
                item->setData(isAssigned, KeywordAssignedRole);
                auto displayName = name + QStringLiteral(" (%1)")
                        .arg(entry.photoCount);
                if (isAssigned)
                        item->setIcon(QIcon{NfDesktop::icon("check.svg")});
                item->setText(displayName);

                QStandardItem* parentItem = invisibleRootItem();
                QString path = name;
                if (entry.parentId >= 0) {
                        const auto parent = items.find(entry.parentId);
                        if (parent == items.end()) {
                                NF_LOG_ERROR("keyword hierarchy has a missing parent "
                                             << entry.parentId);
                                delete item;
                                endResetModel();
                                return false;
                        }
                        parentItem = parent->second;
                        path = parentItem->data(KeywordPathRole).toString()
                                + QStringLiteral(" > ") + path;
                }
                item->setData(path, KeywordPathRole);

                parentItem->appendRow(item);
                items.emplace(entry.id, item);
        }
        endResetModel();
        return true;
}

void NfKeywordHierarchyModel::setPhotoId(quint64 photoId)
{
        if (m_photoId == photoId)
                return;
        m_photoId = photoId;
        if (!reload())
                NF_LOG_ERROR("could not load keyword assignments for the photo");
}

quint64 NfKeywordHierarchyModel::photoId() const
{
        return m_photoId;
}

int64_t NfKeywordHierarchyModel::addKeyword(std::string_view name,
                                            int64_t parentId)
{
        if (!m_adapter)
                return -1;
        const auto keywordId = m_adapter->addKeyword(name, parentId);
        if (keywordId > 0 && !reload())
                NF_LOG_ERROR("keyword was added but the hierarchy could not reload");
        return keywordId;
}

int64_t NfKeywordHierarchyModel::createKeyword(
        std::string_view name,
        int64_t parentId,
        bool assignToPhoto)
{
        if (!m_adapter)
                return -1;
        const auto keywordId = m_adapter->createKeyword(
                name, parentId, m_photoId, assignToPhoto);
        if (keywordId > 0 && !reload())
                NF_LOG_ERROR("keyword was created but the hierarchy could not reload");
        return keywordId;
}

bool NfKeywordHierarchyModel::assignKeyword(int64_t keywordId, bool assigned)
{
        if (!m_adapter || m_photoId == 0
            || !m_adapter->assignKeyword(m_photoId, keywordId, assigned))
                return false;
        return reload();
}

bool NfKeywordHierarchyModel::renameKeyword(int64_t keywordId,
                                             std::string_view name)
{
        if (!m_adapter || !m_adapter->renameKeyword(keywordId, name))
                return false;
        return reload();
}

bool NfKeywordHierarchyModel::moveKeyword(int64_t keywordId,
                                           int64_t parentId)
{
        if (!m_adapter || !m_adapter->moveKeyword(keywordId, parentId))
                return false;
        return reload();
}

bool NfKeywordHierarchyModel::removeKeyword(int64_t keywordId)
{
        if (!m_adapter || !m_adapter->removeKeyword(keywordId))
                return false;
        return reload();
}

QModelIndex NfKeywordHierarchyModel::indexForKeyword(
        int64_t keywordId) const
{
        return findKeyword({}, keywordId);
}

int64_t NfKeywordHierarchyModel::keywordId(const QModelIndex& index) const
{
        if (!index.isValid())
                return -1;
        return index.data(KeywordIdRole).toLongLong();
}

QString NfKeywordHierarchyModel::keywordPath(const QModelIndex& index) const
{
        return index.data(KeywordPathRole).toString();
}

QVector<QModelIndex> NfKeywordHierarchyModel::searchMatches(
        const QString& query) const
{
        QVector<QModelIndex> matches;
        collectMatches({}, query.trimmed(), matches);
        return matches;
}

QVector<QModelIndex> NfKeywordHierarchyModel::recentKeywords() const
{
        QVector<QModelIndex> recent;
        if (!m_adapter)
                return recent;
        for (const auto keywordId : m_adapter->recentKeywordIds()) {
                const auto index = indexForKeyword(keywordId);
                if (index.isValid())
                        recent.push_back(index);
        }
        return recent;
}

bool NfKeywordHierarchyModel::importHierarchy(
        const std::filesystem::path& inputFile,
        NfCore::NfKeywordFormat format)
{
        if (!m_adapter || !m_adapter->importHierarchy(inputFile, format))
                return false;
        return reload();
}

bool NfKeywordHierarchyModel::exportHierarchy(
        const std::filesystem::path& outputFile,
        NfCore::NfKeywordFormat format) const
{
        return m_adapter && m_adapter->exportHierarchy(outputFile, format);
}

QModelIndex NfKeywordHierarchyModel::findKeyword(
        const QModelIndex& parent,
        int64_t keywordId) const
{
        for (int row = 0; row < rowCount(parent); ++row) {
                const auto index = this->index(row, 0, parent);
                if (this->keywordId(index) == keywordId)
                        return index;
                if (const auto child = findKeyword(index, keywordId);
                    child.isValid())
                        return child;
        }
        return {};
}

void NfKeywordHierarchyModel::collectMatches(
        const QModelIndex& parent,
        const QString& query,
        QVector<QModelIndex>& matches) const
{
        for (int row = 0; row < rowCount(parent); ++row) {
                const auto index = this->index(row, 0, parent);
                const auto name = index.data(KeywordNameRole).toString();
                const auto path = keywordPath(index);
                if (!query.isEmpty()
                    && (name.contains(query, Qt::CaseInsensitive)
                        || path.contains(query, Qt::CaseInsensitive)))
                        matches.push_back(index);
                collectMatches(index, query, matches);
        }
}

} // namespace NfDesktop
