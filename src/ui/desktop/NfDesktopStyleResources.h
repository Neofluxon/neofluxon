/**
 * File name: NfDesktopStyleResources.h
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

#ifndef NF_DESKTOP_STYLE_RESOURCES_H
#define NF_DESKTOP_STYLE_RESOURCES_H

#include <QString>

namespace NfDesktop {

inline QString icon(const QString& name)
{
        return QStringLiteral(":/styles/cool-teal/icons/") + name;
}

} // namespace NfDesktop

#endif // NF_DESKTOP_STYLE_RESOURCES_H
