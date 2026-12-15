/**
 * File name: NfArchiveProjectTaskData.h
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

#ifndef NF_ARCHIVE_PROJECT_TASK_DATA_H
#define NF_ARCHIVE_PROJECT_TASK_DATA_H

#include <cstdint>
#include <filesystem>

namespace NfCore {

struct NfArchiveProjectOptions {
        enum class Mode {
                InPlace,
                Move
        };

        int64_t libraryId{-1};
        bool deleteRejectedPhotos{false};
        Mode mode{Mode::InPlace};
        // This is the custom project archive path.
        std::filesystem::path customProjectPath;

        bool operator==(const NfArchiveProjectOptions&) const = default;
};

struct NfArchiveProjectTaskData {
        enum class Status {
                Archiving,
                Completed,
                Failed,
                Cancelled
        };

        std::filesystem::path sourceFolder;
        uint64_t photosToArchive{0};
        uint64_t photoRejected{0};
        uint64_t photoArchived{0};
        uint64_t failedPhotos{0};
        Status status{Status::Archiving};

        bool operator==(const NfArchiveProjectTaskData&) const = default;
};

} // namespace NfCore

#endif // NF_ARCHIVE_PROJECT_TASK_DATA_H
