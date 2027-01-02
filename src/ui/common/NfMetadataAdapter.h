/**
 * File name: NfMetadataAdapter.h
 * Project: Neofluxon (a photography workflow software)
 *
 * Copyright (C) 2026 Iurie Nistor
 *
 * This file is part of Neofluxon.
 *
 * Neofluxon is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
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

#ifndef NF_METADATA_ADAPTER_H
#define NF_METADATA_ADAPTER_H

#include "core/NfPhotoId.h"
#include "core/NfPhoto.h"
#include "core/metadata/NfPhotoMetadata.h"

#include <QObject>
#include <QMetaType>

#include <cstdint>
#include <vector>

namespace NfCore {
class NeofluxonCore;
class NfPhotoMetadataManager;
}

namespace NfUi {

class NfMetadataAdapter : public QObject
{
        Q_OBJECT

public:
        explicit NfMetadataAdapter(NfCore::NeofluxonCore *core,
                                  QObject* parent = nullptr);
        ~NfMetadataAdapter();
        void getMetadata(const NfCore::NfPhoto &photo) const;
        void updateMetadata(const NfCore::NfPhoto& photo,
                            const NfCore::NfPhotoMetadataUpdate& update,
                            NfCore::NfMetadataPersistence persistence =
                                    NfCore::NfMetadataPersistence::SidecarAndDatabase);

signals:
        void metadataReady(const NfCore::NfPhotoId &photoId,
                           const NfCore::NfPhotoMetadata &metadata);
        void metadataUpdated(const NfCore::NfPhotoId& photoId,
                             const NfCore::NfPhotoMetadataUpdate& update,
                             NfCore::NfMetadataUpdateError error);

private slots:
        void onTimeout();

private:
        void processMetadata();

        NfCore::NfPhotoMetadataManager *m_metadataManager;
};

} // namespace NfUi

Q_DECLARE_METATYPE(NfCore::NfMetadataUpdateError)
Q_DECLARE_METATYPE(NfCore::NfPhotoMetadataUpdate)

#endif // NF_METADATA_ADAPTER_H
