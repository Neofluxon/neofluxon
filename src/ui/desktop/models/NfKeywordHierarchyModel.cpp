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

#include "NfKeywordHierarchyAdapter.h"
#include "core/NfLogger.h"

#include <QStandardItem>

#include <unordered_map>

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

        clear();
        setHorizontalHeaderLabels({tr("Keyword")});
        std::unordered_map<int64_t, QStandardItem*> items;
        for (const auto& entry : entries) {
                auto* item = new QStandardItem(
                        QString::fromStdString(entry.name));
                item->setData(QVariant::fromValue<qlonglong>(entry.id),
                              KeywordIdRole);

                QStandardItem* parentItem = invisibleRootItem();
                if (entry.parentId >= 0) {
                        const auto parent = items.find(entry.parentId);
                        if (parent == items.end()) {
                                NF_LOG_ERROR("keyword hierarchy has a missing parent "
                                             << entry.parentId);
                                delete item;
                                return false;
                        }
                        parentItem = parent->second;
                }

                parentItem->appendRow(item);
                items.emplace(entry.id, item);
        }
        return true;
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

} // namespace NfDesktop
