/**
 * File name: NfLibraryAdapter.cpp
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

#include "NfLibraryAdapter.h"
#include "core/library/NfLibraryManager.h"
#include "core/library/NfLibrary.h"
#include "core/NfPhotoId.h"
#include "core/NfLogger.h"

using namespace NfCore;

namespace NfUi {

NfLibraryAdapter::NfLibraryAdapter(NfLibraryManager *library,
                                   QObject* parent)
        : QObject(parent)
        , m_library{library}
{
        m_library->setLibraryTreeUpdatedCallback([this]() {
                requestLibraryTree();
        });
}

NfLibraryAdapter::~NfLibraryAdapter()
{
        NF_LOG_DEBUG("called");

        m_library->setLibraryTreeUpdatedCallback({});
}

std::optional<std::unique_ptr<NfLibrary>> NfLibraryAdapter::addLibrary(std::string_view name)
{
        return m_library->addLibrary(name);
}

bool NfLibraryAdapter::updateLibrary(uint64_t libraryId, std::string_view name)
{
        return m_library->updateLibrary(libraryId, name);
}

bool NfLibraryAdapter::removeLibrary(uint64_t libraryId)
{
        return m_library->removeLibrary(static_cast<int64_t>(libraryId));
}

void NfLibraryAdapter::importPath(const std::filesystem::path &path,
                                  uint64_t libraryId,
                                  NfCore::NfImportOptions options)
{
        // TODO: pass here better a callback result
        m_library->importPath(path, libraryId, std::move(options));
}

std::unique_ptr<NfLibrary> NfLibraryAdapter::getLibrary(uint64_t libraryId) const
{
        return m_library->getLibrary(libraryId);
}

std::vector<std::unique_ptr<NfLibrary>> NfLibraryAdapter::libraries() const
{
        return m_library->libraries();
}

void NfLibraryAdapter::requestLibraryTree(NfRequestType request)
{
        m_library->loadTreeAsync([this](NfLibraryTreeSnapshot snapshot) {
                emit libraryTreeUpdated(std::move(snapshot));
        }, request);
}

void NfLibraryAdapter::requestLibraryBranch(uint64_t libraryId,
                                            NfRequestType request)
{
        m_library->loadLibraryBranchAsync(static_cast<int64_t>(libraryId),
                                          [this](NfLibrarySnapshot snapshot) {
                                                  emit libraryBranchUpdated(std::move(snapshot));
                                          },
                                          request);
}

bool NfLibraryAdapter::setImageFavorite(int64_t libraryId,
                                        const NfPhotoId& photoId,
                                        bool favorite)
{
        return m_library->setImageFavorite(libraryId, photoId, favorite);
}

bool NfLibraryAdapter::setImageRating(int64_t libraryId,
                                      const NfPhotoId& photoId,
                                      int rating)
{
        return m_library->setImageRating(libraryId, photoId, rating);
}

} // namespace NfUi
