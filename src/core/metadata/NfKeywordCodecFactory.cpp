/**
 * File name: NfKeywordCodecFactory.cpp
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
 * Neofluxon is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "NfKeywordCodecFactory.h"
#include "NfTabIndentedKeywordCodec.h"

namespace NfCore {

std::unique_ptr<NfKeywordCodec>
NfKeywordCodecFactory::createCodec(NfKeywordFormat format)
{
        switch (format) {
        case NfKeywordFormat::TabIndentedText:
                return std::make_unique<NfTabIndentedKeywordCodec>();
        }

        return nullptr;
}

} // namespace NfCore
