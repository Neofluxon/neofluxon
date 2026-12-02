/**
 * File name: NfActionCardButton.h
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

#ifndef NF_ACTION_CARD_BUTTON_H
#define NF_ACTION_CARD_BUTTON_H

#include <QPushButton>

class QIcon;
class QString;
class QWidget;

namespace NfDesktop {

class NfActionCardButton : public QPushButton {
        Q_OBJECT
public:
        NfActionCardButton(const QIcon& icon,
                           const QString& title,
                           const QString& subtitle,
                           QWidget* parent = nullptr);
};

} // namespace NfDesktop

#endif // NF_ACTION_CARD_BUTTON_H
