/**
 * File name: NfClickableFrame.cpp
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

#include "NfClickableFrame.h"

#include <QMouseEvent>

namespace NfDesktop {

NfClickableFrame::NfClickableFrame(QWidget* parent)
        : QFrame(parent)
{
}

void NfClickableFrame::mousePressEvent(QMouseEvent* event)
{
        if (event->button() == Qt::LeftButton) {
                m_pressed = true;
                event->accept();
                return;
        }
        QFrame::mousePressEvent(event);
}

void NfClickableFrame::mouseReleaseEvent(QMouseEvent* event)
{
        const bool activate = m_pressed && event->button() == Qt::LeftButton
                              && rect().contains(event->position().toPoint());
        m_pressed = false;
        if (activate) {
                emit clicked();
                event->accept();
                return;
        }
        QFrame::mouseReleaseEvent(event);
}

} // namespace NfDesktop
