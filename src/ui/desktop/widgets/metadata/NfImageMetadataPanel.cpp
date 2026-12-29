/**
 * File name: NfImageMetadataPanel.cpp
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

#include "NfImageMetadataPanel.h"
#include "NfDesktopContext.h"
#include "NfScrollStack.h"
#include "NfCollapsibleSection.h"
#include "NfPhotoMetadataModel.h"
#include "NfMetadataSectionWidget.h"
#include "NfMetadataKeywordSectionWidget.h"
#include "NfUiState.h"
#include "NfUiBrowserState.h"
#include "NfUiFolderModeState.h"
#include "NfUiLibraryModeState.h"
#include "NfUiProjectModeState.h"
#include "NfPhotoProvider.h"

#include <QLabel>
#include <QResizeEvent>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using namespace NfUi;

namespace NfDesktop {

NfImageMetadataPanel::NfImageMetadataPanel(const NfDesktopContext &ctx,
                                           QWidget* parent)
        : QWidget(parent)
        , m_context{ctx}
        , m_model{new NfPhotoMetadataModel(m_context.uiContext, this)}
        , m_scrollStack{new NfScrollStack(this)}
{
        setObjectName(QStringLiteral("NfImageMetadataPanel"));
        setAttribute(Qt::WA_StyledBackground);
        setupUi();
}

void NfImageMetadataPanel::setupUi()
{
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        layout->addWidget(m_scrollStack);
        m_thumbnail = new QLabel;
        m_thumbnail->setObjectName(QStringLiteral("MetadataThumbnail"));
        m_thumbnail->setAlignment(Qt::AlignCenter);
        m_thumbnail->setMinimumHeight(120);
        m_thumbnail->setMaximumHeight(220);
        m_thumbnail->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_scrollStack->addWidget(m_thumbnail);

        auto* const uiState = m_context.uiState();
        const auto connectBrowser = [this, uiState](NfUiBrowserState* browser) {
                QObject::connect(browser,
                                 &NfUiBrowserState::currentPhotoChanged,
                                 this,
                                 [this, uiState, browser](const NfCore::NfPhoto& photo) {
                                         if (uiState->browserState() == browser)
                                                 setThumbnail(photo);
                                 });
        };
        connectBrowser(uiState->folderModeState()->browser());
        connectBrowser(uiState->libraryModeState()->browser());
        connectBrowser(uiState->projectModeState()->browser());
        QObject::connect(uiState,
                         &NfUiState::modeChanged,
                         this,
                         [this, uiState] {
                                 if (auto* browser = uiState->browserState())
                                         setThumbnail(browser->currentPhoto());
                                 else
                                         setThumbnail({});
                         });
        QObject::connect(m_context.uiContext->photoProvider,
                         &NfPhotoProvider::thumbnailsLoaded,
                         this,
                         [this](const std::vector<NfCore::NfPhotoId>& photoIds) {
                                 if (std::ranges::find(photoIds, m_photo.id())
                                     != photoIds.end())
                                         setThumbnail(m_photo);
                         });
        if (auto* browser = uiState->browserState())
                setThumbnail(browser->currentPhoto());

        const auto addSection = [this](const QString& key,
                                       const QString& title,
                                       const QSet<QString>& allowedKeys) {
                auto* section = new NfCollapsibleSection(title);
                section->setObjectName(QStringLiteral("MetadataSection"));
                section->setExpanded(m_context.uiState()->metadataSectionExpanded(key));
                QObject::connect(section,
                                 &NfCollapsibleSection::expandedChanged,
                                 m_context.uiState(),
                                 [state = m_context.uiState(), key](bool expanded) {
                                         state->setMetadataSectionExpanded(key, expanded);
                                 });
                section->setContent(new NfMetadataSectionWidget(m_model, allowedKeys));
                m_scrollStack->addWidget(section);
        };

        addSection(QStringLiteral("image"), tr("Image"),
                   {tr("Name"), tr("Path"), tr("Size"), tr("Format"), tr("Dimensions")});
        addSection(QStringLiteral("capture"), tr("Capture"),
                   {tr("Date taken"), tr("Camera maker"), tr("Camera model"), tr("Lens"),
                    tr("Aspect ratio"), tr("ISO"), tr("Aperture"), tr("Shutter speed"),
                    tr("Focal length")});
        addSection(QStringLiteral("location"), tr("Location"),
                   {tr("Latitude"), tr("Longitude"), tr("Altitude"), tr("GPS Timestamp"),
                    tr("Positioning Method")});
        addSection(QStringLiteral("organization"), tr("Organization"),
                   {tr("Rating"), tr("Favorite"), tr("Collections"), tr("Project")});
        addSection(QStringLiteral("iptc"),
                   tr("IPTC Metadata"),
                   {tr("Title"), tr("Caption"), tr("Creator"), tr("Copyright")});
        createKeywordSection();
        addSection(QStringLiteral("technical"), tr("Technical"),
                   {tr("Bit depth"), tr("Color space"), tr("Compression"), tr("Orientation"),
                    tr("EXIF"), tr("IPTC"), tr("XMP"), tr("Software"),
                    tr("Modification Date")});

        m_scrollStack->addStretch();
}

void NfImageMetadataPanel::createKeywordSection()
{
        auto* section = new NfCollapsibleSection(tr("Keywords"));
        section->setObjectName(QStringLiteral("MetadataSection"));
        section->setExpanded(m_context.uiState()->metadataSectionExpanded("keywords"));
        auto* adapter = m_context.uiContext->keywordHierarchyAdapter;
        section->setContent(new NfMetadataKeywordSectionWidget(m_model, adapter));
        m_scrollStack->addWidget(section);

        QObject::connect(section,
                         &NfCollapsibleSection::expandedChanged,
                         m_context.uiState(),
                         [state = m_context.uiState()](bool expanded) {
                                 state->setMetadataSectionExpanded("keywords", expanded);
                         });
}

void NfImageMetadataPanel::setThumbnail(const NfCore::NfPhoto& photo)
{
        m_photo = photo;
        if (!m_photo.isValid()) {
                m_thumbnailPixmap = {};
                m_thumbnail->clear();
                return;
        }

        m_thumbnailPixmap =
                m_context.uiContext->photoProvider->getThumbnail(m_photo);
        renderThumbnail();
}

void NfImageMetadataPanel::renderThumbnail()
{
        if (m_thumbnailPixmap.isNull()) {
                m_thumbnail->clear();
                return;
        }

        const auto targetSize = m_thumbnail->contentsRect().size();
        if (targetSize.isEmpty())
                return;

        m_thumbnail->setPixmap(m_thumbnailPixmap.scaled(
                targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void NfImageMetadataPanel::resizeEvent(QResizeEvent* event)
{
        QWidget::resizeEvent(event);
        renderThumbnail();
}

} // NfDesktop
