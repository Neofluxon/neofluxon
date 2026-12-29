/**
 * File name: NfImageMetadataPanel.h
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

#ifndef NF_IMAGE_METADATA_PANEL_H
#define NF_IMAGE_METADATA_PANEL_H

#include "core/NfPhoto.h"

#include <QWidget>
#include <QPixmap>

class QResizeEvent;
class QLabel;

namespace NfDesktop {

class NfDesktopContext;
class NfScrollStack;
class NfCollapsibleSection;
class NfPhotoMetadataModel;

class NfImageMetadataPanel : public QWidget {
        Q_OBJECT

public:
        explicit NfImageMetadataPanel(const NfDesktopContext &ctx,
                                      QWidget* parent = nullptr);

private:
        void setupUi();
        void createKeywordSection();
        void setThumbnail(const NfCore::NfPhoto& photo);
        void renderThumbnail();
        void resizeEvent(QResizeEvent* event) override;

        const NfDesktopContext& m_context;
        NfPhotoMetadataModel* m_model;
        NfScrollStack* m_scrollStack{nullptr};
        QLabel* m_thumbnail{nullptr};
        QPixmap m_thumbnailPixmap;
        NfCore::NfPhoto m_photo;
        NfCollapsibleSection* m_imageSection{nullptr};
        NfCollapsibleSection* m_histogramSection{nullptr};
        NfCollapsibleSection* m_captureSection{nullptr};
        NfCollapsibleSection* m_technicalSection{nullptr};
};

} // NfDesktop

#endif // NF_IMAGE_METADATA_PANEL_H
