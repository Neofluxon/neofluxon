/**
 * File name: NfImportMetadataUtils.h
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

#ifndef NF_IMPORT_METADATA_UTILS_H
#define NF_IMPORT_METADATA_UTILS_H

#include "NfImportOptions.h"
#include "NfPhoto.h"
#include "metadata/NfPhotoMetadata.h"

namespace NfCore {

NfPhotoMetadata metadataForImport(const NfPhoto& photo,
                                  const NfImportOptions& options);
void applyImportOptions(NfPhoto& photo,
                        NfPhotoMetadata& metadata,
                        const NfImportOptions& options);
bool writeImportSidecar(const NfPhoto& photo,
                        const NfImportOptions& options);
bool replacesImportKeywords(const NfImportOptions& options);

} // namespace NfCore

#endif // NF_IMPORT_METADATA_UTILS_H
