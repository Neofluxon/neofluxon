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
#include "NfKeywordHierarchyAdapter.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QTableView>
#include <QHeaderView>
#include <QDesktopServices>
#include <QFileInfo>
#include <QUrl>
#include <QDebug>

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
                                 m_tableView->updateGeometry();
                         });
        m_tableView->resizeRowsToContents();
        m_tableView->updateGeometry();

        auto *header = m_tableView->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        header->setSectionResizeMode(1, QHeaderView::Stretch);
        m_tableView->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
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
        QObject::connect(m_tableView,
                         &QTableView::clicked,
                         this,
                         [this](const QModelIndex& index) {
                                 if (!index.isValid()
                                     || index.column() != 1
                                     || m_tableView->model()
                                                        ->index(index.row(), 0)
                                                        .data()
                                                        .toString()
                                                != tr("Keywords"))
                                         return;
                                 showKeywordPicker(index);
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
