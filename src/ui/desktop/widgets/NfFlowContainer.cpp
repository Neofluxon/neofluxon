/**
 * File name: NfFlowContainer.cpp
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

#include "NfFlowContainer.h"

#include "NfFlowLayout.h"

namespace NfDesktop {

NfFlowContainer::NfFlowContainer(QWidget* parent)
        : QWidget{parent}
        , m_flowLayout{new NfFlowLayout(this)}
{
        m_flowLayout->setContentsMargins(0, 0, 0, 0);
}

void NfFlowContainer::addItem(QWidget* item)
{
        m_flowLayout->addWidget(item);
}

void NfFlowContainer::clear()
{
        while (auto* item = m_flowLayout->takeAt(0)) {
                delete item->widget();
                delete item;
        }

        updateGeometry();
}

bool NfFlowContainer::hasHeightForWidth() const
{
        return true;
}

int NfFlowContainer::heightForWidth(int width) const
{
        return m_flowLayout->heightForWidth(width);
}

QSize NfFlowContainer::sizeHint() const
{
        return m_flowLayout->sizeHint();
}

} // namespace NfDesktop
