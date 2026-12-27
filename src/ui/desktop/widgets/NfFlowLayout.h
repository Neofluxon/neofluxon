/**
 * File name: NfFlowLayout.h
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

#ifndef NF_FLOW_LAYOUT_H
#define NF_FLOW_LAYOUT_H

#include <QLayout>
#include <QList>

namespace NfDesktop {

class NfFlowLayout final : public QLayout
{
public:
        explicit NfFlowLayout(QWidget* parent = nullptr);
        ~NfFlowLayout() override;

        void addItem(QLayoutItem* item) override;
        int count() const override;
        QLayoutItem* itemAt(int index) const override;
        QLayoutItem* takeAt(int index) override;
        Qt::Orientations expandingDirections() const override;
        bool hasHeightForWidth() const override;
        int heightForWidth(int width) const override;
        QSize sizeHint() const override;
        QSize minimumSize() const override;
        void setGeometry(const QRect& rect) override;

private:
        int doLayout(const QRect& rect, bool testOnly) const;

        QList<QLayoutItem*> m_items;
};

} // namespace NfDesktop

#endif // NF_FLOW_LAYOUT_H
