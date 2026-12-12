/**
 * File name: NfThumbnailDelegate.cpp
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

#include "NfThumbnailDelegate.h"
#include "NfBrowserModel.h"
#include "core/NfLogger.h"

#include <QPainter>
#include <QPainterPath>
#include <QApplication>
#include <QIcon>
#include <QMouseEvent>
#include <QFontMetrics>
#include <algorithm>

namespace NfDesktop {

NfThumbnailDelegate::NfThumbnailDelegate(QObject* parent)
        : QStyledItemDelegate(parent)
        , m_favoriteIcon{":/icons/favorite.svg"}
        , m_favoriteOutlineIcon{":/icons/favorite-outline.svg"}
        , m_favoriteOutlineHoverIcon{":/icons/favorite-outline-active.svg"}
        , m_pickIconNormal{":/icons/pick-normal.svg"}
        , m_pickIconHover{":/icons/pick-hover.svg"}
        , m_pickIconPressed{":/icons/pick-pressed.svg"}
        , m_rejectIconNormal{":/icons/reject-normal.svg"}
        , m_rejectIconHover{":/icons/reject-hover.svg"}
        , m_rejectIconPressed{":/icons/reject-pressed.svg"}
        , m_ratingIcon{":/icons/rating.svg"}
        , m_ratingOutlineIcon{":/icons/rating-outline.svg"}
        , m_ratingOutlineHoverIcon{":/icons/rating-outline-active.svg"}
        , m_padding{8}
        , m_bottomPadding{4}
{
}

QSize NfThumbnailDelegate::sizeHint(const QStyleOptionViewItem& option,
                                    [[maybe_unused]] const QModelIndex& index) const
{
        auto size = option.decorationSize;
        if (hasControls())
                size.rheight() += m_controlsHeight;
        return size;
}

QRect NfThumbnailDelegate::thumbnailRect(const QRect& itemRect) const
{
        const int bottomPadding = hasControls() ? m_bottomPadding : m_padding;
        if (!m_thumbnailSize.isEmpty()) {
                return QRect(itemRect.left() + m_padding,
                             itemRect.top() + m_padding,
                             itemRect.width() - 2 * m_padding,
                             std::max(0, m_thumbnailSize.height()
                                      - m_padding - bottomPadding));
        }

        return itemRect.adjusted(m_padding,
                                 m_padding,
                                 -m_padding,
                                 -((hasControls() ? m_controlsHeight : 0) + bottomPadding));
}

QRect NfThumbnailDelegate::controlsRect(const QRect& itemRect) const
{
        const int controlsTop = m_thumbnailSize.isEmpty()
                ? itemRect.bottom() - m_controlsHeight + 1
                : itemRect.top() + m_thumbnailSize.height();
        return QRect(itemRect.left() + m_padding,
                     controlsTop,
                     itemRect.width() - 2 * m_padding,
                     m_controlsHeight - 6);
}

QRect NfThumbnailDelegate::controlRect(const QRect& itemRect, Control control) const
{
        const auto controls = controlsRect(itemRect);
        constexpr int starSize = 14;
        constexpr int starSpacing = 1;
        constexpr int iconSize = 16;
        constexpr int iconSpacing = 8;
        constexpr int inset = 8;
        const auto controlValue = static_cast<uint8_t>(control);

        if (controlValue <= static_cast<uint8_t>(Control::Rating5)) {
                const int rating = controlValue - static_cast<uint8_t>(Control::Rating1);
                return QRect(controls.left() + inset + rating * (starSize + starSpacing),
                             controls.top() + (controls.height() - starSize) / 2,
                             starSize,
                             starSize);
        }

        const int iconIndex = controlValue - static_cast<uint8_t>(Control::Favorite);
        return QRect(controls.right() - inset - iconSize + 1
                             - iconIndex * (iconSize + iconSpacing),
                     controls.top() + (controls.height() - iconSize) / 2,
                     iconSize,
                     iconSize);
}

QRect NfThumbnailDelegate::favoriteHitRect(const QRect& itemRect) const
{
        const auto icon = controlRect(itemRect, Control::Favorite);
        constexpr int hitPadding = 4;
        return icon.adjusted(-hitPadding, -hitPadding, hitPadding, hitPadding);
}

QRect NfThumbnailDelegate::pickHitRect(const QRect& itemRect) const
{
        const auto icon = controlRect(itemRect, Control::Pick);
        constexpr int hitPadding = 4;
        return icon.adjusted(-hitPadding, -hitPadding, hitPadding, hitPadding);
}

QRect NfThumbnailDelegate::rejectHitRect(const QRect& itemRect) const
{
        const auto icon = controlRect(itemRect, Control::Reject);
        constexpr int hitPadding = 4;
        return icon.adjusted(-hitPadding, -hitPadding, hitPadding, hitPadding);
}

QRect NfThumbnailDelegate::ratingHitRect(const QRect& itemRect, int rating) const
{
        constexpr int starSize = 14;
        constexpr int starSpacing = 1;
        const auto controls = controlsRect(itemRect);
        const int index = std::clamp(rating - 1, 0, 4);
        return QRect(controls.left() + 8 + index * (starSize + starSpacing),
                     controls.top() + (controls.height() - starSize) / 2,
                     18,
                     controls.height());
}

void NfThumbnailDelegate::setHasControls(bool b)
{
        m_hasControls = b;
}

void NfThumbnailDelegate::setThumbnailSize(const QSize& size)
{
        m_thumbnailSize = size;
}

bool NfThumbnailDelegate::hasControls() const
{
        return m_hasControls;
}

int NfThumbnailDelegate::controlsHeight() const
{
        return m_controlsHeight;
}

void NfThumbnailDelegate::setFavoriteHoverIndex(const QModelIndex& index)
{
        m_favoriteHoverIndex = index;
}

void NfThumbnailDelegate::setRatingHover(const QModelIndex& index, int rating)
{
        m_ratingHoverIndex = index;
        m_ratingHover = rating;
}

void NfThumbnailDelegate::setPickRejectHover(const QModelIndex& pickIndex,
                                             const QModelIndex& rejectIndex)
{
        m_pickHoverIndex = pickIndex;
        m_rejectHoverIndex = rejectIndex;
}

void NfThumbnailDelegate::setPickRejectPressed(const QModelIndex& pickIndex,
                                               const QModelIndex& rejectIndex)
{
        m_pickPressedIndex = pickIndex;
        m_rejectPressedIndex = rejectIndex;
}

bool NfThumbnailDelegate::editorEvent(QEvent *event,
                                      QAbstractItemModel *model,
                                      const QStyleOptionViewItem &option,
                                      const QModelIndex &index)
{
        if (!hasControls() || !model || !index.isValid()
            || event->type() != QEvent::MouseButtonRelease)
                return QStyledItemDelegate::editorEvent(event, model, option, index);

        auto* mouseEvent = static_cast<QMouseEvent*>(event);
        const auto photo = model->data(index, NfBrowserModel::PhotoRole).value<NfPhoto>();
        if (photo.id().isValid()) {
                for (int rating = 1; rating <= 5; ++rating) {
                        if (ratingHitRect(option.rect, rating).contains(mouseEvent->pos())) {
                                if (mouseEvent->button() == Qt::LeftButton) {
                                        const int newRating = photo.rating() == rating
                                                ? 0
                                                : rating;
                                        emit ratingChanged(photo.id(), newRating);
                                }
                                return true;
                        }
                }
        }

        if (mouseEvent->button() == Qt::LeftButton
            && pickHitRect(option.rect).contains(mouseEvent->pos())) {
                if (photo.id().isValid())
                        emit pickStatusChanged(photo.id(),
                                               photo.pickStatus() == 1 ? 0 : 1);
                return true;
        }

        if (mouseEvent->button() == Qt::LeftButton
            && rejectHitRect(option.rect).contains(mouseEvent->pos())) {
                if (photo.id().isValid())
                        emit pickStatusChanged(photo.id(),
                                               photo.pickStatus() == -1 ? 0 : -1);
                return true;
        }

        if (mouseEvent->button() != Qt::LeftButton
            || !favoriteHitRect(option.rect).contains(mouseEvent->pos()))
                return QStyledItemDelegate::editorEvent(event, model, option, index);

        if (!photo.id().isValid())
                return true;

        emit favoriteToggleRequested(photo.id(), !photo.isFavorite());

        return true;
}

void NfThumbnailDelegate::paint(QPainter* painter,
                                const QStyleOptionViewItem& option,
                                const QModelIndex& index) const
{
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);

        // Prevent QStyle from drawing default icon/text
        opt.features &= ~QStyleOptionViewItem::HasDecoration;
        opt.features &= ~QStyleOptionViewItem::HasDisplay;

        // Let QSS paint the item container (background-color, border, radius, margins)
        auto* style = opt.widget ? opt.widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setRenderHint(QPainter::SmoothPixmapTransform);

        const auto imageRect = thumbnailRect(opt.rect);

        auto pixmap = index.data(Qt::DecorationRole).value<QPixmap>();
        if (!pixmap.isNull()) {
                auto scaledSize = pixmap.size().scaled(imageRect.size(), Qt::KeepAspectRatio);
                QRect imgRect(imageRect.left() + (imageRect.width() - scaledSize.width()) / 2,
                              imageRect.top() + (imageRect.height() - scaledSize.height()) / 2,
                              scaledSize.width(),
                              scaledSize.height());

                QPainterPath imgClipPath;
                imgClipPath.addRoundedRect(imgRect, 2, 2);
                painter->setClipPath(imgClipPath);

                painter->drawPixmap(imgRect, pixmap);
        } else {
                // Draw placeholder background
                auto group = (opt.state & QStyle::State_Active) ? QPalette::Normal : QPalette::Inactive;
                painter->setPen(Qt::NoPen);
                painter->setBrush(opt.palette.color(group, QPalette::Base));
                painter->drawRoundedRect(imageRect, 4, 4);
        }

        painter->restore();

        if (hasControls())
                drawControls(painter, opt, index);
}

void NfThumbnailDelegate::drawControls(QPainter *painter,
                                       const QStyleOptionViewItem& option,
                                       const QModelIndex &index) const
{
        const auto photo = index.data(NfBrowserModel::PhotoRole).value<NfPhoto>();

        painter->save();
        for (int i = 0; i < 5; ++i) {
                const auto rating = static_cast<Control>(
                        static_cast<uint8_t>(Control::Rating1) + i);
                const auto starRect = controlRect(option.rect, rating);
                if (i < std::clamp(photo.rating(), 0, 5)) {
                        m_ratingIcon.paint(painter, starRect);
                } else if (index == m_ratingHoverIndex && i + 1 == m_ratingHover) {
                        m_ratingOutlineHoverIcon.paint(painter, starRect);
                } else {
                        m_ratingOutlineIcon.paint(painter, starRect);
                }
        }

        painter->restore();

        painter->save();
        const auto pickIconRect = controlRect(option.rect, Control::Pick);
        const auto rejectIconRect = controlRect(option.rect, Control::Reject);
        if (photo.pickStatus() == 1 || index == m_pickPressedIndex) {
                m_pickIconPressed.paint(painter, pickIconRect);
        } else if (index == m_pickHoverIndex) {
                m_pickIconHover.paint(painter, pickIconRect);
        } else {
                m_pickIconNormal.paint(painter, pickIconRect);
        }

        if (photo.pickStatus() == -1 || index == m_rejectPressedIndex) {
                m_rejectIconPressed.paint(painter, rejectIconRect);
        } else if (index == m_rejectHoverIndex) {
                m_rejectIconHover.paint(painter, rejectIconRect);
        } else {
                m_rejectIconNormal.paint(painter, rejectIconRect);
        }

        const auto favIconRect = controlRect(option.rect, Control::Favorite);
        if (photo.isFavorite()) {
                m_favoriteIcon.paint(painter, favIconRect);
        } else {
                const auto& icon = index == m_favoriteHoverIndex
                        ? m_favoriteOutlineHoverIcon
                        : m_favoriteOutlineIcon;
                icon.paint(painter, favIconRect);
        }
        painter->restore();
}

} // namespace NfDesktop
