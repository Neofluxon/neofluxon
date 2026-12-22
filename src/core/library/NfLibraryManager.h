/**
 * File name: NfLibraryManager.h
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

#ifndef NF_LIBRARY_MANAGER_H
#define NF_LIBRARY_MANAGER_H

#include "NfPhoto.h"
#include "NfImportOptions.h"
#include "NfRequest.h"
#include "NfLibraryTreeTask.h"
#include "NfLibraryTreeSnapshot.h"

#include <vector>
#include <memory>
#include <filesystem>
#include <mutex>
#include <string_view>
#include <optional>
#include <functional>

namespace NfCore {

class NfLibrary;
class NfScheduler;
class NfDatabase;
class NfLibraryQuery;
class NfUserTaskManager;

class NfLibraryManager {
public:
        using FolderImportedCallback = std::function<void()>;
        using LibraryTreeUpdatedCallback = std::function<void()>;
        using LibraryTreeResultCallback = std::function<void(NfLibraryTreeSnapshot snapshot)>;
        using LibraryResultCallback = std::function<void(NfLibrarySnapshot snapshot)>;
        NfLibraryManager(NfDatabase *db,
                         NfScheduler *backgroundScheduler,
                         NfScheduler *foregroundScheduler,
                         NfUserTaskManager* userTaskManager);
        ~NfLibraryManager();
        [[nodiscard]] bool initialize(std::string& errorMessage);
        std::vector<std::unique_ptr<NfLibrary>> libraries() const;
        void importPath(const std::filesystem::path& path,
                        uint64_t libraryId,
                        NfImportOptions options = {});
        std::optional<std::unique_ptr<NfLibrary>> addLibrary(std::string_view name);
        bool updateLibrary(uint64_t libraryId, std::string_view name);
        bool removeLibrary(uint64_t libraryId);
        std::unique_ptr<NfLibrary> getLibrary(uint64_t id) const;
        std::vector<NfPhoto> queryPhotos(const NfLibraryQuery &query) const;
        void notifyLibraryTreeUpdated();
        void loadTreeAsync(LibraryTreeResultCallback resultCb,
                           NfRequestType request = NfRequestType::VisibleLibraryTree);
        void loadLibraryBranchAsync(
                int64_t libraryId,
                LibraryResultCallback resultCb,
                NfRequestType request = NfRequestType::VisibleLibraryTree);
        void setLibraryTreeUpdatedCallback(LibraryTreeUpdatedCallback cb);
        bool setImageFavorite(int64_t libraryId,
                              const NfPhotoId& photoId,
                              bool favorite = true);
        bool setImageRating(int64_t libraryId,
                            const NfPhotoId& photoId,
                            int rating);

private:
        NfScheduler* m_backgroundScheduler;
        NfScheduler* m_foregroundScheduler;
        NfUserTaskManager* m_userTaskManager;
        NfDatabase* m_db;
        std::mutex m_mutex;
        LibraryTreeUpdatedCallback m_libraryTreeUpdatedCb;
};

#endif // NF_LIBRARY_MANAGER_H

} // namespace NfCore
