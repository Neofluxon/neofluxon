/**
 * File name: NfMetadataAdapter.cpp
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

#include "NfMetadataAdapter.h"
#include "core/NfPhotoLoader.h"
#include "core/NfCache.h"
#include "core/NfPhotoId.h"
#include "core/NfThumbnail.h"
#include "core/NfLogger.h"
#include "core/NeofluxonCore.h"
#include "core/metadata/NfPhotoMetadataManager.h"
#include "core/NfImage.h"
#include "NfQPixmap.h"

#include <QTimer>

#include <utility>

using namespace NfCore;

namespace NfUi {

NfMetadataAdapter::NfMetadataAdapter(NeofluxonCore *core,
                                     QObject* parent)
        : QObject(parent)
        , m_metadataManager{core->metadataManager()}
{
        qRegisterMetaType<NfPhotoMetadataUpdate>();
        qRegisterMetaType<NfMetadataUpdateError>();
        auto timer = new QTimer(this);
        QObject::connect(timer,
                         &QTimer::timeout,
                         this,
                         &NfMetadataAdapter::onTimeout);
        timer->start(100);
}

NfMetadataAdapter::~NfMetadataAdapter()
{
        NF_LOG_DEBUG("called");
}

void NfMetadataAdapter::getMetadata(const NfPhoto &photo) const
{
        m_metadataManager->requestMetadataAsync(photo);
}

void NfMetadataAdapter::updateMetadata(const NfPhoto& photo,
                                       const NfPhotoMetadataUpdate& update,
                                       NfMetadataPersistence persistence)
{
        m_metadataManager->updateMetadataAsync(
                photo,
                update,
                persistence,
                [this, update](const NfPhotoId& photoId,
                       const NfPhotoMetadataUpdate&,
                       NfMetadataUpdateError error) {
                        emit metadataUpdated(photoId, update, error);
                });
}

void NfMetadataAdapter::onTimeout()
{
        processMetadata();
}

void NfMetadataAdapter::processMetadata()
{
        auto metadataList = m_metadataManager->takeMetadata();
        for (const auto &metadata: metadataList)
                emit metadataReady(metadata.first, metadata.second);
}

} // namespace NfUi
