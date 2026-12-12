/**
 * File name: NfThumbnailDelegate.h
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

#ifndef NF_THUMBNAIL_DELEGATE_H
#define NF_THUMBNAIL_DELEGATE_H

#include "NfBrowserModel.h"

#include <QIcon>
#include <QStyledItemDelegate>

#include <cstdint>
#include <unordered_map>

namespace NfDesktop {

class NfThumbnailDelegate : public QStyledItemDelegate {
        Q_OBJECT
public:
        enum class CellHitTarget : uint8_t {
                None = 0,
                Thumbnail,
                Favorite,
                Star1,
                Star2,
                Star3,
                Star4,
                Star5,
                Pick,
                Reject
        };

        explicit NfThumbnailDelegate(QObject* parent = nullptr);
        void paint(QPainter* painter,
                   const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
        QSize sizeHint(const QStyleOptionViewItem& option,
                       const QModelIndex& index) const override;
        bool editorEvent(QEvent *event,
                         QAbstractItemModel *model,
                         const QStyleOptionViewItem &option,
                         const QModelIndex &index) override;
        QRect favoriteHitRect(const QRect& itemRect) const;
        QRect pickHitRect(const QRect& itemRect) const;
        QRect rejectHitRect(const QRect& itemRect) const;
        QRect ratingHitRect(const QRect& itemRect, int rating) const;
        void setFavoriteHoverIndex(const QModelIndex& index);
        void setRatingHover(const QModelIndex& index, int rating);
        void setPickRejectHover(const QModelIndex& pickIndex,
                                const QModelIndex& rejectIndex);
        void setPickRejectPressed(const QModelIndex& pickIndex,
                                  const QModelIndex& rejectIndex);
        void setHasControls(bool b = true);
        void setThumbnailSize(const QSize& size);
        bool hasControls() const;
        int controlsHeight() const;

signals:
        void favoriteToggleRequested(NfCore::NfPhotoId photoId, bool favorite);
        void ratingChanged(NfCore::NfPhotoId photoId, int rating);
        void pickStatusChanged(NfCore::NfPhotoId photoId, int pickStatus);

private:
        enum class Control : uint8_t {
                Rating1 = 1,
                Rating2,
                Rating3,
                Rating4,
                Rating5,
                Favorite,
                Reject,
                Pick
        };

        QRect thumbnailRect(const QRect& itemRect) const;
        QRect controlsRect(const QRect& itemRect) const;
        QRect controlRect(const QRect& itemRect, Control control) const;
        void drawControls(QPainter *painter,
                          const QStyleOptionViewItem& option,
                          const QModelIndex &index) const;

        QIcon m_favoriteIcon;
        QIcon m_favoriteOutlineIcon;
        QIcon m_favoriteOutlineHoverIcon;
        QIcon m_pickIconNormal;
        QIcon m_pickIconHover;
        QIcon m_pickIconPressed;
        QIcon m_rejectIconNormal;
        QIcon m_rejectIconHover;
        QIcon m_rejectIconPressed;
        QIcon m_ratingIcon;
        QIcon m_ratingOutlineIcon;
        QIcon m_ratingOutlineHoverIcon;
        QModelIndex m_favoriteHoverIndex;
        QModelIndex m_ratingHoverIndex;
        QModelIndex m_pickHoverIndex;
        QModelIndex m_rejectHoverIndex;
        QModelIndex m_pickPressedIndex;
        QModelIndex m_rejectPressedIndex;
        int m_ratingHover{0};
        int m_padding;
        int m_bottomPadding;
        QSize m_thumbnailSize;
        int m_controlsHeight{32};
        bool m_hasControls{false};
};

} // namespace NfDesktop

#endif // NF_THUMBNAIL_DELEGATE_H
