/**
 * File name: NfDialog.cpp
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

#include "NfDialog.h"

#include <QFrame>
#include <QVBoxLayout>

namespace NfDesktop {

NfDialog::NfDialog(QWidget* parent)
        : QDialog(parent, Qt::FramelessWindowHint | Qt::Dialog)
        , m_dialogFrame{new QFrame(this)}
{
        setMinimumWidth(440);
        setAttribute(Qt::WA_StyledBackground, true);
        setAttribute(Qt::WA_TranslucentBackground);
        m_dialogFrame->setAttribute(Qt::WA_StyledBackground, true);
        m_dialogFrame->setObjectName(QStringLiteral("dialogFrame"));
        auto* outerLayout = new QVBoxLayout(this);
        outerLayout->setContentsMargins(0, 0, 0, 0);
        outerLayout->setSpacing(0);
        outerLayout->addWidget(m_dialogFrame);
}

QWidget* NfDialog::contentWidget() const
{
        return m_dialogFrame;
}

} // namespace NfDesktop
