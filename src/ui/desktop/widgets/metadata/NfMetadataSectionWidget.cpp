/**
 * File name: NfMetadataSectionWidget.cpp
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

#include "NfMetadataSectionWidget.h"
#include "NfDesktopFileManagerUtils.h"
#include "NfMetadataItemDelegate.h"
#include "NfPhotoMetadataModel.h"
#include "NfMetadataFilterProxy.h"
#include "NfKeywordPicker.h"
#include "NfKeywordChipsWidget.h"
#include "NfKeywordHierarchyAdapter.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QTableView>
#include <QHeaderView>
#include <QToolButton>
#include <QDesktopServices>
#include <QFileInfo>
#include <QUrl>
#include <QDebug>
#include <QTimer>
#include <QStringList>

#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace NfDesktop {

NfMetadataSectionWidget::NfMetadataSectionWidget(NfPhotoMetadataModel* model,
                                                 const QSet<QString>& allowedKeys,
                                                 NfUi::NfKeywordHierarchyAdapter* keywordAdapter,
                                                 QWidget* parent)
        : QWidget(parent)
        , m_keywordAdapter{keywordAdapter}
        , m_allowedKeys{allowedKeys}
{
        setupUi();
        setModel(model);
}

void NfMetadataSectionWidget::setModel(NfPhotoMetadataModel* model)
{
        m_model = model;
        if (!m_model) {
                m_tableView->setModel(nullptr);
                m_keywordChips = nullptr;
                return;
        }

        auto* proxy = new NfMetadataFilterProxy(m_allowedKeys, this);
        proxy->setSourceModel(m_model);
        m_tableView->setModel(proxy);
        QObject::connect(proxy,
                         &QAbstractItemModel::modelReset,
                         this,
                         [this] {
                                 m_tableView->resizeRowsToContents();
                                 refreshKeywordChips();
                                 m_tableView->updateGeometry();
                         },
                         Qt::QueuedConnection);
        m_tableView->resizeRowsToContents();
        m_tableView->updateGeometry();

        auto *header = m_tableView->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        header->setSectionResizeMode(1, QHeaderView::Stretch);
        m_tableView->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        refreshKeywordChips();
}

void NfMetadataSectionWidget::setupUi()
{
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);

        m_keyColorProbe = new QLabel(this);
        m_keyColorProbe->setObjectName(QStringLiteral("metadataKeyColorProbe"));
        m_keyColorProbe->hide();

        m_valueColorProbe = new QLabel(this);
        m_valueColorProbe->setObjectName(QStringLiteral("metadataValueColorProbe"));
        m_valueColorProbe->hide();

        m_tableView = new QTableView(this);
        m_tableView->horizontalHeader()->setVisible(false);
        m_tableView->verticalHeader()->setVisible(false);
        m_tableView->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
        m_tableView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
        m_tableView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_tableView->setWordWrap(true);
        m_tableView->setTextElideMode(Qt::ElideNone);
        m_tableView->setShowGrid(false);
        m_tableView->setSelectionMode(QAbstractItemView::NoSelection);
        m_tableView->setEditTriggers(QAbstractItemView::DoubleClicked
                                     | QAbstractItemView::EditKeyPressed);
        m_tableView->setItemDelegate(new NfMetadataItemDelegate(this, m_tableView));
        QObject::connect(m_tableView->horizontalHeader(),
                         &QHeaderView::sectionResized,
                         this,
                         [this](int logicalIndex, int, int) {
                                 if (logicalIndex == 1)
                                         resizeKeywordRow();
                         });
        QObject::connect(m_tableView,
                         &QTableView::doubleClicked,
                         this,
                         [this](const QModelIndex& index) {
                                 if (!index.isValid()
                                     || index.column() != 1
                                     || m_tableView->model()->index(index.row(), 0)
                                                        .data().toString() != tr("Path"))
                                         return;

                                 const auto path = index.data().toString();
                                 if (path.isEmpty())
                                         return;

                                 const auto filePath = QFileInfo(path).absoluteFilePath();
                                 if (NfDesktopFileManagerUtils::revealFile(filePath))
                                         return;

                                 const auto folder = QFileInfo(filePath).absolutePath();
                                 if (!QDesktopServices::openUrl(QUrl::fromLocalFile(folder)))
                                         qWarning() << "Could not reveal file:" << filePath;
                         });

        layout->addWidget(m_tableView);
}

QModelIndex NfMetadataSectionWidget::keywordValueIndex() const
{
        const auto* model = m_tableView->model();
        if (!model)
                return {};

        for (int row = 0; row < model->rowCount(); ++row) {
                if (model->index(row, 0).data().toString() == tr("Keywords"))
                        return model->index(row, 1);
        }
        return {};
}

void NfMetadataSectionWidget::refreshKeywordChips()
{
        const auto index = keywordValueIndex();
        if (!index.isValid() || !m_keywordAdapter || !m_model)
                return;

        std::vector<std::int64_t> assignedIds;
        std::vector<NfCore::NfKeywordEntry> entries;
        if (!m_keywordAdapter->assignedKeywordIds(m_model->photoId(), assignedIds)
            || !m_keywordAdapter->keywordEntries(entries)) {
                qWarning() << "Could not load assigned keywords for the photo.";
                return;
        }

        std::unordered_set<std::int64_t> assigned(
                assignedIds.begin(), assignedIds.end());
        std::unordered_map<std::int64_t, const NfCore::NfKeywordEntry*> byId;
        byId.reserve(entries.size());
        for (const auto& entry : entries)
                byId.emplace(entry.id, &entry);

        std::vector<NfKeywordChip> chips;
        for (const auto& entry : entries) {
                if (!assigned.contains(entry.id))
                        continue;

                QStringList pathParts;
                std::unordered_set<std::int64_t> visited;
                auto current = &entry;
                while (current && visited.insert(current->id).second) {
                        pathParts.prepend(QString::fromStdString(current->name));
                        if (current->parentId < 0)
                                break;
                        const auto parent = byId.find(current->parentId);
                        if (parent == byId.end()) {
                                qWarning() << "Keyword hierarchy is missing parent"
                                           << current->parentId;
                                break;
                        }
                        current = parent->second;
                }

                chips.push_back({entry.id,
                                 pathParts.join(QStringLiteral(" > "))});
        }

        if (!m_keywordChips) {
                m_keywordChips = new NfKeywordChipsWidget;
                connect(m_keywordChips,
                        &NfKeywordChipsWidget::addKeywordRequested,
                        this,
                        [this] {
                                const auto valueIndex = keywordValueIndex();
                                if (valueIndex.isValid())
                                        showKeywordPicker(valueIndex);
                        });
                connect(m_keywordChips,
                        &NfKeywordChipsWidget::removeKeywordRequested,
                        this,
                        [this](qint64 keywordId) {
                                QTimer::singleShot(0, this, [this, keywordId] {
                                        if (!m_keywordAdapter || !m_model
                                            || !m_keywordAdapter->assignKeyword(
                                                    m_model->photoId(),
                                                    keywordId,
                                                    false)) {
                                                qWarning() << "Could not remove keyword"
                                                           << keywordId
                                                           << "from the photo.";
                                                return;
                                        }
                                        refreshKeywordChips();
                                });
                        });
        }

        m_keywordChips->setKeywords(chips);
        if (m_tableView->indexWidget(index) != m_keywordChips.data())
                m_tableView->setIndexWidget(index, m_keywordChips);
        resizeKeywordRow();
}

void NfMetadataSectionWidget::resizeKeywordRow()
{
        if (!m_keywordChips)
                return;
        const auto index = keywordValueIndex();
        if (!index.isValid())
                return;

        const int contentWidth = std::max(0, m_tableView->columnWidth(1) - 6);
        const int height = m_keywordChips->heightForWidth(contentWidth);
        m_tableView->verticalHeader()->setSectionResizeMode(
                index.row(), QHeaderView::Fixed);
        m_tableView->setRowHeight(index.row(),
                                  std::max(height + 4,
                                           m_tableView->verticalHeader()
                                                   ->minimumSectionSize()));
}

void NfMetadataSectionWidget::showKeywordPicker(const QModelIndex& index)
{
        if (!m_keywordAdapter || !m_model || m_model->photoId() == 0)
                return;
        if (m_keywordPicker)
                m_keywordPicker->close();
        m_keywordPicker = new NfKeywordPicker(
                m_keywordAdapter, m_model->photoId(), this);
        m_keywordPicker->setAttribute(Qt::WA_DeleteOnClose);
        auto* const picker = m_keywordPicker;
        connect(m_keywordPicker, &NfKeywordPicker::keywordAssigned,
                this, [this](const QString&, bool) {
                        QTimer::singleShot(0, this, [this] {
                                refreshKeywordChips();
                        });
                });
        connect(m_keywordPicker, &QObject::destroyed,
                this, [this, picker] {
                        if (m_keywordPicker == picker)
                                m_keywordPicker = nullptr;
                });
        auto anchorRect = m_tableView->visualRect(index);
        anchorRect.moveTopLeft(
                m_tableView->viewport()->mapToGlobal(anchorRect.topLeft()));
        m_keywordPicker->showBelow(anchorRect, m_tableView->screen());
}

} // namespace NfDesktop
