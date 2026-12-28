/**
 * File name: NfFlowContainer.h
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

#ifndef NF_FLOW_CONTAINER_H
#define NF_FLOW_CONTAINER_H

#include <QWidget>

namespace NfDesktop {

class NfFlowLayout;

class NfFlowContainer final : public QWidget
{
public:
        explicit NfFlowContainer(QWidget* parent = nullptr);

        void addItem(QWidget* item);
        void clear();
        bool hasHeightForWidth() const override;
        int heightForWidth(int width) const override;
        QSize sizeHint() const override;

private:
        NfFlowLayout* m_flowLayout{nullptr};
};

} // namespace NfDesktop

#endif // NF_FLOW_CONTAINER_H
