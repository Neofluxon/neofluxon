/**
 * File name: NfFlowLayout.cpp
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
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "NfFlowLayout.h"

#include <algorithm>
#include <cstddef>

namespace NfDesktop {

NfFlowLayout::NfFlowLayout(QWidget* parent)
        : QLayout{parent}
{
        setSpacing(5);
}

NfFlowLayout::~NfFlowLayout()
{
        while (auto* item = takeAt(0))
                delete item;
}

void NfFlowLayout::addItem(QLayoutItem* item)
{
        if (item)
                m_items.push_back(item);
}

int NfFlowLayout::count() const
{
        return static_cast<int>(m_items.size());
}

QLayoutItem* NfFlowLayout::itemAt(int index) const
{
        return index >= 0 && index < count()
                ? m_items[static_cast<std::size_t>(index)] : nullptr;
}

QLayoutItem* NfFlowLayout::takeAt(int index)
{
        if (index < 0 || index >= count())
                return nullptr;

        return m_items.takeAt(index);
}

Qt::Orientations NfFlowLayout::expandingDirections() const
{
        return {};
}

bool NfFlowLayout::hasHeightForWidth() const
{
        return true;
}

int NfFlowLayout::heightForWidth(int width) const
{
        return doLayout(QRect{0, 0, width, 0}, true);
}

QSize NfFlowLayout::sizeHint() const
{
        return minimumSize();
}

QSize NfFlowLayout::minimumSize() const
{
        QSize size;
        for (const auto* item : m_items)
                size = size.expandedTo(item->minimumSize());

        const auto margins = contentsMargins();
        return size + QSize{margins.left() + margins.right(),
                            margins.top() + margins.bottom()};
}

void NfFlowLayout::setGeometry(const QRect& rect)
{
        QLayout::setGeometry(rect);
        doLayout(rect, false);
}

int NfFlowLayout::doLayout(const QRect& rect, bool testOnly) const
{
        const auto margins = contentsMargins();
        const auto area = rect.adjusted(margins.left(),
                                        margins.top(),
                                        -margins.right(),
                                        -margins.bottom());
        const int right = area.x() + area.width();
        int x = area.x();
        int y = area.y();
        int lineHeight = 0;

        for (auto* item : m_items) {
                const auto hint = item->sizeHint();
                const int width = std::min(hint.width(), area.width());
                if (lineHeight > 0 && x + width > right) {
                        x = area.x();
                        y += lineHeight + spacing();
                        lineHeight = 0;
                }

                const int height = item->hasHeightForWidth()
                        ? item->heightForWidth(width) : hint.height();
                if (!testOnly)
                        item->setGeometry(QRect{x, y, width, height});
                x += width + spacing();
                lineHeight = std::max(lineHeight, height);
        }

        return y + lineHeight - rect.y() + margins.bottom();
}

} // namespace NfDesktop
