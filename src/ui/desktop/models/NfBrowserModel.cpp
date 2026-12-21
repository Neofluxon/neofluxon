/**
 * File name: NfBrowserModel.cpp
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

#include "NfBrowserModel.h"
#include "NfContext.h"
#include "NfUiState.h"
#include "NfUiProjectModeState.h"
#include "NfUiFolderModeState.h"
#include "NfUiLibraryModeState.h"
#include "NfPhotoProvider.h"
#include "NfLibraryAdapter.h"
#include "NfProjectsAdapter.h"
#include "core/NfLogger.h"
#include "core/metadata/NfPhotoMetadata.h"
#include "NfMetadataProvider.h"

#include <ranges>

using namespace NfUi;

namespace NfDesktop {

NfBrowserModel::NfBrowserModel(NfContext *ctx, QObject* parent)
        : QAbstractListModel(parent)
        , m_context{ctx}
        , m_photoProvider{m_context->photoProvider}
        , m_previewRange{10}
{
        QObject::connect(m_photoProvider,
                         &NfPhotoProvider::photosLoaded,
                         this,
                         &NfBrowserModel::onPhotosLoaded);
        QObject::connect(m_photoProvider,
                         &NfPhotoProvider::thumbnailsLoaded,
                         this,
                         &NfBrowserModel::onThumbnailsLoaded);
        QObject::connect(m_photoProvider,
                         &NfPhotoProvider::previewsLoaded,
                         this,
                         &NfBrowserModel::onPreviewsLoaded);
        if (m_context->metadataProvider) {
                QObject::connect(m_context->metadataProvider,
                                 &NfMetadataProvider::metadataUpdateFinished,
                                 this,
                                 &NfBrowserModel::onMetadataUpdateFinished);
        }
 }

void NfBrowserModel::setSource(NfPhotoSource source)
{
        beginResetModel();
        m_visibleIndexes.clear();
        m_allPhotos.clear();
        m_itemsMap.clear();
        endResetModel();

        m_photoProvider->setSource(std::move(source));
}

void NfBrowserModel::setFormatFilter(const std::set<NfPhoto::PhotoFormat>& formats)
{
        if (m_formatFilter == formats)
                return;

        m_formatFilter = formats;
        beginResetModel();
        rebuildVisiblePhotos();
        if (!m_sortFields.empty())
                sortPhotos();
        endResetModel();

        rebuildIndexMap();

        emit photoIndexesUpdated();
}

void NfBrowserModel::setRatingFilter(const std::set<int>& ratings)
{
        if (m_ratingFilter == ratings)
                return;

        m_ratingFilter = ratings;
        beginResetModel();
        rebuildVisiblePhotos();
        if (!m_sortFields.empty())
                sortPhotos();
        endResetModel();
        rebuildIndexMap();
        emit photoIndexesUpdated();
}

void NfBrowserModel::setPickStatusFilter(const std::set<int>& pickStatuses)
{
        if (m_pickStatusFilter == pickStatuses)
                return;

        m_pickStatusFilter = pickStatuses;
        beginResetModel();
        rebuildVisiblePhotos();
        if (!m_sortFields.empty())
                sortPhotos();
        endResetModel();
        rebuildIndexMap();
        emit photoIndexesUpdated();
}

void NfBrowserModel::setFavoriteFilter(bool favoritesOnly)
{
        if (m_favoriteFilter == favoritesOnly)
                return;

        m_favoriteFilter = favoritesOnly;
        beginResetModel();
        rebuildVisiblePhotos();
        if (!m_sortFields.empty())
                sortPhotos();
        endResetModel();
        rebuildIndexMap();
        emit photoIndexesUpdated();
}

void NfBrowserModel::setSortFields(const NfUiBrowserState::SortFields &fields)
{
        if (m_sortFields == fields)
                return;

        m_sortFields = fields;

        if (!m_sortFields.empty()) {
                emit layoutAboutToBeChanged();
                sortPhotos();
                rebuildIndexMap();
                emit layoutChanged();
        }
}

void NfBrowserModel::setSortOrder(const NfUiBrowserState::SortOrder sortOrder)
{
        if (m_sortOrder == sortOrder)
                return;

        m_sortOrder = sortOrder;
        if (!m_sortFields.empty()) {
                emit layoutAboutToBeChanged();
                sortPhotos();
                rebuildIndexMap();
                emit layoutChanged();
        }
}

NfPhotoSource NfBrowserModel::getSource() const
{
        return m_photoProvider->getSource();
}

bool NfBrowserModel::updateFavorite(const NfPhotoId& photoId, bool favorite)
{
        const auto photoIndex = indexForPhotoId(photoId);
        if (!photoIndex.isValid())
                return false;

        const auto positionIndex = m_visibleIndexes[photoIndex.row()];

        if (!m_context->uiState) {
                NF_LOG_ERROR("cannot set favorite without UI state and library adapter");
                return false;
        }
        if (!m_context->metadataProvider) {
                NF_LOG_ERROR("cannot update photo sidecar without metadata provider");
                return false;
        }

        switch(m_context->uiState->mode()) {
        case NfUiMode::Project:
                {
                        const auto state = m_context->uiState->projectModeState();
                        const auto projectId = state->projectId();
                        auto* projectsAdapter = m_context->projectsAdapter;
                        if (!projectsAdapter->setImageFavorite(projectId,
                                                               photoId,
                                                               favorite)) {
                                return false;
                        }
                        break;
                }
        case NfUiMode::Library:
                {
                        const auto state = m_context->uiState->libraryModeState();
                        const auto libraryId = state->currentLibrary();
                        auto library = m_context->library;
                        if (!library->setImageFavorite(libraryId,
                                                       photoId,
                                                       favorite)) {
                                return false;
                        }
                        break;
                }
        case NfUiMode::Folders:
                break;
        default:
                return false;
        }

        NfPhotoMetadata metadata;
        metadata.favorite = favorite;
        if (!updatePhotoSidecar(m_allPhotos[positionIndex], metadata))
                return false;

        if (m_context->uiState->mode() == NfUiMode::Folders)
                return true;

        m_allPhotos[positionIndex].setFavorite(favorite);
        refreshPhotoIndex(photoIndex, m_favoriteFilter);

        return true;
}

bool NfBrowserModel::updateRating(const NfPhotoId& photoId, int rating)
{
        const auto photoIndex = indexForPhotoId(photoId);
        if (!photoIndex.isValid())
                return false;

        if (!m_context->uiState) {
                NF_LOG_ERROR("cannot set rating without UI state and library adapter");
                return false;
        }
        if (!m_context->metadataProvider) {
                NF_LOG_ERROR("cannot update photo sidecar without metadata provider");
                return false;
        }

        const auto positionIndex = m_visibleIndexes[photoIndex.row()];
        if (m_context->uiState->mode() != NfUiMode::Folders
            && !m_context->library) {
                NF_LOG_ERROR("cannot set rating without library adapter");
                return false;
        }

        switch(m_context->uiState->mode()) {
        case NfUiMode::Project:
                {
                        const auto state = m_context->uiState->projectModeState();
                        const auto projectId = state->projectId();
                        auto* projectsAdapter = m_context->projectsAdapter;
                        if (!projectsAdapter->setImageRating(projectId,
                                                             photoId,
                                                             rating)) {
                                return false;
                        }
                        break;
                }
        case NfUiMode::Library:
                {
                        const auto state = m_context->uiState->libraryModeState();
                        const auto libraryId = state->currentLibrary();
                        auto library = m_context->library;
                        if (!library->setImageRating(libraryId,
                                                     photoId,
                                                     rating)) {
                                return false;
                        }
                        break;
                }
        case NfUiMode::Folders:
                break;
        default:
                return false;
        }

        NfPhotoMetadata metadata;
        metadata.rating = std::clamp(rating, 0, 5);
        if (!updatePhotoSidecar(m_allPhotos[positionIndex], metadata))
                return false;

        if (m_context->uiState->mode() == NfUiMode::Folders)
                return true;

        m_allPhotos[positionIndex].setRating(rating);
        refreshPhotoIndex(photoIndex, !m_ratingFilter.empty());

        return true;
}

bool NfBrowserModel::updatePickStatus(const NfPhotoId& photoId, int pickStatus)
{
        const auto photoIndex = indexForPhotoId(photoId);
        if (!photoIndex.isValid())
                return false;

        if (!m_context->uiState) {
                NF_LOG_ERROR("cannot set pick status without UI state and projects adapter");
                return false;
        }
        if (!m_context->metadataProvider) {
                NF_LOG_ERROR("cannot update photo sidecar without metadata provider");
                return false;
        }

        const auto positionIndex = m_visibleIndexes[photoIndex.row()];
        const auto mode = m_context->uiState->mode();
        if (mode == NfUiMode::Project) {
                if (!m_context->projectsAdapter) {
                        NF_LOG_ERROR("cannot set pick status without projects adapter");
                        return false;
                }

                const auto state = m_context->uiState->projectModeState();
                if (!m_context->projectsAdapter->setImagePickStatus(state->projectId(),
                                                                    photoId,
                                                                    pickStatus))
                        return false;
        } else if (mode != NfUiMode::Folders && mode != NfUiMode::Library) {
                return false;
        }

        NfPhotoMetadata metadata;
        metadata.pickStatus = std::clamp(pickStatus, -1, 1);
        if (!updatePhotoSidecar(m_allPhotos[positionIndex], metadata))
                return false;

        if (mode == NfUiMode::Folders || mode == NfUiMode::Library)
                return true;

        m_allPhotos[positionIndex].setPickStatus(pickStatus);
        refreshPhotoIndex(photoIndex, !m_pickStatusFilter.empty());

        return true;
}

bool NfBrowserModel::updatePhotoSidecar(
        const NfPhoto& photo,
        const NfPhotoMetadata& metadata) const
{
        if (!m_context->metadataProvider) {
                NF_LOG_ERROR("cannot update photo sidecar without metadata provider");
                return false;
        }

        m_context->metadataProvider->updateMetadata(photo, metadata);
        return true;
}

void NfBrowserModel::onMetadataUpdateFinished(
        const NfPhotoId& photoId,
        const NfPhotoMetadata& metadata,
        bool succeeded)
{
        if (!succeeded) {
                NF_LOG_ERROR("failed to update metadata sidecar for photo id: "
                             << photoId.value());
                return;
        }

        const auto photo = std::ranges::find_if(
                m_allPhotos,
                [&photoId](const NfPhoto& item) { return item.id() == photoId; });
        if (photo == m_allPhotos.end())
                return;

        const auto visibleIndex = indexForPhotoId(photoId);
        if (metadata.rating)
                photo->setRating(*metadata.rating);
        if (metadata.favorite)
                photo->setFavorite(*metadata.favorite);
        if (metadata.pickStatus)
                photo->setPickStatus(*metadata.pickStatus);

        if (visibleIndex.isValid()) {
                const bool rebuild = (metadata.rating && !m_ratingFilter.empty())
                        || (metadata.favorite && m_favoriteFilter)
                        || (metadata.pickStatus && !m_pickStatusFilter.empty());
                refreshPhotoIndex(visibleIndex, rebuild);
        }
}

void NfBrowserModel::refreshPhotoIndex(const QModelIndex& index, bool rebuild)
{
        if (rebuild) {
                beginResetModel();
                rebuildVisiblePhotos();
                if (!m_sortFields.empty())
                        sortPhotos();
                endResetModel();
                rebuildIndexMap();
                emit photoIndexesUpdated();
        } else {
                emit dataChanged(index, index, {ImageDataRole::PhotoRole});
        }
}

bool NfBrowserModel::acceptsPhoto(const NfPhoto& photo) const
{
        if (!m_formatFilter.empty() && !m_formatFilter.contains(photo.format()))
                return false;
        if (!m_ratingFilter.empty() && !m_ratingFilter.contains(photo.rating()))
                return false;
        if (!m_pickStatusFilter.empty()
            && !m_pickStatusFilter.contains(photo.pickStatus()))
                return false;
        if (m_favoriteFilter && !photo.isFavorite())
                return false;
        return true;
}

void NfBrowserModel::rebuildVisiblePhotos()
{
        m_visibleIndexes.clear();
        auto visiblePhotoIndexes = std::views::iota(std::size_t{0},
                                                    m_allPhotos.size())
                | std::views::filter([this](std::size_t index) {
                        return acceptsPhoto(photoByIndex(index));
                });

        std::ranges::copy(visiblePhotoIndexes,
                          std::back_inserter(m_visibleIndexes));
}

void NfBrowserModel::sortPhotos()
{
        using SortField = NfUiBrowserState::SortField;
        const bool byName = m_sortFields.contains(SortField::Name);
        const bool byDate = m_sortFields.contains(SortField::DateTaken);
        const bool bySize = m_sortFields.contains(SortField::FileSize);
        const bool byRating = m_sortFields.contains(SortField::Rating);
        const bool byFavorite = m_sortFields.contains(SortField::Favorite);
        const bool ascending = m_sortOrder == NfUiBrowserState::SortOrder::Ascending;

        auto comparator = [this, byName, byDate, bySize, byRating, byFavorite, ascending](const auto indexA,
                                                                                           const auto indexB) {
                const auto& photoA = m_allPhotos[indexA];
                const auto& photoB = m_allPhotos[indexB];
                if (byName && photoA.name() != photoB.name())
                        return ascending ? photoA.name() < photoB.name()
                                         : photoA.name() > photoB.name();
                if (bySize && photoA.sizeOnDisk() != photoB.sizeOnDisk())
                        return ascending ? photoA.sizeOnDisk() < photoB.sizeOnDisk()
                                         : photoA.sizeOnDisk() > photoB.sizeOnDisk();
                if (byDate && photoA.dateTaken() != photoB.dateTaken())
                        return ascending ? photoA.dateTaken() < photoB.dateTaken()
                                         : photoA.dateTaken() > photoB.dateTaken();
                if (byRating && photoA.rating() != photoB.rating())
                        return ascending ? photoA.rating() < photoB.rating()
                                         : photoA.rating() > photoB.rating();
                if (byFavorite && photoA.isFavorite() != photoB.isFavorite())
                        return ascending ? !photoA.isFavorite()
                                         : photoA.isFavorite();

                return false;
        };

        std::ranges::sort(m_visibleIndexes,
                          comparator);
}

void NfBrowserModel::rebuildIndexMap()
{
        m_itemsMap.clear();
        m_itemsMap.reserve(m_visibleIndexes.size());
        for (int row = 0; row < static_cast<int>(m_visibleIndexes.size()); ++row) {
                const auto& id = photoByIndex(m_visibleIndexes[row]).id();
                m_itemsMap[id] = row;
        }
}

const NfPhoto& NfBrowserModel::photoByIndex(size_t i) const
{
        return m_allPhotos[i];
}

QModelIndex NfBrowserModel::indexForPhotoId(const NfPhotoId& photoId) const
{
        const auto it = m_itemsMap.find(photoId);
        if (it == m_itemsMap.end())
                return {};

        return index(it->second);
}

int NfBrowserModel::rowCount(const QModelIndex& parent) const
{
        return parent.isValid() ? 0 : static_cast<int>(m_visibleIndexes.size());
}

QVariant NfBrowserModel::data(const QModelIndex& index, int role) const
{
        if (!index.isValid() || index.row() >= m_visibleIndexes.size())
                return QVariant();

        const auto visiblePhotoIndex = m_visibleIndexes[index.row()];
        switch (role) {
        case ImageDataRole::ThumbnailRole:
                return m_photoProvider->getThumbnail(photoByIndex(visiblePhotoIndex));
        case ImageDataRole::PreviewRole:
                return getPreview(index);
        case ImageDataRole::PhotoRole:
                return QVariant::fromValue(photoByIndex(visiblePhotoIndex));
        default:
                return QVariant();
        }
}

QPixmap NfBrowserModel::getPreview(const QModelIndex& index) const
{
        if (!index.isValid() || index.row() >= m_visibleIndexes.size())
                return QPixmap();

        auto centerRow = index.row();
        const auto &photo = photoByIndex(m_visibleIndexes[centerRow]);
        const auto& previewImage = m_photoProvider->getPreview(photo);

        int start = std::max(0, centerRow - m_previewRange);
        int end   = std::min(static_cast<int>(m_visibleIndexes.size()) - 1,
                             centerRow + m_previewRange);

        for (int i = start; i <= end; ++i) {
                if (i == centerRow)
                        continue;
                m_photoProvider->prefetchPreview(photoByIndex(m_visibleIndexes[i]));
        }

        return previewImage;
}

void NfBrowserModel::onPhotosLoaded(const std::vector<NfPhoto> &newPhotos)
{
        NF_LOG_DEBUG("NEW PHOTOS: " << newPhotos.size());

        // Filter new photo indexes
        auto newVisiblePhotoIndexesView = std::views::iota(std::size_t{0}, newPhotos.size())
                | std::views::filter([this, &newPhotos](std::size_t index) {
                        return acceptsPhoto(newPhotos[index]);
                });

        // Copy the filtered indexes.
        std::vector<std::size_t> filteredPhotoIndexes;
        filteredPhotoIndexes.reserve(newPhotos.size());
        const auto firstNewPhotoIndex = m_allPhotos.size();
        std::ranges::copy(newVisiblePhotoIndexesView
                          | std::views::transform([firstNewPhotoIndex](std::size_t index) {
                                  return firstNewPhotoIndex + index;
                          }), std::back_inserter(filteredPhotoIndexes));

        if (filteredPhotoIndexes.empty())
                return;

        // Calculate the new insertion index range.
        const auto firstNewVisibleIndex = m_visibleIndexes.size();
        const auto lastNewVisibleIndex  = firstNewVisibleIndex
                                          + filteredPhotoIndexes.size() - 1;

        beginInsertRows(QModelIndex(),
                        static_cast<int>(firstNewVisibleIndex),
                        static_cast<int>(lastNewVisibleIndex));

        // Copy all new photos
        m_allPhotos.reserve(m_allPhotos.size() + newPhotos.size());
        m_allPhotos.insert(m_allPhotos.end(),
                           newPhotos.begin(),
                           newPhotos.end());

        m_visibleIndexes.reserve(m_visibleIndexes.size()
                                 + filteredPhotoIndexes.size());
        std::ranges::copy(filteredPhotoIndexes,
                          std::back_inserter(m_visibleIndexes));
        sortPhotos();

        endInsertRows();

        rebuildIndexMap();
        emit photoIndexesUpdated();
}

void NfBrowserModel::onThumbnailsLoaded(const std::vector<NfPhotoId> &ids)
{
        NF_LOG_DEBUG("THUB LOADED: " << ids.size());
        std::ranges::for_each(ids, [this](auto& id) {
                if (auto it = m_itemsMap.find(id); it != m_itemsMap.end()) {
                        const auto& idx = index(it->second);
                        if (idx.isValid())
                                emit dataChanged(idx, idx, {ImageDataRole::ThumbnailRole});
                }
        });
}

void NfBrowserModel::onPreviewsLoaded(const std::vector<NfPhotoId> &ids)
{
        NF_LOG_DEBUG("PREVIEWS LOADED: " << ids.size());
        std::ranges::for_each(ids, [this](auto& id) {
                if (auto it = m_itemsMap.find(id); it != m_itemsMap.end()) {
                        const auto& idx = index(it->second);
                        if (idx.isValid())
                                emit dataChanged(idx, idx, {ImageDataRole::PreviewRole});
                }
        });
}

void NfBrowserModel::prefetchPage(int firstVisible,
                                  size_t pageSize,
                                  size_t prefetchPageCount)
{
        if (pageSize == 0 || m_visibleIndexes.empty())
                return;

        const auto count = m_visibleIndexes.size();
        const auto first = static_cast<std::size_t>(
              std::clamp(firstVisible, 0, static_cast<int>(count)));

        const auto start = first - std::min(first, prefetchPageCount * pageSize);

        const auto nextPage = std::min(count, first + pageSize);
        const auto end = nextPage + std::min(count - nextPage,
                                             prefetchPageCount * pageSize);

        NF_LOG_DEBUG("prefetch range: ["
                     << start << ", " << end
                     << "), current page: ["
                     << first << ", " << nextPage << ")");

        for (auto row = start; row < end; ++row) {
                // Exlude the current page
                if (row >= first && row < nextPage)
                        continue;

                const auto& photo = photoByIndex(m_visibleIndexes[row]);
                m_photoProvider->prefetchThumbnail(photo);
        }
}
} // namespace NfDesktop
