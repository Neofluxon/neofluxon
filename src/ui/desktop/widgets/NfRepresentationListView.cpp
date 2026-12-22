/**
 * File name: NfRepresentationListView.cpp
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

#include "NfRepresentationListView.h"
#include "NfDesktopContext.h"
#include "NfLibraryTreeModel.h"

namespace NfDesktop {

NfRepresentationListView::NfRepresentationListView(const NfDesktopContext& ctx,
                                                   QWidget* parent)
        : QListView(parent)
        , m_model{ctx.libraryTreeModel}
{
        setEditTriggers(QAbstractItemView::NoEditTriggers);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setUniformItemSizes(true);
        setModel(m_model);
        QObject::connect(m_model,
                         &QAbstractItemModel::modelReset,
                         this,
                         [this]() { updateGeometry(); });
}

void NfRepresentationListView::setRepresentationRootIndex(
        const QModelIndex& index)
{
        setRootIndex(index);
        updateGeometry();
}

QSize NfRepresentationListView::sizeHint() const
{
        constexpr int verticalPadding = 20;
        const auto fallbackRowHeight = qMax(fontMetrics().height(),
                                             iconSize().height()) + 4;
        auto height = 2 * frameWidth() + 2 * verticalPadding;
        const auto visibleRows = model()
                ? model()->rowCount(rootIndex())
                : 0;
        for (int row = 0; row < visibleRows; ++row)
                height += qMax(sizeHintForRow(row), fallbackRowHeight);

        auto hint = QListView::sizeHint();
        hint.setHeight(height);

        return hint;
}

} // namespace NfDesktop
