/**
 * File name: NfSidecar.cpp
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

#include "NfSidecar.h"

#include "NfXmpReader.h"
#include "NfXmpWriter.h"

namespace NfCore {

NfSidecar::NfSidecar(const NfPhoto& photo)
        : NfSidecar{photo.path()}
{
}

NfSidecar::NfSidecar(const std::filesystem::path& photoPath)
        : m_path{photoPath}
{
        if (!m_path.empty())
                m_path.replace_extension(".xmp");
}

const std::filesystem::path& NfSidecar::path() const
{
        return m_path;
}

bool NfSidecar::read(NfPhotoMetadata& metadata) const
{
        return NfXmpReader::read(m_path, metadata);
}

bool NfSidecar::write(const NfPhotoMetadata& metadata,
                      bool replaceIptc) const
{
        return NfXmpWriter::write(metadata, m_path, replaceIptc);
}

bool NfSidecar::write(const NfPhotoMetadataUpdate& update) const
{
        return NfXmpWriter::write(update, m_path);
}

bool NfSidecar::update(const NfPhotoMetadata& metadata,
                       bool replaceIptc) const
{
        return NfXmpWriter::update(metadata, m_path, replaceIptc);
}

bool NfSidecar::update(const NfPhotoMetadataUpdate& update) const
{
        return NfXmpWriter::update(update, m_path);
}

} // namespace NfCore
