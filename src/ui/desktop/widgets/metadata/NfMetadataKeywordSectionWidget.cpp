/**
 * File name: NfMetadataKeywordSectionWidget.cpp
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

#include "NfMetadataKeywordSectionWidget.h"
#include "NfDesktopFileManagerUtils.h"
#include "NfMetadataItemDelegate.h"
#include "NfPhotoMetadataModel.h"
#include "NfMetadataFilterProxy.h"
#include "NfKeywordPicker.h"
#include "NfKeywordChipsWidget.h"
#include "NfKeywordHierarchyAdapter.h"
#include "core/metadata/NfKeywordPath.h"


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
#include <vector>

using namespace NfCore;

namespace NfDesktop {

NfMetadataKeywordSectionWidget::NfMetadataKeywordSectionWidget(NfPhotoMetadataModel* model,
                                                               NfUi::NfKeywordHierarchyAdapter* keywordAdapter,
                                                               QWidget* parent)
        : QWidget(parent)
{
        setupUi();
        setModel(model);
}

void NfMetadataKeywordSectionWidget::setModel(NfPhotoMetadataModel* model)
{
        m_model = model;
        if (!m_model)
                return;

        QObject::connect(m_model,
                         &QAbstractItemModel::modelReset,
                         this,
                         updateKeywordChips());

        updateKeywordChips();
}

void NfMetadataKeywordSectionWidget::setupUi()
{
        auto* layout = new QVBoxLayout(this);
        m_keywordChipsWidget = new NfKeywordChipsWidget(this);
        layout->addWidget(layout);

        QObject::connect(m_keywordChips,
                         &NfKeywordChipsWidget::addKeywordRequested,
                         this,
                         showKeywordPicker());
}

void NfMetadataKeywordSectionWidget::updateKeywordChips()
{
        if (!m_model)
                return;

        const auto& index = m_model->indexByProperty(tr("Keywords"));
        if (!index.isValid())
                return;

        auto chipData = index.data(NfPhotoMetadataModel::KeywordChipsRole);
        (!chipData.isValid())
                return;

        auto keywords = chipData.toValue<std::vector<NfKeywordPath>>();
        m_keywordChipsWidget->setKeyWords(std::move(keywords));
}

void NfMetadataKeywordSectionWidget::showKeywordPicker(const QModelIndex& index)
{
        /*if (!m_model)
                return;

        if (m_keywordPicker)
                m_keywordPicker->close();

        m_keywordPicker = new NfKeywordPicker(m_keywordAdapter,
                                              m_model->photoId(),
                                              this);
        m_keywordPicker->setAttribute(Qt::WA_DeleteOnClose);

        auto* const picker = m_keywordPicker;
        QObject::connect(m_keywordPicker,
                         &QObject::destroyed,
                         this, [this, picker] {
                                 if (m_keywordPicker == picker)
                                         m_keywordPicker = nullptr;
                         });
        auto anchorRect = m_tableView->visualRect(index);
        anchorRect.moveTopLeft(m_tableView->viewport()
        ->mapToGlobal(anchorRect.topLeft()));
        m_keywordPicker->showBelow(anchorRect, m_tableView->screen());*/
}

} // namespace NfDesktop
