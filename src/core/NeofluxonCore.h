/**
 * File name: NeofluxonCore.h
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

#ifndef NEOFLUXON_CORE_H
#define NEOFLUXON_CORE_H

#include "NfApplicationPaths.h"
#include "NfSettings.h"

#include <memory>
#include <string>

namespace NfCore {

class NfPhotoLoader;
class NfPhotoMetadataManager;
class NfCache;
class NfDiskCache;
class NfScheduler;
class NfThreadPool;
class NfThreadAllocationManager;
class NfDatabase;
class NfProjectsManager;
class NfLibraryManager;
class NfUserTaskManager;
class NfKeywordHierarchyManager;

class NeofluxonCore {
public:
        NeofluxonCore();
        ~NeofluxonCore();
        NeofluxonCore(const NeofluxonCore&) = delete;
        NeofluxonCore& operator=(const NeofluxonCore&) = delete;
        NeofluxonCore(NeofluxonCore&&) noexcept = default;
        NeofluxonCore& operator=(NeofluxonCore&&) noexcept = default;
        [[nodiscard]] bool initialize(std::string& errorMessage);
        NfPhotoLoader* photoLoader() const;
        NfPhotoMetadataManager* metadataManager() const;
        NfProjectsManager* projectsManager() const;
        NfLibraryManager* libraryManager() const;
        NfKeywordHierarchyManager* keywordHierarchyManager() const;
        NfCache* thumbnailCache() const;
        NfCache* previewCache() const;
        NfUserTaskManager* userTaskManager() const;
        const NfSettings& settings() const;

private:
        NfSettings m_settings{NfSettings::defaults()};
        std::unique_ptr<NfCache> m_thumbnailCache;
        std::unique_ptr<NfCache> m_previewCache;
        std::unique_ptr<NfDiskCache> m_diskCache;
        std::unique_ptr<NfThreadAllocationManager> m_threadAllocationManager;
        std::unique_ptr<NfScheduler> m_foregroundScheduler;
        std::unique_ptr<NfThreadPool> m_foregroundThreadPool;
        std::unique_ptr<NfScheduler> m_backgroundScheduler;
        std::unique_ptr<NfThreadPool> m_backgroundThreadPool;
        std::unique_ptr<NfDatabase> m_database;
        std::unique_ptr<NfKeywordHierarchyManager> m_keywordHierarchyManager;
        std::unique_ptr<NfProjectsManager> m_projectsManager;
        std::unique_ptr<NfLibraryManager> m_libraryManager;
        std::unique_ptr<NfPhotoLoader> m_photoLoader;
        std::unique_ptr<NfPhotoMetadataManager> m_metadataManager;
        std::unique_ptr<NfUserTaskManager> m_userTaskManager;
};

} // namespace NfCore

#endif // NEOFLUXON_CORE_H
