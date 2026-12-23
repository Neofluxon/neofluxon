/**
 * File name: NfDatabase.h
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

#include "NfDatabase.h"
#include "NfSourceRecords.h"
#include "NfLibraryRepresentation.h"
#include "NfFileUtils.h"
#include "NfLogger.h"
#include "metadata/NfPhotoMetadata.h"

#include <algorithm>
#include "NfLibraryQuery.h"

#include <bit>
#include <cctype>
#include <iostream>
#include <chrono>
#include <string_view>
#include <utility>

namespace NfCore {

namespace {
std::chrono::system_clock::time_point
sqliteColumnTimePoint(sqlite3_stmt* stmt, int index)
{
        if (sqlite3_column_type(stmt, index) == SQLITE_NULL)
        return {};

        using time_point = std::chrono::system_clock::time_point;
        const auto timestamp = sqlite3_column_int64(stmt, index);
        return time_point{std::chrono::seconds{timestamp}};
}

std::vector<std::string> splitKeywords(std::string_view input)
{
        std::vector<std::string> result;
        std::size_t start = 0;
        while (start < input.size()) {
                const auto separator = input.find(',', start);
                const auto end = separator == std::string_view::npos
                        ? input.size()
                        : separator;
                auto first = input.data() + start;
                auto last = input.data() + end;
                while (first != last
                       && std::isspace(static_cast<unsigned char>(*first)))
                        ++first;
                while (last != first
                       && std::isspace(static_cast<unsigned char>(last[-1])))
                        --last;
                if (first != last)
                        result.emplace_back(first, last);
                if (separator == std::string_view::npos)
                        break;
                start = separator + 1;
        }
        return result;
}

} // namespace

NfDatabase::Transaction::Transaction(NfDatabase* db,
                                            Mode mode)
        : m_db{db->m_db}
        , m_mode{mode}
        , m_lock{db->m_mutex}
{
        if (m_mode == Mode::Transaction)
                sqlite3_exec(m_db, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);
}

NfDatabase::Transaction::~Transaction()
{
        if (m_mode == Mode::Transaction && !m_committed)
                sqlite3_exec(m_db, "ROLLBACK;", nullptr, nullptr, nullptr);
}

void NfDatabase::Transaction::commit()
{
        if (m_mode != Mode::Transaction)
                return;

        if (!m_committed) {
                sqlite3_exec(m_db, "COMMIT;", nullptr, nullptr, nullptr);
                m_committed = true;
        }
}

NfDatabase::NfDatabase(const std::filesystem::path& dbPath)
        : m_dbPath{dbPath}
{
}

NfDatabase::~NfDatabase()
{
        close();
}

bool NfDatabase::initialize()
{
        NF_LOG_DEBUG("called");

        try {
                if (!open()) {
                        NF_LOG_ERROR("Unable to open library database: "
                                     << NfFileUtils::pathToUtf8(m_dbPath));
                        return false;
                }

                if (!initializeSchema()) {
                        NF_LOG_ERROR("Unable to initialize library database schema: "
                                     << NfFileUtils::pathToUtf8(m_dbPath));
                        return false;
                }

                NF_LOG_DEBUG("Database created: "
                             << NfFileUtils::pathToUtf8(m_dbPath));
        } catch (const std::exception& exception) {
                NF_LOG_ERROR("Unable to initialize library database: "
                             << exception.what());
                return false;
        }

        return true;
}


const std::filesystem::path& NfDatabase::path() const
{
        return m_dbPath;
}

bool NfDatabase::open()
{
        const auto dbPath = NfFileUtils::pathToUtf8(m_dbPath);
        if (sqlite3_open(dbPath.c_str(), &m_db) == SQLITE_OK)
                return true;

        NF_LOG_ERROR(m_db ? sqlite3_errmsg(m_db) : "SQLite failed to allocate a database handle");
        close();
        return false;
}

void NfDatabase::close()
{
        if (m_db) {
                sqlite3_close(m_db);
                m_db = nullptr;
        }
}

bool NfDatabase::initializeSchema()
{
        if (!m_db) {
                NF_LOG_ERROR("database is not open");
                return false;
        }

        const char* sql = R"(
        PRAGMA journal_mode = WAL;
        PRAGMA synchronous = NORMAL;
        PRAGMA foreign_keys = ON;

        CREATE TABLE IF NOT EXISTS libraries (
            id      INTEGER PRIMARY KEY AUTOINCREMENT,
            name    TEXT NOT NULL UNIQUE
        );

        INSERT OR IGNORE INTO libraries (name)
        VALUES ('Default Library');

        CREATE TABLE IF NOT EXISTS folders (
            id      INTEGER PRIMARY KEY AUTOINCREMENT,
            path    TEXT NOT NULL UNIQUE
        );

        CREATE TABLE IF NOT EXISTS library_folders (
            library_id  INTEGER NOT NULL,
            folder_id   INTEGER NOT NULL,

            PRIMARY KEY (library_id, folder_id),
            FOREIGN KEY (library_id) REFERENCES libraries(id) ON DELETE CASCADE,
            FOREIGN KEY (folder_id) REFERENCES folders(id) ON DELETE CASCADE
        );

        CREATE TABLE IF NOT EXISTS cameras (
            id      INTEGER PRIMARY KEY AUTOINCREMENT,
            maker   TEXT NOT NULL,
            model   TEXT NOT NULL,

            UNIQUE (maker, model)
        );

        CREATE TABLE IF NOT EXISTS lenses (
            id      INTEGER PRIMARY KEY AUTOINCREMENT,
            name    TEXT NOT NULL UNIQUE
        );

        CREATE TABLE IF NOT EXISTS images (
            id                  INTEGER PRIMARY KEY AUTOINCREMENT,
            photo_id           INTEGER NOT NULL UNIQUE CHECK (photo_id <> 0),
            folder_id           INTEGER NOT NULL,
            file_name           TEXT NOT NULL,
            file_size           INTEGER NOT NULL CHECK (file_size >= 0),
            format              INTEGER NOT NULL,
            orientation         INTEGER CHECK (orientation BETWEEN 1 AND 8),
            favorite            INTEGER NOT NULL DEFAULT 0 CHECK (favorite IN (0, 1)),
            rating              INTEGER CHECK (rating BETWEEN 0 AND 5),
            lens_id             INTEGER,
            camera_id           INTEGER,
            datetime_taken      INTEGER,
            datetime_modified   INTEGER,
            datetime_imported   INTEGER,

            FOREIGN KEY (folder_id) REFERENCES folders(id)
                ON DELETE RESTRICT,
            FOREIGN KEY (camera_id) REFERENCES cameras(id)
                ON DELETE SET NULL,
            FOREIGN KEY (lens_id) REFERENCES lenses(id)
                ON DELETE SET NULL,

           UNIQUE (folder_id, file_name)
       );

       CREATE TABLE IF NOT EXISTS image_iptc (
           image_id    INTEGER PRIMARY KEY,
           title       TEXT,
           creator     TEXT,
           copyright   TEXT,
           caption     TEXT,

           FOREIGN KEY (image_id) REFERENCES images(id)
               ON DELETE CASCADE
       );

       CREATE TABLE IF NOT EXISTS keywords (
           id          INTEGER PRIMARY KEY AUTOINCREMENT,
           name        TEXT NOT NULL,
           parent_id   INTEGER,

           FOREIGN KEY (parent_id) REFERENCES keywords(id)
               ON DELETE RESTRICT
       );

       CREATE UNIQUE INDEX IF NOT EXISTS idx_keywords_root_name
           ON keywords(name COLLATE NOCASE)
           WHERE parent_id IS NULL;

       CREATE UNIQUE INDEX IF NOT EXISTS idx_keywords_child_name
           ON keywords(parent_id, name COLLATE NOCASE)
           WHERE parent_id IS NOT NULL;

       CREATE INDEX IF NOT EXISTS idx_keywords_parent_id
           ON keywords(parent_id);

       CREATE TABLE IF NOT EXISTS image_keywords (
           image_id    INTEGER NOT NULL,
           keyword_id  INTEGER NOT NULL,

           PRIMARY KEY (image_id, keyword_id),

           FOREIGN KEY (image_id) REFERENCES images(id)
               ON DELETE CASCADE,

           FOREIGN KEY (keyword_id) REFERENCES keywords(id)
               ON DELETE CASCADE
       );

       CREATE INDEX IF NOT EXISTS idx_image_keywords_keyword_id
           ON image_keywords(keyword_id);

       CREATE TABLE IF NOT EXISTS library_images (
            library_id  INTEGER NOT NULL,
            image_id    INTEGER NOT NULL,

            PRIMARY KEY (library_id, image_id),
            FOREIGN KEY (library_id) REFERENCES libraries(id) ON DELETE CASCADE,
            FOREIGN KEY (image_id) REFERENCES images(id) ON DELETE CASCADE
       );

       CREATE TABLE IF NOT EXISTS projects (
            id               INTEGER PRIMARY KEY AUTOINCREMENT,
            name             TEXT NOT NULL UNIQUE,
            description      TEXT,
            path             TEXT NOT NULL UNIQUE,
            status           INTEGER NOT NULL DEFAULT 0 CHECK (status IN (0, 1, 2)),
            creation_date    INTEGER NOT NULL DEFAULT (unixepoch()),
            modified_date    INTEGER NOT NULL DEFAULT (unixepoch()),
            archived_date    INTEGER
       );

       CREATE TABLE IF NOT EXISTS project_images (
            project_id  INTEGER NOT NULL,
            image_id  INTEGER NOT NULL,
            pick_status INTEGER NOT NULL DEFAULT 0
                 CHECK (pick_status IN (-1, 0, 1)),

            PRIMARY KEY (project_id, image_id),
            FOREIGN KEY (project_id) REFERENCES projects(id) ON DELETE CASCADE,
            FOREIGN KEY (image_id) REFERENCES images(id) ON DELETE CASCADE
       );

       CREATE INDEX IF NOT EXISTS idx_project_images_image_id
           ON project_images(image_id);

       CREATE INDEX IF NOT EXISTS idx_project_images_project_pick
           ON project_images(project_id, pick_status);

       CREATE INDEX IF NOT EXISTS idx_images_camera_id
           ON images(camera_id);

       CREATE INDEX IF NOT EXISTS idx_images_lens_id
           ON images(lens_id);

       CREATE INDEX IF NOT EXISTS idx_images_folder_datetime
           ON images(folder_id, datetime_taken);

       CREATE INDEX IF NOT EXISTS idx_library_folders_folder_id
           ON library_folders(folder_id);

       CREATE INDEX IF NOT EXISTS idx_library_images_image_id
           ON library_images(image_id);
       )";

       char* sqliteError = nullptr;
       const auto result = sqlite3_exec(m_db, sql, nullptr, nullptr, &sqliteError);
       if (result != SQLITE_OK) {
               NF_LOG_ERROR(sqliteError ? sqliteError : sqlite3_errmsg(m_db));
               sqlite3_free(sqliteError);
               return false;
       }
       sqlite3_free(sqliteError);

       bool hasTitleColumn = false;
       sqlite3_stmt* columnStmt = nullptr;
       if (sqlite3_prepare_v2(m_db, "PRAGMA table_info(image_iptc);",
                              -1, &columnStmt, nullptr) != SQLITE_OK) {
               NF_LOG_ERROR("can't inspect IPTC metadata schema: "
                            << sqlite3_errmsg(m_db));
               return false;
       }
       while (sqlite3_step(columnStmt) == SQLITE_ROW) {
               const auto* name = reinterpret_cast<const char*>(
                       sqlite3_column_text(columnStmt, 1));
               if (name && std::string_view{name} == "title") {
                       hasTitleColumn = true;
                       break;
               }
       }
       sqlite3_finalize(columnStmt);
       if (!hasTitleColumn) {
               char* migrationError = nullptr;
               const auto migrationResult = sqlite3_exec(
                       m_db,
                       "ALTER TABLE image_iptc ADD COLUMN title TEXT;",
                       nullptr, nullptr, &migrationError);
               if (migrationResult != SQLITE_OK) {
                       NF_LOG_ERROR(migrationError
                                    ? migrationError : sqlite3_errmsg(m_db));
                       sqlite3_free(migrationError);
                       return false;
               }
               sqlite3_free(migrationError);
       }

       return true;
}

int64_t NfDatabase::addLibrary(const std::string_view name)
{
        const char* sql = R"(
        INSERT INTO libraries (name)
        VALUES (?)
        ON CONFLICT(name) DO UPDATE SET name = excluded.name;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return -1;

        sqlite3_bind_text(stmt, 1, name.data(),
                          static_cast<int>(name.size()),
                          SQLITE_TRANSIENT);

        int64_t libraryId = -1;
        if (sqlite3_step(stmt) == SQLITE_DONE)
                libraryId = static_cast<int64_t>(sqlite3_last_insert_rowid(m_db));

        sqlite3_finalize(stmt);

        return libraryId;
}

bool NfDatabase::updateLibrary(int64_t id, std::string_view name)
{
        const char* sql = "UPDATE libraries SET name = ? WHERE id = ?;";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return false;

        auto result = sqlite3_bind_text(stmt, 1, name.data(),
                                        static_cast<int>(name.size()),
                                        SQLITE_TRANSIENT);
        if (result == SQLITE_OK)
                result = sqlite3_bind_int64(stmt, 2, static_cast<sqlite3_int64>(id));
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);

        const bool updated = result == SQLITE_DONE && sqlite3_changes(m_db) == 1;
        sqlite3_finalize(stmt);
        return updated;
}

bool NfDatabase::removeLibrary(int64_t id)
{
        // Deleting the library cascades to its folder and image memberships.
        sqlite3_stmt* stmt = nullptr;
        const char* removeLibrarySql =
                "DELETE FROM libraries WHERE id = ?;";

        if (sqlite3_prepare_v2(m_db, removeLibrarySql, -1, &stmt, nullptr) != SQLITE_OK)
                return false;

        int result = sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(id));
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);
        const bool libraryRemoved =
                result == SQLITE_DONE && sqlite3_changes(m_db) > 0;
        sqlite3_finalize(stmt);
        if (!libraryRemoved)
                return false;

        const char* removeOrphanImagesSql = R"(
        DELETE FROM images
        WHERE NOT EXISTS (
            SELECT 1 FROM library_images
            WHERE library_images.image_id = images.id
        )
        AND NOT EXISTS (
            SELECT 1 FROM project_images
            WHERE project_images.image_id = images.id
        );)";
        if (sqlite3_exec(m_db, removeOrphanImagesSql, nullptr, nullptr, nullptr)
            != SQLITE_OK)
                return false;

        const char* removeOrphanFoldersSql = R"(
        DELETE FROM folders
        WHERE NOT EXISTS (
            SELECT 1
            FROM library_folders
            WHERE library_folders.folder_id = folders.id
        )
        AND NOT EXISTS (
            SELECT 1 FROM images WHERE images.folder_id = folders.id
        );)";

        return sqlite3_exec(m_db, removeOrphanFoldersSql, nullptr, nullptr, nullptr)
                == SQLITE_OK;
}

bool NfDatabase::libraryExists(int64_t id) const
{
        const char* sql = R"(
        SELECT 1
        FROM libraries
        WHERE id = ?
        LIMIT 1;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return false;

        sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(id));

        bool exists = false;

        if (sqlite3_step(stmt) == SQLITE_ROW)
                exists = true;

        sqlite3_finalize(stmt);

        return exists;
}

std::vector<int64_t>
NfDatabase::libraryIds() const
{
        std::vector<int64_t> ids;

        const char* sql = "SELECT id FROM libraries ORDER BY name;";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return ids;

        while (sqlite3_step(stmt) == SQLITE_ROW)
                ids.push_back(static_cast<int64_t>(sqlite3_column_int64(stmt, 0)));

        sqlite3_finalize(stmt);

        return ids;
}

std::unique_ptr<NfLibraryEntry>
NfDatabase::library(int64_t id) const
{
        const char* sql = R"(
        SELECT id, name
        FROM libraries
        WHERE id = ?;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return nullptr;

        sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(id));

        std::unique_ptr<NfLibraryEntry> library;

        if (sqlite3_step(stmt) == SQLITE_ROW) {
                library = std::make_unique<NfLibraryEntry>();
                library->id =
                        static_cast<int64_t>(
                                sqlite3_column_int64(stmt, 0));

                if (const auto* text =
                    reinterpret_cast<const char*>(
                            sqlite3_column_text(stmt, 1))) {
                        library->name = text;
                }
        }

        sqlite3_finalize(stmt);

        return library;
}

std::unique_ptr<NfLibraryEntry>
NfDatabase::library(std::string_view name) const
{
        const char* sql = R"(
        SELECT id, name
        FROM libraries
        WHERE name = ?;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return nullptr;

        sqlite3_bind_text(stmt, 1,
                          name.data(),
                          static_cast<int>(name.size()),
                          SQLITE_TRANSIENT);

        std::unique_ptr<NfLibraryEntry> library;

        if (sqlite3_step(stmt) == SQLITE_ROW) {
                library = std::make_unique<NfLibraryEntry>();
                library->id =
                        static_cast<int64_t>(
                                sqlite3_column_int64(stmt, 0));

                if (const auto* text =
                    reinterpret_cast<const char*>(
                            sqlite3_column_text(stmt, 1))) {
                        library->name = text;
                }
        }

        sqlite3_finalize(stmt);

        return library;
}

std::vector<NfLibraryEntry>
NfDatabase::libraries() const
{
        std::vector<NfLibraryEntry> libraries;

        const char* sql = R"(
        SELECT id, name
        FROM libraries
        ORDER BY name;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return libraries;

        while (sqlite3_step(stmt) == SQLITE_ROW) {
                NfLibraryEntry library;

                library.id =
                        static_cast<int64_t>(
                                sqlite3_column_int64(stmt, 0));

                if (const auto* text =
                    reinterpret_cast<const char*>(
                            sqlite3_column_text(stmt, 1))) {
                        library.name = text;
                }

                libraries.push_back(std::move(library));
        }

        sqlite3_finalize(stmt);

        return libraries;
}

int64_t NfDatabase::addFolder(const std::filesystem::path& path,
                              int64_t libraryId)
{
        const std::string pathStr = NfFileUtils::pathToUtf8(path);

        sqlite3_stmt* stmt = nullptr;
        const char* sql = R"(INSERT INTO folders (path) VALUES (?)
                            ON CONFLICT(path) DO UPDATE SET path = excluded.path
                            RETURNING id;)";
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return -1;

        sqlite3_bind_text(stmt, 1,
                          pathStr.c_str(),
                          -1,
                          SQLITE_TRANSIENT);

        int64_t id = -1;
        if (sqlite3_step(stmt) == SQLITE_ROW)
                id = sqlite3_column_int64(stmt, 0);

        sqlite3_finalize(stmt);

        if (id < 0)
                return -1;

        if (libraryId < 0)
                return id;

        const char* associateSql = R"(INSERT OR IGNORE INTO library_folders
                                     (library_id, folder_id) VALUES (?, ?);)";
        if (sqlite3_prepare_v2(m_db, associateSql, -1, &stmt, nullptr) != SQLITE_OK)
                return -1;

        sqlite3_bind_int64(stmt, 1, libraryId);
        sqlite3_bind_int64(stmt, 2, id);
        const auto associateResult = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (associateResult != SQLITE_DONE)
                return -1;

        return id;
}

int64_t NfDatabase::addImage(uint64_t photo_id,
                             int64_t folderId,
                             const std::string& fileName,
                             NfPhoto::PhotoFormat format,
                             std::uintmax_t sizeOnDisk,
                             int64_t timestamp,
                             int64_t cameraId,
                             int64_t lensId,
                             bool favorite,
                             int rating,
                             int64_t libraryId)
{
        NF_LOG_DEBUG("photo_id: " << photo_id
                     << "folderId: " << folderId
                     << ", format: " << static_cast<int>(format)
                     << ", size: " << sizeOnDisk
                     << ", timestamp: " << timestamp
                     << ", cameraId: " << cameraId
                     << ", lensId: " << lensId
                     << ", fileName: " << fileName);

        const char* sql = R"(
        INSERT INTO images (photo_id,
                            folder_id,
                            file_name,
                            file_size,
                            format,
                            datetime_taken,
                            camera_id, lens_id,
                            favorite,
                            rating)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        ON CONFLICT(photo_id) DO NOTHING
        RETURNING id;)";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare sql statement");
                return -1;
        }

        sqlite3_int64 index = 1;
        sqlite3_bind_int64(stmt, index++, static_cast<int64_t>(photo_id));
        sqlite3_bind_int64(stmt, index++, folderId);
        sqlite3_bind_text(stmt,  index++, fileName.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(stmt, index++, static_cast<int64_t>(sizeOnDisk));
        sqlite3_bind_int64(stmt, index++, static_cast<int64_t>(format));
        sqlite3_bind_int64(stmt, index++, timestamp);

        if (cameraId > 0)
                sqlite3_bind_int64(stmt, index++, cameraId);
        else
                sqlite3_bind_null(stmt, index++);

        if (lensId > 0)
                sqlite3_bind_int64(stmt, index++, lensId);
        else
                sqlite3_bind_null(stmt, index++);
        sqlite3_bind_int(stmt, index++, favorite ? 1 : 0);
        sqlite3_bind_int(stmt, index++, std::clamp(rating, 0, 5));

        const auto insertResult = sqlite3_step(stmt);
        auto imageId = insertResult == SQLITE_ROW
                ? sqlite3_column_int64(stmt, 0)
                : -1;
        sqlite3_finalize(stmt);

        if (insertResult != SQLITE_ROW && insertResult != SQLITE_DONE) {
                NF_LOG_ERROR("can't insert image: " << sqlite3_errmsg(m_db));
                return -1;
        }

        if (imageId < 0) {
                constexpr auto selectSql = R"(
                    SELECT id FROM images
                    WHERE photo_id = ? AND folder_id = ? AND file_name = ?
                    LIMIT 1;
                )";
                if (sqlite3_prepare_v2(m_db, selectSql, -1, &stmt, nullptr) != SQLITE_OK) {
                        NF_LOG_ERROR("can't prepare existing image lookup: "
                                     << sqlite3_errmsg(m_db));
                        return -1;
                }

                sqlite3_bind_int64(stmt, 1, static_cast<int64_t>(photo_id));
                sqlite3_bind_int64(stmt, 2, folderId);
                sqlite3_bind_text(stmt, 3, fileName.c_str(), -1, SQLITE_TRANSIENT);
                const auto selectResult = sqlite3_step(stmt);
                imageId = selectResult == SQLITE_ROW
                        ? sqlite3_column_int64(stmt, 0)
                        : -1;
                if (selectResult != SQLITE_ROW && selectResult != SQLITE_DONE) {
                        NF_LOG_ERROR("can't find existing image: "
                                     << sqlite3_errmsg(m_db));
                }
                sqlite3_finalize(stmt);
        }

        if (imageId < 0)
                return -1;

        if (libraryId > 0) {
                constexpr auto associateSql = R"(
                    INSERT OR IGNORE INTO library_images (library_id, image_id)
                    VALUES (?, ?);
                )";
                if (sqlite3_prepare_v2(m_db, associateSql, -1, &stmt, nullptr) != SQLITE_OK) {
                        NF_LOG_ERROR("can't prepare library image association: "
                                     << sqlite3_errmsg(m_db));
                        return -1;
                }

                const auto associateResult =
                        sqlite3_bind_int64(stmt, 1, libraryId) == SQLITE_OK
                        && sqlite3_bind_int64(stmt, 2, imageId) == SQLITE_OK
                        ? sqlite3_step(stmt)
                        : SQLITE_ERROR;
                sqlite3_finalize(stmt);
                if (associateResult != SQLITE_DONE) {
                        NF_LOG_ERROR("can't associate image with library: "
                                     << sqlite3_errmsg(m_db));
                        return -1;
                }
        }

        return imageId;
}

bool NfDatabase::getKeywordEntries(
        std::vector<NfKeywordEntry>& entries) const
{
        if (!m_db)
                return false;

        constexpr auto sql = R"(
            SELECT keyword.id,
                   keyword.name,
                   COALESCE(keyword.parent_id, -1),
                   COUNT(DISTINCT image_keyword.image_id)
            FROM keywords AS keyword
            LEFT JOIN image_keywords AS image_keyword
              ON image_keyword.keyword_id = keyword.id
            GROUP BY keyword.id
            ORDER BY keyword.parent_id IS NOT NULL,
                     keyword.parent_id,
                     keyword.name COLLATE NOCASE;
        )";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't query keyword hierarchy: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        std::vector<NfKeywordEntry> result;
        int stepResult = SQLITE_OK;
        while ((stepResult = sqlite3_step(stmt)) == SQLITE_ROW) {
                const auto* name = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, 1));
                result.push_back({
                        .id = sqlite3_column_int64(stmt, 0),
                        .name = name ? name : "",
                        .parentId = sqlite3_column_int64(stmt, 2),
                        .photoCount = sqlite3_column_int64(stmt, 3)
                });
        }
        sqlite3_finalize(stmt);
        if (stepResult != SQLITE_DONE) {
                NF_LOG_ERROR("can't load keyword hierarchy: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        entries = std::move(result);
        return true;
}

bool NfDatabase::getImageKeywordIds(
        std::uint64_t photoId,
        std::vector<int64_t>& keywordIds) const
{
        if (!m_db || photoId == 0)
                return false;

        constexpr auto sql = R"(
            SELECT image_keyword.keyword_id
            FROM image_keywords AS image_keyword
            JOIN images AS image ON image.id = image_keyword.image_id
            WHERE image.photo_id = ?
            ORDER BY image_keyword.keyword_id;
        )";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't query image keywords: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        auto result = sqlite3_bind_int64(
                stmt, 1, static_cast<sqlite3_int64>(photoId));
        std::vector<int64_t> ids;
        if (result == SQLITE_OK) {
                while ((result = sqlite3_step(stmt)) == SQLITE_ROW)
                        ids.push_back(sqlite3_column_int64(stmt, 0));
        }
        sqlite3_finalize(stmt);
        if (result != SQLITE_DONE) {
                NF_LOG_ERROR("can't load image keywords: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        keywordIds = std::move(ids);
        return true;
}

bool NfDatabase::setImageKeyword(std::uint64_t photoId,
                                int64_t keywordId,
                                bool assigned)
{
        if (!m_db || photoId == 0 || keywordId <= 0)
                return false;

        constexpr auto imageSql = "SELECT id FROM images WHERE photo_id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, imageSql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare image keyword lookup: "
                             << sqlite3_errmsg(m_db));
                return false;
        }
        auto result = sqlite3_bind_int64(
                stmt, 1, static_cast<sqlite3_int64>(photoId));
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);
        if (result != SQLITE_ROW) {
                NF_LOG_ERROR("can't find image for keyword assignment");
                sqlite3_finalize(stmt);
                return false;
        }
        const auto imageId = sqlite3_column_int64(stmt, 0);
        sqlite3_finalize(stmt);

        constexpr auto insertSql =
                "INSERT OR IGNORE INTO image_keywords (image_id, keyword_id) "
                "VALUES (?, ?);";
        constexpr auto deleteSql =
                "DELETE FROM image_keywords WHERE image_id = ? AND keyword_id = ?;";
        if (sqlite3_prepare_v2(m_db, assigned ? insertSql : deleteSql, -1,
                               &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare image keyword update: "
                             << sqlite3_errmsg(m_db));
                return false;
        }
        result = sqlite3_bind_int64(stmt, 1, imageId);
        if (result == SQLITE_OK)
                result = sqlite3_bind_int64(stmt, 2, keywordId);
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);
        const bool updated = result == SQLITE_DONE;
        if (!updated)
                NF_LOG_ERROR("can't update image keyword assignment: "
                             << sqlite3_errmsg(m_db));
        sqlite3_finalize(stmt);
        return updated;
}

std::optional<int64_t> NfDatabase::findKeyword(
        std::string_view name,
        int64_t parentId) const
{
        if (!m_db || name.empty())
                return std::nullopt;

        const auto sql = parentId < 0
                ? "SELECT id FROM keywords "
                  "WHERE parent_id IS NULL AND name = ? COLLATE NOCASE LIMIT 1;"
                : "SELECT id FROM keywords "
                  "WHERE parent_id = ? AND name = ? COLLATE NOCASE LIMIT 1;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare keyword lookup: "
                             << sqlite3_errmsg(m_db));
                return std::nullopt;
        }

        const auto bindResult = parentId < 0
                ? sqlite3_bind_text(stmt, 1, name.data(),
                                    static_cast<int>(name.size()), SQLITE_TRANSIENT)
                : (sqlite3_bind_int64(stmt, 1, parentId) == SQLITE_OK
                   ? sqlite3_bind_text(stmt, 2, name.data(),
                                       static_cast<int>(name.size()), SQLITE_TRANSIENT)
                   : SQLITE_ERROR);
        if (bindResult != SQLITE_OK) {
                NF_LOG_ERROR("can't bind keyword lookup: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return std::nullopt;
        }

        const auto result = sqlite3_step(stmt);
        std::optional<int64_t> keywordId;
        if (result == SQLITE_ROW)
                keywordId = sqlite3_column_int64(stmt, 0);
        else if (result != SQLITE_DONE)
                NF_LOG_ERROR("can't find keyword: " << sqlite3_errmsg(m_db));
        sqlite3_finalize(stmt);
        return keywordId;
}

int64_t NfDatabase::addKeyword(std::string_view name, int64_t parentId)
{
        if (!m_db || name.empty())
                return -1;

        constexpr auto sql =
                "INSERT INTO keywords (name, parent_id) VALUES (?, ?);";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare keyword insertion: "
                             << sqlite3_errmsg(m_db));
                return -1;
        }

        auto result = sqlite3_bind_text(stmt, 1, name.data(),
                                        static_cast<int>(name.size()),
                                        SQLITE_TRANSIENT);
        if (result == SQLITE_OK)
                result = parentId < 0
                        ? sqlite3_bind_null(stmt, 2)
                        : sqlite3_bind_int64(stmt, 2, parentId);
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);
        const auto keywordId = result == SQLITE_DONE
                ? sqlite3_last_insert_rowid(m_db) : -1;
        if (result != SQLITE_DONE)
                NF_LOG_ERROR("can't add keyword: " << sqlite3_errmsg(m_db));
        sqlite3_finalize(stmt);
        return keywordId;
}

bool NfDatabase::renameKeyword(int64_t keywordId, std::string_view name)
{
        if (!m_db || keywordId <= 0 || name.empty())
                return false;

        constexpr auto sql = "UPDATE keywords SET name = ? WHERE id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare keyword rename: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        auto result = sqlite3_bind_text(stmt, 1, name.data(),
                                        static_cast<int>(name.size()),
                                        SQLITE_TRANSIENT);
        if (result == SQLITE_OK)
                result = sqlite3_bind_int64(stmt, 2, keywordId);
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);
        const bool renamed = result == SQLITE_DONE
                && sqlite3_changes(m_db) > 0;
        if (!renamed)
                NF_LOG_ERROR("can't rename keyword: " << sqlite3_errmsg(m_db));
        sqlite3_finalize(stmt);
        return renamed;
}

bool NfDatabase::moveKeyword(int64_t keywordId, int64_t parentId)
{
        if (!m_db || keywordId <= 0 || parentId == keywordId)
                return false;

        constexpr auto sql =
                "UPDATE keywords SET parent_id = ? WHERE id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare keyword move: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        auto result = parentId < 0
                ? sqlite3_bind_null(stmt, 1)
                : sqlite3_bind_int64(stmt, 1, parentId);
        if (result == SQLITE_OK)
                result = sqlite3_bind_int64(stmt, 2, keywordId);
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);
        const bool moved = result == SQLITE_DONE
                && sqlite3_changes(m_db) > 0;
        if (!moved)
                NF_LOG_ERROR("can't move keyword: " << sqlite3_errmsg(m_db));
        sqlite3_finalize(stmt);
        return moved;
}

bool NfDatabase::deleteKeyword(int64_t keywordId)
{
        if (!m_db || keywordId <= 0)
                return false;

        constexpr auto sql = "DELETE FROM keywords WHERE id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare keyword removal: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        auto result = sqlite3_bind_int64(stmt, 1, keywordId);
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);
        const bool removed = result == SQLITE_DONE
                && sqlite3_changes(m_db) > 0;
        if (!removed)
                NF_LOG_ERROR("can't remove keyword: " << sqlite3_errmsg(m_db));
        sqlite3_finalize(stmt);
        return removed;
}

bool NfDatabase::saveImageIptcMetadata(
        std::uint64_t photoId,
        const NfPhotoMetadata& metadata,
        bool overwriteExisting,
        bool replaceKeywords)
{
        if (!m_db || photoId == 0) {
                NF_LOG_ERROR("cannot save IPTC metadata for an invalid photo");
                return false;
        }

        sqlite3_stmt* stmt = nullptr;
        constexpr auto imageIdSql = "SELECT id FROM images WHERE photo_id = ?;";
        if (sqlite3_prepare_v2(m_db, imageIdSql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare IPTC image lookup: "
                             << sqlite3_errmsg(m_db));
                return false;
        }
        if (sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(photoId))
            != SQLITE_OK
            || sqlite3_step(stmt) != SQLITE_ROW) {
                NF_LOG_ERROR("can't find image for IPTC metadata: " << photoId);
                sqlite3_finalize(stmt);
                return false;
        }
        const auto imageId = sqlite3_column_int64(stmt, 0);
        sqlite3_finalize(stmt);

        const bool hasDescriptiveMetadata =
                !metadata.title.empty()
                || !metadata.author.empty()
                || !metadata.license.empty()
                || !metadata.description.empty();
        if (hasDescriptiveMetadata) {
                constexpr auto upsertIptcSql = R"(
                    INSERT INTO image_iptc
                        (image_id, title, creator, copyright, caption)
                    VALUES (?, ?, ?, ?, ?)
                    ON CONFLICT(image_id) DO UPDATE SET
                        title = CASE
                            WHEN excluded.title IS NULL THEN image_iptc.title
                            WHEN ? THEN excluded.title
                            ELSE COALESCE(image_iptc.title, excluded.title)
                        END,
                        creator = CASE
                            WHEN excluded.creator IS NULL THEN image_iptc.creator
                            WHEN ? THEN excluded.creator
                            ELSE COALESCE(image_iptc.creator, excluded.creator)
                        END,
                        copyright = CASE
                            WHEN excluded.copyright IS NULL THEN image_iptc.copyright
                            WHEN ? THEN excluded.copyright
                            ELSE COALESCE(image_iptc.copyright, excluded.copyright)
                        END,
                        caption = CASE
                            WHEN excluded.caption IS NULL THEN image_iptc.caption
                            WHEN ? THEN excluded.caption
                            ELSE COALESCE(image_iptc.caption, excluded.caption)
                        END;
                )";
                if (sqlite3_prepare_v2(m_db, upsertIptcSql, -1, &stmt, nullptr)
                    != SQLITE_OK) {
                        NF_LOG_ERROR("can't prepare IPTC metadata upsert: "
                                     << sqlite3_errmsg(m_db));
                        return false;
                }
                int index = 1;
                const auto bindText = [stmt, &index](
                                              const std::string& value) {
                        if (value.empty())
                                return sqlite3_bind_null(stmt, index++);
                        return sqlite3_bind_text(
                                stmt, index++, value.c_str(), -1, SQLITE_TRANSIENT);
                };
                int bindResult = sqlite3_bind_int64(stmt, index++, imageId);
                if (bindResult == SQLITE_OK)
                        bindResult = bindText(metadata.title);
                if (bindResult == SQLITE_OK)
                        bindResult = bindText(metadata.author);
                if (bindResult == SQLITE_OK)
                        bindResult = bindText(metadata.license);
                if (bindResult == SQLITE_OK)
                        bindResult = bindText(metadata.description);
                if (bindResult == SQLITE_OK)
                        bindResult = sqlite3_bind_int(
                                stmt, index++, overwriteExisting ? 1 : 0);
                if (bindResult == SQLITE_OK)
                        bindResult = sqlite3_bind_int(
                                stmt, index++, overwriteExisting ? 1 : 0);
                if (bindResult == SQLITE_OK)
                        bindResult = sqlite3_bind_int(
                                stmt, index++, overwriteExisting ? 1 : 0);
                if (bindResult == SQLITE_OK)
                        bindResult = sqlite3_bind_int(
                                stmt, index++, overwriteExisting ? 1 : 0);
                if (bindResult == SQLITE_OK)
                        bindResult = sqlite3_step(stmt);
                const bool saved = bindResult == SQLITE_DONE;
                if (!saved)
                        NF_LOG_ERROR("can't save IPTC metadata: "
                                     << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                if (!saved)
                        return false;
        }

        const auto keywords = splitKeywords(metadata.tags);
        if (replaceKeywords) {
                constexpr auto deleteKeywordsSql =
                        "DELETE FROM image_keywords WHERE image_id = ?;";
                if (sqlite3_prepare_v2(m_db, deleteKeywordsSql, -1,
                                       &stmt, nullptr) != SQLITE_OK) {
                        NF_LOG_ERROR("can't prepare existing keyword removal: "
                                     << sqlite3_errmsg(m_db));
                        return false;
                }
                auto result = sqlite3_bind_int64(stmt, 1, imageId);
                if (result == SQLITE_OK)
                        result = sqlite3_step(stmt);
                sqlite3_finalize(stmt);
                if (result != SQLITE_DONE) {
                        NF_LOG_ERROR("can't remove existing image keywords: "
                                     << sqlite3_errmsg(m_db));
                        return false;
                }
        }

        for (const auto& keyword : keywords) {
                constexpr auto insertKeywordSql =
                        "INSERT OR IGNORE INTO keywords (name, parent_id) "
                        "VALUES (?, NULL);";
                if (sqlite3_prepare_v2(m_db, insertKeywordSql, -1,
                                       &stmt, nullptr) != SQLITE_OK) {
                        NF_LOG_ERROR("can't prepare keyword insert: "
                                     << sqlite3_errmsg(m_db));
                        return false;
                }
                auto result = sqlite3_bind_text(
                        stmt, 1, keyword.c_str(), -1, SQLITE_TRANSIENT);
                if (result == SQLITE_OK)
                        result = sqlite3_step(stmt);
                sqlite3_finalize(stmt);
                if (result != SQLITE_DONE) {
                        NF_LOG_ERROR("can't save keyword: " << keyword);
                        return false;
                }

                constexpr auto findKeywordSql = R"(
                    SELECT id FROM keywords
                    WHERE parent_id IS NULL AND name = ? COLLATE NOCASE
                    LIMIT 1;
                )";
                if (sqlite3_prepare_v2(m_db, findKeywordSql, -1,
                                       &stmt, nullptr) != SQLITE_OK) {
                        NF_LOG_ERROR("can't prepare keyword lookup: "
                                     << sqlite3_errmsg(m_db));
                        return false;
                }
                result = sqlite3_bind_text(
                        stmt, 1, keyword.c_str(), -1, SQLITE_TRANSIENT);
                if (result == SQLITE_OK)
                        result = sqlite3_step(stmt);
                if (result != SQLITE_ROW) {
                        NF_LOG_ERROR("can't find saved keyword: " << keyword);
                        sqlite3_finalize(stmt);
                        return false;
                }
                const auto keywordId = sqlite3_column_int64(stmt, 0);
                sqlite3_finalize(stmt);

                constexpr auto associateKeywordSql =
                        "INSERT OR IGNORE INTO image_keywords "
                        "(image_id, keyword_id) VALUES (?, ?);";
                if (sqlite3_prepare_v2(m_db, associateKeywordSql, -1,
                                       &stmt, nullptr) != SQLITE_OK) {
                        NF_LOG_ERROR("can't prepare keyword association: "
                                     << sqlite3_errmsg(m_db));
                        return false;
                }
                result = sqlite3_bind_int64(stmt, 1, imageId);
                if (result == SQLITE_OK)
                        result = sqlite3_bind_int64(stmt, 2, keywordId);
                if (result == SQLITE_OK)
                        result = sqlite3_step(stmt);
                sqlite3_finalize(stmt);
                if (result != SQLITE_DONE) {
                        NF_LOG_ERROR("can't associate keyword with image: "
                                     << keyword);
                        return false;
                }
        }
        return true;
}

bool NfDatabase::getImageIptcMetadata(
        std::uint64_t photoId,
        NfPhotoMetadata& metadata) const
{
        if (!m_db || photoId == 0) {
                NF_LOG_ERROR("cannot load IPTC metadata for an invalid photo");
                return false;
        }

        constexpr auto sql = R"(
            SELECT
                image.rating,
                image.favorite,
                iptc.title,
                iptc.creator,
                iptc.copyright,
                iptc.caption,
                COALESCE((
                    SELECT GROUP_CONCAT(keyword.name, ', ')
                    FROM image_keywords AS image_keyword
                    JOIN keywords AS keyword
                      ON keyword.id = image_keyword.keyword_id
                    WHERE image_keyword.image_id = image.id
                ), '')
            FROM images AS image
            LEFT JOIN image_iptc AS iptc ON iptc.image_id = image.id
            WHERE image.photo_id = ?
            LIMIT 1;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare IPTC metadata lookup: "
                             << sqlite3_errmsg(m_db));
                return false;
        }
        if (sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(photoId))
            != SQLITE_OK) {
                NF_LOG_ERROR("can't bind IPTC metadata photo id: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return false;
        }

        const auto result = sqlite3_step(stmt);
        if (result != SQLITE_ROW) {
                if (result != SQLITE_DONE)
                        NF_LOG_ERROR("can't load IPTC metadata: "
                                     << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return false;
        }

        const auto readText = [stmt](int column) {
                const auto* value = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, column));
                return value ? std::string{value} : std::string{};
        };
        metadata.rating = sqlite3_column_int(stmt, 0);
        metadata.favorite = sqlite3_column_int(stmt, 1) != 0;
        metadata.title = readText(2);
        metadata.author = readText(3);
        metadata.license = readText(4);
        metadata.description = readText(5);
        metadata.tags = readText(6);

        sqlite3_finalize(stmt);
        return true;
}

bool NfDatabase::updateImageIptcMetadata(
        std::uint64_t photoId,
        const NfPhotoMetadata& metadata)
{
        if (!m_db || photoId == 0) {
                NF_LOG_ERROR("cannot update IPTC metadata for an invalid photo");
                return false;
        }

        sqlite3_stmt* stmt = nullptr;
        constexpr auto imageIdSql =
                "SELECT id FROM images WHERE photo_id = ? LIMIT 1;";
        if (sqlite3_prepare_v2(m_db, imageIdSql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare IPTC image lookup: "
                             << sqlite3_errmsg(m_db));
                return false;
        }
        auto result = sqlite3_bind_int64(
                stmt, 1, static_cast<sqlite3_int64>(photoId));
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);
        if (result == SQLITE_DONE) {
                sqlite3_finalize(stmt);
                return true;
        }
        if (result != SQLITE_ROW) {
                NF_LOG_ERROR("can't find image for IPTC metadata: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return false;
        }
        const auto imageId = sqlite3_column_int64(stmt, 0);
        sqlite3_finalize(stmt);

        constexpr auto upsertIptcSql = R"(
            INSERT INTO image_iptc
                (image_id, title, creator, copyright, caption)
            VALUES (?, ?, ?, ?, ?)
            ON CONFLICT(image_id) DO UPDATE SET
                title = excluded.title,
                creator = excluded.creator,
                copyright = excluded.copyright,
                caption = excluded.caption;
        )";
        if (sqlite3_prepare_v2(m_db, upsertIptcSql, -1, &stmt, nullptr)
            != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare IPTC metadata update: "
                             << sqlite3_errmsg(m_db));
                return false;
        }
        result = sqlite3_bind_int64(stmt, 1, imageId);
        if (result == SQLITE_OK)
                result = sqlite3_bind_text(
                        stmt, 2, metadata.title.c_str(), -1, SQLITE_TRANSIENT);
        if (result == SQLITE_OK)
                result = sqlite3_bind_text(
                        stmt, 3, metadata.author.c_str(), -1, SQLITE_TRANSIENT);
        if (result == SQLITE_OK)
                result = sqlite3_bind_text(
                        stmt, 4, metadata.license.c_str(), -1, SQLITE_TRANSIENT);
        if (result == SQLITE_OK)
                result = sqlite3_bind_text(
                        stmt, 5, metadata.description.c_str(), -1, SQLITE_TRANSIENT);
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);
        const bool saved = result == SQLITE_DONE;
        if (!saved)
                NF_LOG_ERROR("can't update IPTC metadata: " << sqlite3_errmsg(m_db));
        sqlite3_finalize(stmt);
        if (!saved)
                return false;

        if (!metadata.keywordsChanged)
                return true;

        constexpr auto deleteKeywordsSql =
                "DELETE FROM image_keywords WHERE image_id = ?;";
        if (sqlite3_prepare_v2(m_db, deleteKeywordsSql, -1, &stmt, nullptr)
            != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare image keyword replacement: "
                             << sqlite3_errmsg(m_db));
                return false;
        }
        result = sqlite3_bind_int64(stmt, 1, imageId);
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (result != SQLITE_DONE) {
                NF_LOG_ERROR("can't remove existing image keywords: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        for (const auto& keyword : splitKeywords(metadata.tags)) {
                constexpr auto insertKeywordSql =
                        "INSERT OR IGNORE INTO keywords (name, parent_id) "
                        "VALUES (?, NULL);";
                if (sqlite3_prepare_v2(m_db, insertKeywordSql, -1,
                                       &stmt, nullptr) != SQLITE_OK) {
                        NF_LOG_ERROR("can't prepare keyword insert: "
                                     << sqlite3_errmsg(m_db));
                        return false;
                }
                result = sqlite3_bind_text(
                        stmt, 1, keyword.c_str(), -1, SQLITE_TRANSIENT);
                if (result == SQLITE_OK)
                        result = sqlite3_step(stmt);
                sqlite3_finalize(stmt);
                if (result != SQLITE_DONE) {
                        NF_LOG_ERROR("can't save keyword: " << keyword);
                        return false;
                }

                constexpr auto findKeywordSql = R"(
                    SELECT id FROM keywords
                    WHERE parent_id IS NULL AND name = ? COLLATE NOCASE
                    LIMIT 1;
                )";
                if (sqlite3_prepare_v2(m_db, findKeywordSql, -1,
                                       &stmt, nullptr) != SQLITE_OK) {
                        NF_LOG_ERROR("can't prepare keyword lookup: "
                                     << sqlite3_errmsg(m_db));
                        return false;
                }
                result = sqlite3_bind_text(
                        stmt, 1, keyword.c_str(), -1, SQLITE_TRANSIENT);
                if (result == SQLITE_OK)
                        result = sqlite3_step(stmt);
                if (result != SQLITE_ROW) {
                        NF_LOG_ERROR("can't find saved keyword: " << keyword);
                        sqlite3_finalize(stmt);
                        return false;
                }
                const auto keywordId = sqlite3_column_int64(stmt, 0);
                sqlite3_finalize(stmt);

                constexpr auto associateKeywordSql =
                        "INSERT OR IGNORE INTO image_keywords "
                        "(image_id, keyword_id) VALUES (?, ?);";
                if (sqlite3_prepare_v2(m_db, associateKeywordSql, -1,
                                       &stmt, nullptr) != SQLITE_OK) {
                        NF_LOG_ERROR("can't prepare keyword association: "
                                     << sqlite3_errmsg(m_db));
                        return false;
                }
                result = sqlite3_bind_int64(stmt, 1, imageId);
                if (result == SQLITE_OK)
                        result = sqlite3_bind_int64(stmt, 2, keywordId);
                if (result == SQLITE_OK)
                        result = sqlite3_step(stmt);
                sqlite3_finalize(stmt);
                if (result != SQLITE_DONE) {
                        NF_LOG_ERROR("can't associate keyword with image: "
                                     << keyword);
                        return false;
                }
        }
        return true;
}

bool NfDatabase::relocatePhoto(const NfPhotoId& sourcePhotoId,
                               const NfPhoto& destinationPhoto)
{
        if (!m_db || !sourcePhotoId.isValid() || !destinationPhoto.isValid()) {
                NF_LOG_ERROR("invalid database or photo data for relocation");
                return false;
        }

        const auto location = photoLocation(sourcePhotoId);
        if (!location)
                return false;

        const auto destinationFolderId =
                addFolder(destinationPhoto.path().parent_path());
        if (destinationFolderId < 0) {
                const auto parentPath = destinationPhoto.path().parent_path();
                NF_LOG_ERROR("can't add destination photo folder: "
                             << NfFileUtils::pathToUtf8(parentPath));
                return false;
        }

        if (!updatePhotoLocation(location->imageId,
                                 sourcePhotoId,
                                 destinationPhoto.id(),
                                 destinationFolderId,
                                 destinationPhoto.name())) {
                return false;
        }

        if (!updateProjectsModifiedDate(location->imageId))
                return false;

        if (location->folderId != destinationFolderId
            && !removeFolderIfEmpty(location->folderId))
                return false;

        return true;
}

std::optional<NfDatabase::PhotoLocation>
NfDatabase::photoLocation(const NfPhotoId& photoId) const
{
        constexpr auto sql = R"(
            SELECT id, folder_id
            FROM images
            WHERE photo_id = ?
            LIMIT 1;
        )";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare photo lookup for relocation: "
                             << sqlite3_errmsg(m_db));
                return std::nullopt;
        }

        if (sqlite3_bind_int64(stmt, 1,
                               static_cast<sqlite3_int64>(photoId.value())) != SQLITE_OK) {
                NF_LOG_ERROR("can't bind photo id for relocation: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return std::nullopt;
        }

        const auto result = sqlite3_step(stmt);
        if (result != SQLITE_ROW) {
                NF_LOG_ERROR("source photo does not exist for relocation: "
                             << photoId.value());
                sqlite3_finalize(stmt);
                return std::nullopt;
        }

        const PhotoLocation location{
                .imageId = sqlite3_column_int64(stmt, 0),
                .folderId = sqlite3_column_int64(stmt, 1)
        };
        sqlite3_finalize(stmt);
        return location;
}

bool NfDatabase::updatePhotoLocation(int64_t imageId,
                                     const NfPhotoId& sourcePhotoId,
                                     const NfPhotoId& destinationPhotoId,
                                     int64_t destinationFolderId,
                                     const std::string& destinationFileName)
{
        constexpr auto sql = R"(
            UPDATE images
            SET photo_id = ?, folder_id = ?, file_name = ?
            WHERE id = ? AND photo_id = ?;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare photo relocation update: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        const auto bindResult =
                sqlite3_bind_int64(
                        stmt, 1,
                        static_cast<sqlite3_int64>(destinationPhotoId.value())) == SQLITE_OK
                && sqlite3_bind_int64(stmt, 2, destinationFolderId) == SQLITE_OK
                && sqlite3_bind_text(stmt, 3, destinationFileName.c_str(),
                                     -1, SQLITE_TRANSIENT) == SQLITE_OK
                && sqlite3_bind_int64(stmt, 4, imageId) == SQLITE_OK
                && sqlite3_bind_int64(
                        stmt, 5,
                        static_cast<sqlite3_int64>(sourcePhotoId.value())) == SQLITE_OK;
        if (!bindResult || sqlite3_step(stmt) != SQLITE_DONE) {
                NF_LOG_ERROR("can't update relocated photo: " << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return false;
        }

        const auto updated = sqlite3_changes(m_db);
        sqlite3_finalize(stmt);
        if (updated == 1)
                return true;

        NF_LOG_ERROR("photo was not updated during relocation: "
                     << sourcePhotoId.value());
        return false;
}

bool NfDatabase::updateProjectsModifiedDate(int64_t imageId)
{
        constexpr auto sql = R"(
            UPDATE projects
            SET modified_date = unixepoch()
            WHERE id IN (
                SELECT project_id FROM project_images WHERE image_id = ?
            );
        )";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare project timestamp update: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        if (sqlite3_bind_int64(stmt, 1, imageId) != SQLITE_OK
            || sqlite3_step(stmt) != SQLITE_DONE) {
                NF_LOG_ERROR("can't update project timestamps: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return false;
        }

        sqlite3_finalize(stmt);
        return true;
}

bool NfDatabase::removeFolderIfEmpty(int64_t folderId)
{
        constexpr auto sql = R"(
            DELETE FROM folders
            WHERE id = ?
              AND NOT EXISTS (
                  SELECT 1 FROM images WHERE folder_id = ?
              )
              AND NOT EXISTS (
                  SELECT 1 FROM library_folders WHERE folder_id = ?
              );
        )";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare empty folder cleanup: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        if (sqlite3_bind_int64(stmt, 1, folderId) != SQLITE_OK
            || sqlite3_bind_int64(stmt, 2, folderId) != SQLITE_OK
            || sqlite3_bind_int64(stmt, 3, folderId) != SQLITE_OK
            || sqlite3_step(stmt) != SQLITE_DONE) {
                NF_LOG_ERROR("can't remove empty photo folder: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return false;
        }

        sqlite3_finalize(stmt);
        return true;
}

NfImageRecords NfDatabase::getImages(const NfLibraryQuery& query) const
{
        auto images = NfImageRecords{};
        if (!m_db || query.libraryId <= 0)
                return images;

        auto sql = std::string{R"(
            WITH RECURSIVE library_keyword_terms(image_id, keyword_id) AS (
                SELECT ik.image_id, ik.keyword_id
                FROM image_keywords AS ik
                JOIN library_images AS li ON li.image_id = ik.image_id
                WHERE li.library_id = ?
                UNION
                SELECT terms.image_id, keyword.parent_id
                FROM library_keyword_terms AS terms
                JOIN keywords AS keyword ON keyword.id = terms.keyword_id
                WHERE keyword.parent_id IS NOT NULL
            )
            SELECT
                i.file_name,
                i.file_size,
                i.format,
                i.datetime_taken,
                f.path,
                i.favorite,
                i.rating
            FROM images AS i
            JOIN folders AS f ON f.id = i.folder_id
            LEFT JOIN cameras AS c ON c.id = i.camera_id
            LEFT JOIN lenses AS l ON l.id = i.lens_id
            WHERE EXISTS (
                SELECT 1
                FROM library_images AS li
                WHERE li.image_id = i.id
                AND li.library_id = ?)
        )"};

        auto parameters = std::vector<std::string>{};
        const auto* searchText = std::get_if<std::string>(&query.queryValue);
        if (searchText && !searchText->empty()) {
                sql += R"( AND (
                i.file_name LIKE ? COLLATE NOCASE
                OR f.path LIKE ? COLLATE NOCASE
                OR c.maker LIKE ? COLLATE NOCASE
                OR c.model LIKE ? COLLATE NOCASE
                OR l.name LIKE ? COLLATE NOCASE
                OR EXISTS (
                    SELECT 1
                    FROM library_keyword_terms AS terms
                    JOIN keywords AS keyword ON keyword.id = terms.keyword_id
                    WHERE terms.image_id = i.id
                      AND keyword.name LIKE ? COLLATE NOCASE)))";

                parameters = std::vector(6, '%' + *searchText + '%');
        }

        // Create the criteria SQL expressions
        using SearchField = NfLibrarySearchField;
        using SearchOperator = NfLibrarySearchOperator;
        for (const auto& criterion : query.criteria) {
                const auto* stringValue = std::get_if<std::string>(&criterion.value);

                switch (criterion.field) {
                case SearchField::Camera:
                        if (!stringValue || stringValue->empty())
                                continue;
                        if (criterion.op == SearchOperator::Is) {
                                sql += " AND (c.maker || ' ' || c.model = ? COLLATE NOCASE)";
                                parameters.push_back(*stringValue);
                        } else if (criterion.op == SearchOperator::Contains) {
                                sql += " AND (c.maker || ' ' || c.model LIKE ? COLLATE NOCASE)";
                                const auto pattern = '%' + *stringValue + '%';
                                parameters.push_back(pattern);
                        }
                        break;
                case SearchField::DateTaken:
                        if (const auto* dateRange =
                                    std::get_if<NfDateRange>(&criterion.value)) {
                                const auto start = std::to_string(dateRange->start_ticks);
                                const auto end = std::to_string(dateRange->end_ticks);
                                if (criterion.op == SearchOperator::Is) {
                                        sql += " AND i.datetime_taken >= ? AND i.datetime_taken < ?";
                                        parameters.push_back(start);
                                        parameters.push_back(end);
                                } else if (criterion.op == SearchOperator::Before) {
                                        sql += " AND i.datetime_taken < ?";
                                        parameters.push_back(start);
                                } else if (criterion.op == SearchOperator::After) {
                                        sql += " AND i.datetime_taken >= ?";
                                        parameters.push_back(end);
                                } else if (criterion.op == SearchOperator::Between) {
                                        sql += " AND i.datetime_taken >= ? AND i.datetime_taken < ?";
                                        parameters.push_back(start);
                                        parameters.push_back(end);
                                }
                        } else {
                                continue;
                        }
                        break;
                case SearchField::Lens:
                        if (!stringValue || stringValue->empty())
                                continue;
                        if (criterion.op == SearchOperator::Is) {
                                sql += " AND l.name = ? COLLATE NOCASE";
                                parameters.push_back(*stringValue);
                        } else if (criterion.op == SearchOperator::Contains) {
                                sql += " AND l.name LIKE ? COLLATE NOCASE";
                                parameters.push_back('%' + *stringValue + '%');
                        }
                        break;
                case SearchField::FileFormat:
                        if (!stringValue || stringValue->empty())
                                continue;
                        // TODO: use acally all types of formats
                        if (criterion.op == SearchOperator::Is) {
                                sql += " AND i.format = CASE upper(?)"
                                       " WHEN 'JPEG' THEN 1 WHEN 'RAW' THEN 2"
                                       " WHEN 'PNG' THEN 3 ELSE 0 END";
                                parameters.push_back(*stringValue);
                        }
                        break;
                case SearchField::Folder:
                        if (!stringValue || stringValue->empty())
                                continue;
                        if (criterion.op == SearchOperator::Is) {
                                sql += " AND f.path = ? COLLATE NOCASE";
                                parameters.push_back(*stringValue);
                        } else if (criterion.op == SearchOperator::Contains) {
                                sql += " AND f.path LIKE ? COLLATE NOCASE";
                                parameters.push_back('%' + *stringValue + '%');
                        }
                        break;
                case SearchField::Keyword:
                        if (criterion.op != SearchOperator::Is)
                                continue;
                        if (const auto* keywordId =
                                    std::get_if<int64_t>(&criterion.value);
                            keywordId && *keywordId > 0) {
                                sql += R"( AND EXISTS (
                                    WITH RECURSIVE keyword_tree(id) AS (
                                        SELECT id FROM keywords
                                        WHERE id = CAST(? AS INTEGER)
                                        UNION
                                        SELECT child.id
                                        FROM keywords AS child
                                        JOIN keyword_tree AS parent
                                          ON child.parent_id = parent.id
                                    )
                                    SELECT 1
                                    FROM image_keywords AS ik
                                    JOIN keyword_tree AS kt
                                      ON kt.id = ik.keyword_id
                                    WHERE ik.image_id = i.id))";
                                parameters.push_back(std::to_string(*keywordId));
                        }
                        break;
                }
        }

        // Order by file path and file name
        sql += " ORDER BY f.path, i.file_name COLLATE NOCASE;";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare image search query: " << sqlite3_errmsg(m_db));
                return images;
        }

        // Bind parameters
        auto parameter = 1;
        sqlite3_bind_int64(stmt, parameter++, query.libraryId);
        sqlite3_bind_int64(stmt, parameter++, query.libraryId);
        for (const auto& value : parameters) {
                sqlite3_bind_text(stmt,
                                  parameter++,
                                  value.c_str(),
                                  -1,
                                  SQLITE_TRANSIENT);
        }

        // Get fields values
        int result = SQLITE_OK;
        while ((result = sqlite3_step(stmt)) == SQLITE_ROW) {
                int index = 0;
                const auto* fileName = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, index++));
                const auto fileSize = static_cast<std::uintmax_t>(
                        sqlite3_column_int64(stmt, index++));
                const auto format = static_cast<NfPhoto::PhotoFormat>(
                        sqlite3_column_int(stmt, index++));
                const auto dateTaken = sqliteColumnTimePoint(stmt, index++);
                const auto* folderPath = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, index++));
                images.push_back({
                        .path = folderPath && fileName
                                ? NfFileUtils::pathFromUtf8(folderPath)
                                        / NfFileUtils::pathFromUtf8(fileName)
                                : std::filesystem::path{},
                        .name = fileName ? fileName : "",
                        .sizeOnDisk = fileSize,
                        .format = format,
                        .dateTaken = dateTaken,
                        .favorite = sqlite3_column_int(stmt, index++) != 0,
                        .rating = sqlite3_column_type(stmt, index) == SQLITE_NULL
                                ? 0
                                : sqlite3_column_int(stmt, index)
                });
        }

        if (result != SQLITE_DONE) {
                NF_LOG_ERROR("can't execute image search query: "
                             << sqlite3_errmsg(m_db));
        }

        sqlite3_finalize(stmt);

        return images;
}

std::optional<NfDateRange>
NfDatabase::getDateTimeRange(int64_t libraryId) const
{
        if (!m_db || libraryId <= 0)
                return std::nullopt;

        constexpr auto sql = R"(
            SELECT MIN(i.datetime_taken), MAX(i.datetime_taken)
            FROM images AS i
            JOIN library_images AS li ON li.image_id = i.id
            WHERE li.library_id = ? AND i.datetime_taken IS NOT NULL;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare datetime bounds query: "
                             << sqlite3_errmsg(m_db));
                return std::nullopt;
        }

        sqlite3_bind_int64(stmt, 1, libraryId);
        std::optional<NfDateRange> result;
        const auto stepResult = sqlite3_step(stmt);
        if (stepResult == SQLITE_ROW
            && sqlite3_column_type(stmt, 0) != SQLITE_NULL
            && sqlite3_column_type(stmt, 1) != SQLITE_NULL) {
                const auto maxTicks = sqlite3_column_int64(stmt, 1);
                result = NfDateRange{
                        sqlite3_column_int64(stmt, 0),
                        maxTicks + 1};
        } else if (stepResult != SQLITE_ROW && stepResult != SQLITE_DONE) {
                NF_LOG_ERROR("can't query datetime bounds: "
                             << sqlite3_errmsg(m_db));
        }

        sqlite3_finalize(stmt);
        return result;
}

NfImageRecords
NfDatabase::getImagesByFolderId(int64_t folderId,
                                       int64_t libraryId) const
{

        constexpr auto sql = R"(
            WITH RECURSIVE folder_tree(id, path) AS (
            SELECT f.id, f.path FROM folders AS f
            JOIN library_folders AS lf
            ON lf.folder_id = f.id
            WHERE f.id = ?
            AND lf.library_id = ?
            UNION

            SELECT child.id, child.path
            FROM folders AS child
            JOIN folder_tree AS parent
            ON substr(
                child.path,
                1,
                length(rtrim(parent.path, '/') || '/')
            ) = rtrim(parent.path, '/') || '/')
            SELECT
                i.file_name,
                i.file_size,
                i.format,
                i.datetime_taken,
                f.path AS folder_path,
                i.favorite,
                i.rating
            FROM images AS i
            JOIN folders AS f ON f.id = i.folder_id
            WHERE i.folder_id IN (SELECT id FROM folder_tree)
            AND EXISTS (
                SELECT 1 FROM library_images AS li
                WHERE li.image_id = i.id AND li.library_id = ?
            );
        )";

        auto images = NfImageRecords{};

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return images;

        sqlite3_bind_int64(stmt, 1, folderId);
        sqlite3_bind_int64(stmt, 2, libraryId);
        sqlite3_bind_int64(stmt, 3, libraryId);

        while (sqlite3_step(stmt) == SQLITE_ROW) {
                const auto* fileName = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, 0));
                const auto fileSize = static_cast<std::uintmax_t>(
                        sqlite3_column_int64(stmt, 1));
                const auto format = static_cast<NfPhoto::PhotoFormat>(
                        sqlite3_column_int(stmt, 2));
                const auto datetimeTaken = sqlite3_column_type(stmt, 9) == SQLITE_NULL
                        ? std::chrono::system_clock::time_point{}
                        : std::chrono::system_clock::time_point{
                                std::chrono::seconds{sqlite3_column_int64(stmt, 3)}
                        };
                const auto* folderPath = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, 4));

                images.push_back({
                        .path = folderPath && fileName
                                ? NfFileUtils::pathFromUtf8(folderPath)
                                        / NfFileUtils::pathFromUtf8(fileName)
                                : std::filesystem::path{},
                        .name = fileName ? fileName : "",
                        .sizeOnDisk = fileSize,
                        .format = format,
                        .dateTaken = datetimeTaken,
                        .favorite = sqlite3_column_int(stmt, 5) != 0,
                        .rating = sqlite3_column_type(stmt, 6) == SQLITE_NULL
                                ? 0
                                : sqlite3_column_int(stmt, 6)
                });
        }

        sqlite3_finalize(stmt);

        return images;
}

NfImageRecords
NfDatabase::getImagesByDate(const NfDateRange& dateRange,
                                   int64_t libraryId) const
{
        constexpr auto sql = R"(
            SELECT
                i.file_name,
                i.file_size,
                i.format,
                i.datetime_taken,
                f.path AS folder_path,
                i.favorite,
                i.rating
            FROM images AS i
            JOIN folders AS f
            ON i.folder_id = f.id
            WHERE EXISTS (
            SELECT 1
            FROM library_images AS li
            WHERE li.image_id = i.id
            AND li.library_id = ?)
            AND i.datetime_taken >= ?
            AND i.datetime_taken < ?;
        )";

        auto images = NfImageRecords{};
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return images;

        sqlite3_bind_int64(stmt, 1, libraryId);
        sqlite3_bind_int64(stmt, 2, dateRange.start_ticks);
        sqlite3_bind_int64(stmt, 3, dateRange.end_ticks);

        while (sqlite3_step(stmt) == SQLITE_ROW) {
                const auto* fileName = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, 0));
                const auto fileSize = static_cast<std::uintmax_t>(
                        sqlite3_column_int64(stmt, 1));
                const auto format = static_cast<NfPhoto::PhotoFormat>(
                        sqlite3_column_int(stmt, 2));
                const auto datetimeTaken = sqlite3_column_type(stmt, 9) == SQLITE_NULL
                        ? std::chrono::system_clock::time_point{}
                        : std::chrono::system_clock::time_point{
                                std::chrono::seconds{sqlite3_column_int64(stmt, 3)}
                        };
                const auto* folderPath = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, 4));

                images.push_back({
                        .path = folderPath && fileName
                                ? NfFileUtils::pathFromUtf8(folderPath)
                                        / NfFileUtils::pathFromUtf8(fileName)
                                : std::filesystem::path{},
                        .name = fileName ? fileName : "",
                        .sizeOnDisk = fileSize,
                        .format = format,
                        .dateTaken = datetimeTaken,
                        .favorite = sqlite3_column_int(stmt, 5) != 0,
                        .rating = sqlite3_column_type(stmt, 6) == SQLITE_NULL
                                ? 0
                                : sqlite3_column_int(stmt, 6)
                });
        }

        sqlite3_finalize(stmt);

        return images;
}

NfImageRecords
NfDatabase::getImagesByEquipment(const NfEquipmentQuery& equipment,
                                        int64_t libraryId) const
{
        auto images = NfImageRecords{};

        const char* sql = nullptr;
        switch (equipment.kind) {
        case NfEquipmentQuery::Kind::Camera:
                sql = R"(
                SELECT
                    f.path,
                    i.file_name,
                    i.file_size,
                    i.format,
                    i.datetime_taken,
                    i.favorite,
                    i.rating
                FROM images AS i
                JOIN folders AS f
                ON f.id = i.folder_id
                WHERE i.camera_id = ?
                AND EXISTS (
                SELECT 1
                FROM library_images AS li
                WHERE li.image_id = i.id
                AND li.library_id = ?)
                ORDER BY i.file_name;
        )";
                break;
        case NfEquipmentQuery::Kind::Lens:
                sql = R"(
                SELECT
                f.path,
                i.file_name,
                i.file_size,
                i.format,
                i.datetime_taken,
                i.favorite,
                i.rating
                FROM images AS i
                JOIN folders AS f
                ON f.id = i.folder_id
                WHERE i.lens_id = ?
                AND EXISTS (
                SELECT 1
                FROM library_images AS li
                WHERE li.image_id = i.id
                AND li.library_id = ?)
                ORDER BY i.file_name;)";
                break;
        }

        if (!sql)
                return images;

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return images;

        sqlite3_bind_int64(stmt, 1, equipment.id);
        sqlite3_bind_int64(stmt, 2, libraryId);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
                const auto* folderPath = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, 0));
                const auto* fileName = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, 1));
                const auto fileSize = static_cast<std::uintmax_t>(
                        sqlite3_column_int64(stmt, 2));
                const auto format = static_cast<NfPhoto::PhotoFormat>(
                        sqlite3_column_int(stmt, 3));
                const auto datetimeTaken = sqlite3_column_type(stmt, 4) == SQLITE_NULL
                        ? std::chrono::system_clock::time_point{}
                        : std::chrono::system_clock::time_point{
                                std::chrono::seconds{sqlite3_column_int64(stmt, 4)}
                        };

                images.push_back({
                        .path = folderPath && fileName
                                ? NfFileUtils::pathFromUtf8(folderPath)
                                        / NfFileUtils::pathFromUtf8(fileName)
                                : std::filesystem::path{},
                        .name = fileName ? fileName : "",
                        .sizeOnDisk = fileSize,
                        .format = format,
                        .dateTaken = datetimeTaken,
                        .favorite = sqlite3_column_int(stmt, 5) != 0,
                        .rating = sqlite3_column_type(stmt, 6) == SQLITE_NULL
                                ? 0
                                : sqlite3_column_int(stmt, 6)
                });
        }

        sqlite3_finalize(stmt);
        return images;
}

NfImageRecords NfDatabase::getImagesByKeyword(int64_t keywordId,
                                               int64_t libraryId) const
{
        NfImageRecords images;
        if (!m_db || keywordId <= 0 || libraryId <= 0)
                return images;

        constexpr auto sql = R"(
            WITH RECURSIVE keyword_tree(id) AS (
                SELECT id FROM keywords WHERE id = ?
                UNION
                SELECT child.id
                FROM keywords AS child
                JOIN keyword_tree AS parent ON child.parent_id = parent.id
            )
            SELECT DISTINCT
                f.path,
                i.file_name,
                i.file_size,
                i.format,
                i.datetime_taken,
                i.favorite,
                i.rating
            FROM images AS i
            JOIN folders AS f ON f.id = i.folder_id
            JOIN image_keywords AS ik ON ik.image_id = i.id
            JOIN keyword_tree AS kt ON kt.id = ik.keyword_id
            WHERE EXISTS (
                SELECT 1
                FROM library_images AS li
                WHERE li.image_id = i.id
                  AND li.library_id = ?)
            ORDER BY i.file_name;
        )";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare keyword photo query: "
                             << sqlite3_errmsg(m_db));
                return images;
        }

        if (sqlite3_bind_int64(stmt, 1, keywordId) != SQLITE_OK
            || sqlite3_bind_int64(stmt, 2, libraryId) != SQLITE_OK) {
                NF_LOG_ERROR("can't bind keyword photo query: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return images;
        }

        int result = SQLITE_OK;
        while ((result = sqlite3_step(stmt)) == SQLITE_ROW) {
                const auto* folderPath = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, 0));
                const auto* fileName = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, 1));
                const auto dateTaken = sqlite3_column_type(stmt, 4) == SQLITE_NULL
                        ? std::chrono::system_clock::time_point{}
                        : std::chrono::system_clock::time_point{
                                std::chrono::seconds{sqlite3_column_int64(stmt, 4)}
                        };

                images.push_back({
                        .path = folderPath && fileName
                                ? NfFileUtils::pathFromUtf8(folderPath)
                                        / NfFileUtils::pathFromUtf8(fileName)
                                : std::filesystem::path{},
                        .name = fileName ? fileName : "",
                        .sizeOnDisk = static_cast<std::uintmax_t>(
                                sqlite3_column_int64(stmt, 2)),
                        .format = static_cast<NfPhoto::PhotoFormat>(
                                sqlite3_column_int(stmt, 3)),
                        .dateTaken = dateTaken,
                        .favorite = sqlite3_column_int(stmt, 5) != 0,
                        .rating = sqlite3_column_type(stmt, 6) == SQLITE_NULL
                                ? 0
                                : sqlite3_column_int(stmt, 6)
                });
        }

        if (result != SQLITE_DONE)
                NF_LOG_ERROR("can't query photos by keyword: "
                             << sqlite3_errmsg(m_db));
        sqlite3_finalize(stmt);
        return images;
}

int64_t NfDatabase::getFolderIdByPath(const std::filesystem::path& folder,
                                             int64_t libraryId) const
{
        const char* sql = R"(
        SELECT folders.id
        FROM folders
        JOIN library_folders ON library_folders.folder_id = folders.id
        WHERE folders.path = ? AND library_folders.library_id = ?;)";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return -1;

        const auto path = folder.lexically_normal().generic_string();
        sqlite3_bind_text(stmt,
                          1,
                          path.c_str(),
                          -1,
                          SQLITE_TRANSIENT);
        sqlite3_bind_int64(stmt, 2, libraryId);

        int64_t result = -1;
        if (sqlite3_step(stmt) == SQLITE_ROW)
                result = static_cast<int64_t>(sqlite3_column_int64(stmt, 0));

        sqlite3_finalize(stmt);

        return result;
}

int64_t NfDatabase::addCamera(std::string_view maker,
                                     std::string_view model)
{
        NF_LOG_DEBUG("add camera, maker = " << maker << ", " << model);
        const char* selectSql = "SELECT id FROM cameras WHERE maker = ? AND model = ?;";
        sqlite3_stmt* stmt = nullptr;

        if (sqlite3_prepare_v2(m_db, selectSql, -1, &stmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_text(stmt,
                                  1, maker.data(), static_cast<int>(maker.size()),
                                  SQLITE_TRANSIENT);
                sqlite3_bind_text(stmt,
                                  2, model.data(), static_cast<int>(model.size()),
                                  SQLITE_TRANSIENT);

                if (sqlite3_step(stmt) == SQLITE_ROW) {
                        int64_t existingId = sqlite3_column_int64(stmt, 0);
                        sqlite3_finalize(stmt);
                        return existingId;
                }
        }
        sqlite3_finalize(stmt);

        const char* insertSql = "INSERT INTO cameras (maker, model) VALUES (?, ?);";
        if (sqlite3_prepare_v2(m_db, insertSql, -1, &stmt, nullptr) != SQLITE_OK)
                return -1;

        sqlite3_bind_text(stmt, 1, maker.data(),
                          static_cast<int>(maker.size()), SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, model.data(),
                          static_cast<int>(model.size()), SQLITE_TRANSIENT);

        int64_t resultId = -1;
        if (sqlite3_step(stmt) == SQLITE_DONE)
                resultId = sqlite3_last_insert_rowid(m_db);

        sqlite3_finalize(stmt);

        return resultId;
}

int64_t NfDatabase::addLens(std::string_view lens)
{
        const char* selectSql = "SELECT id FROM lenses WHERE name = ?;";
        sqlite3_stmt* stmt = nullptr;

        if (sqlite3_prepare_v2(m_db, selectSql, -1, &stmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_text(stmt,
                                  1, lens.data(), static_cast<int>(lens.size()),
                                  SQLITE_TRANSIENT);

                if (sqlite3_step(stmt) == SQLITE_ROW) {
                        int64_t existingId = sqlite3_column_int64(stmt, 0);
                        sqlite3_finalize(stmt);
                        return existingId;
                }
        }
        sqlite3_finalize(stmt);

        const char* insertSql = "INSERT INTO lenses (name) VALUES (?);";
        if (sqlite3_prepare_v2(m_db, insertSql, -1, &stmt, nullptr) != SQLITE_OK)
                return -1;

        sqlite3_bind_text(stmt, 1, lens.data(),
                          static_cast<int>(lens.size()),
                          SQLITE_TRANSIENT);

        int64_t resultId = -1;
        if (sqlite3_step(stmt) == SQLITE_DONE)
                resultId = sqlite3_last_insert_rowid(m_db);

        sqlite3_finalize(stmt);

        return resultId;
}

std::unique_ptr<NfRepresentationRecord>
NfDatabase::getRepresentationRecord(int64_t libraryId,
                                    NfLibraryRepresentation::RepresentationType repType)
{
        using RepresentationType = NfLibraryRepresentation::RepresentationType;

        auto record = std::make_unique<NfRepresentationRecord>();
        record->libraryId = libraryId;
        record->type = static_cast<int>(repType);

        switch (repType) {
        case RepresentationType::DateTime:
                record->name = "Date";
                break;
        case RepresentationType::Canonical:
                record->name = "Folders";
                break;
        case RepresentationType::Equipment:
                record->name = "Equipment";
                break;
        case RepresentationType::Collections:
                record->name = "Collections";
                break;
        case RepresentationType::Keywords:
                record->name = "Keywords";
                break;
        case RepresentationType::None:
        default:
                record->name = "None";
                break;
        }

        populateSourceData(record.get());

        return std::move(record);
}

bool NfDatabase::setImagesFavorite(const std::vector<NfPhotoId>& photoIds,
                                          bool favorite)
{
        const char* sql = "UPDATE images SET favorite = ? WHERE photo_id = ?;";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return false;

        bool result = true;
        for (const auto& photoId : photoIds) {
                const auto id = std::bit_cast<int64_t>(photoId.value());
                if (sqlite3_bind_int(stmt, 1, favorite ? 1 : 0) != SQLITE_OK
                    || sqlite3_bind_int64(stmt,
                                          2,
                                          id) != SQLITE_OK
                    || sqlite3_step(stmt) != SQLITE_DONE) {
                        result = false;
                        break;
                }

                sqlite3_reset(stmt);
                sqlite3_clear_bindings(stmt);
        }

        sqlite3_finalize(stmt);

        return result;
}

bool NfDatabase::setImagesRating(const std::vector<NfPhotoId>& photoIds,
                                 int rating)
{
        const char* sql = "UPDATE images SET rating = ? WHERE photo_id = ?;";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return false;

        bool result = true;
        const int clampedRating = std::clamp(rating, 0, 5);
        for (const auto& photoId : photoIds) {
                const auto id = std::bit_cast<int64_t>(photoId.value());
                if (sqlite3_bind_int(stmt, 1, clampedRating) != SQLITE_OK
                    || sqlite3_bind_int64(stmt, 2, id) != SQLITE_OK
                    || sqlite3_step(stmt) != SQLITE_DONE) {
                        result = false;
                        break;
                }

                sqlite3_reset(stmt);
                sqlite3_clear_bindings(stmt);
        }

        sqlite3_finalize(stmt);
        return result;
}

bool NfDatabase::setImagesPickStatus(int64_t projectId,
                                     const std::vector<NfPhotoId>& photoIds,
                                     int pick)
{
        if (pick < -1 || pick > 1)
                return false;

        constexpr const char* sql = R"(
                   UPDATE project_images
                   SET pick_status = ?
                   WHERE project_id = ?
                     AND image_id = (
                         SELECT id FROM images WHERE photo_id = ?
                     );)";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return false;

        bool result = true;
        for (const auto& photoId : photoIds) {
                const auto id = std::bit_cast<int64_t>(photoId.value());
                if (sqlite3_bind_int(stmt, 1, pick) != SQLITE_OK
                    || sqlite3_bind_int64(stmt, 2, projectId) != SQLITE_OK
                    || sqlite3_bind_int64(stmt, 3, id) != SQLITE_OK
                    || sqlite3_step(stmt) != SQLITE_DONE) {
                        result = false;
                        break;
                }

                sqlite3_reset(stmt);
                sqlite3_clear_bindings(stmt);
        }

        sqlite3_finalize(stmt);

        return result;
}


std::vector<NfProjectData> NfDatabase::getProjects() const
{
        std::vector<NfProjectData> projects;

        const char* sql = R"(SELECT id,
                                    name,
                                    description,
                                    path,
                                    status,
                                    modified_date,
                                    (SELECT COUNT(*) FROM project_images
                                    WHERE project_id = projects.id) AS image_count
                                    FROM projects
                                    ORDER BY name, modified_date;)";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                return {};

        auto loadProject = [this, stmt]() -> NfProjectData {
                NfProjectData project;

                size_t index = 0;
                project.id = static_cast<int64_t>(sqlite3_column_int64(stmt, index++));
                const auto* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt,
                                                                                     index++));
                if (text)
                        project.name = text;

                text = reinterpret_cast<const char*>(sqlite3_column_text(stmt,
                                                                         index++));
                if (text)
                        project.description = text;

                text = reinterpret_cast<const char*>(sqlite3_column_text(stmt,
                                                                         index++));
                if (text)
                        project.path = NfFileUtils::pathFromUtf8(text);

                project.status = static_cast<NfProjectStatus>(sqlite3_column_int(stmt,
                                                                                 index++));
                project.updated = sqliteColumnTimePoint(stmt, index++);
                project.numberOfPhotos = sqlite3_column_int(stmt, index++);
                project.thubnail = getProjectCover(project.id);

                return project;
        };

        while (sqlite3_step(stmt) == SQLITE_ROW)
                projects.push_back(loadProject());

        sqlite3_finalize(stmt);

        return projects;
}

NfPhoto NfDatabase::getProjectCover(int64_t projectId) const
{
        constexpr auto sql = R"(
            SELECT i.file_name,
                   i.file_size,
                   i.format,
                   i.datetime_taken,
                   f.path,
                   i.favorite,
                   i.rating,
                   pi.pick_status
            FROM project_images AS pi
            JOIN images AS i ON i.id = pi.image_id
            JOIN folders AS f ON f.id = i.folder_id
            WHERE pi.project_id = ?
            ORDER BY CASE pi.pick_status
                         WHEN 1 THEN 0
                         WHEN 0 THEN 1
                         WHEN -1 THEN 2
                         ELSE 3
                     END,
                     pi.image_id
            LIMIT 1;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare project cover query: "
                             << sqlite3_errmsg(m_db));
                return {};
        }

        if (sqlite3_bind_int64(stmt, 1, projectId) != SQLITE_OK) {
                NF_LOG_ERROR("can't bind project id for cover query: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return {};
        }

        const int result = sqlite3_step(stmt);
        if (result == SQLITE_DONE) {
                sqlite3_finalize(stmt);
                return {};
        }
        if (result != SQLITE_ROW) {
                NF_LOG_ERROR("can't query project cover: " << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return {};
        }

        int index = 0;
        const auto* fileName = reinterpret_cast<const char*>(
                sqlite3_column_text(stmt, index++));
        const auto fileSize = static_cast<std::uintmax_t>(
                sqlite3_column_int64(stmt, index++));
        const auto format = static_cast<NfPhoto::PhotoFormat>(
                sqlite3_column_int(stmt, index++));
        const auto dateTaken = sqliteColumnTimePoint(stmt, index++);
        const auto* folderPath = reinterpret_cast<const char*>(
                sqlite3_column_text(stmt, index++));
        const bool favorite = sqlite3_column_int(stmt, index++) != 0;
        const int rating = sqlite3_column_type(stmt, index) == SQLITE_NULL
                ? 0
                : sqlite3_column_int(stmt, index);
        ++index;
        const int pickStatus = sqlite3_column_int(stmt, index);

        if (!fileName || !folderPath) {
                NF_LOG_ERROR("project cover is missing its file or folder path");
                sqlite3_finalize(stmt);
                return {};
        }

        const auto imagePath = NfFileUtils::pathFromUtf8(folderPath)
                / NfFileUtils::pathFromUtf8(fileName);
        NfPhoto photo(imagePath);
        photo.setName(fileName);
        photo.setSizeOnDisk(fileSize);
        photo.setFormat(format);
        photo.setDateTaken(dateTaken);
        photo.setFavorite(favorite);
        photo.setRating(rating);
        photo.setPickStatus(pickStatus);

        sqlite3_finalize(stmt);

        return photo;
}

std::optional<NfProjectData>
NfDatabase::getProjectById(int64_t id) const
{
        NfProjectData project;
        const char* sql = R"(
        SELECT name,
               description,
               path,
               status,
               modified_date,
               (SELECT COUNT(*)
                FROM project_images
                WHERE project_id = projects.id) AS image_count
        FROM projects
        WHERE id = ?;)";

            NF_LOG_DEBUG("id: " << id);

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                        NF_LOG_ERROR("Can't prepare SQL query: "
                                     << sqlite3_errmsg(m_db));
                        return std::nullopt;
        }

        sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(id));

        const int rc = sqlite3_step(stmt);
        if (rc == SQLITE_DONE) {
                NF_LOG_ERROR("can't retrieve project: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return std::nullopt;
        }

        if (rc != SQLITE_ROW) {
                NF_LOG_ERROR("can't retrieve project: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return std::nullopt;
        }

        size_t index = 0;
        const auto* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt,
                                                                             index++));
        if (text)
                project.name = text;

        text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, index++));
        if (text)
                project.description = text;

        text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, index++));
        if (text)
                project.path = NfFileUtils::pathFromUtf8(text);

        project.status = static_cast<NfProjectStatus>(sqlite3_column_int(stmt, index++));
        project.updated = sqliteColumnTimePoint(stmt, index++);
        project.numberOfPhotos = sqlite3_column_int(stmt, index++);
        project.id = id;

        sqlite3_finalize(stmt);

    NF_LOG_DEBUG("id: " << id);
    NF_LOG_DEBUG("name: " << project.name);

        return project;
}

std::optional<NfProjectData> NfDatabase::addProject(NfProjectInfo info)
{
        const char* sql = R"(INSERT INTO projects
                            (name, description, path)
                            VALUES (?, ?, ?)
                            RETURNING id, modified_date)";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare sql statemenet");
                return std::nullopt;
        }

        int index = 1;
        sqlite3_bind_text(stmt, index++, info.name.data(),
                          static_cast<int>(info.name.size()),
                          SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, index++, info.description.data(),
                          static_cast<int>(info.description.size()),
                          SQLITE_TRANSIENT);
        auto path = NfFileUtils::pathToUtf8(info.path);
        auto rc = sqlite3_bind_text(stmt, index++, path.data(),
                                    static_cast<int>(path.size()),
                                    SQLITE_TRANSIENT);

        NfProjectData project;
        project.id = -1;
        if (sqlite3_step(stmt) == SQLITE_ROW) {
                project.id = sqlite3_column_int64(stmt, 0);
                project.updated =  std::chrono::system_clock::time_point{
                        std::chrono::seconds{sqlite3_column_int64(stmt, 1)}
                };
        } else {
                NF_LOG_ERROR("sql insert failed: "
                             << sqlite3_errmsg(m_db));
        }

        sqlite3_finalize(stmt);

        if (project.id < 0)
                return std::nullopt;

        project.name = std::move(info.name);
        project.description = std::move(info.description);
        project.path = std::move(info.path);

        return project;
}

std::optional<NfProjectData> NfDatabase::updateProject(uint64_t id, NfProjectInfo info)
{
        if (!m_db || id == 0) {
                NF_LOG_ERROR("invalid database or project id");
                return std::nullopt;
        }

        constexpr auto sql = R"(
            UPDATE projects
            SET name = ?,
                description = ?,
                path = ?,
                status = ?,
                modified_date = unixepoch()
            WHERE id = ?;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare project update: "
                             << sqlite3_errmsg(m_db));
                return std::nullopt;
        }

        const auto path = NfFileUtils::pathToUtf8(info.path);
        const auto bindResult = (sqlite3_bind_text(stmt,
                                                  1,
                                                  info.name.c_str(),
                                                  -1,
                                                   SQLITE_TRANSIENT) == SQLITE_OK)
                && (sqlite3_bind_text(stmt, 2, info.description.c_str(), -1,
                                      SQLITE_TRANSIENT) == SQLITE_OK)
                && (sqlite3_bind_text(stmt,
                                      3,
                                      path.c_str(),
                                      -1,
                                      SQLITE_TRANSIENT) == SQLITE_OK)
                && (sqlite3_bind_int(stmt,
                                     4,
                                     static_cast<sqlite3_int64>(info.status)) == SQLITE_OK)
                && (sqlite3_bind_int(stmt,
                                     5,
                                     static_cast<sqlite3_int64>(id)) == SQLITE_OK);
        if (!bindResult || sqlite3_step(stmt) != SQLITE_DONE) {
                NF_LOG_ERROR("can't update project: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return std::nullopt;
        }

        const auto changed = sqlite3_changes(m_db);
        sqlite3_finalize(stmt);
        if (changed != 1) {
                NF_LOG_ERROR("project does not exist: " << id);
                return std::nullopt;
        }

        return getProjectById(static_cast<int64_t>(id));
}

std::optional<NfProjectData> NfDatabase::renameProject(uint64_t id,
                                                       const std::string& name)
{
        if (!m_db || id == 0 || name.empty()) {
                NF_LOG_ERROR("invalid database, project id, or project name");
                return std::nullopt;
        }

        constexpr auto sql = R"(
            UPDATE projects
            SET name = ?,
                modified_date = unixepoch()
            WHERE id = ?;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare project rename: "
                             << sqlite3_errmsg(m_db));
                return std::nullopt;
        }

        const auto bindResult = (sqlite3_bind_text(stmt,
                                                  1,
                                                  name.c_str(),
                                                  -1,
                                                  SQLITE_TRANSIENT) == SQLITE_OK)
                && (sqlite3_bind_int64(stmt,
                                       2,
                                       static_cast<sqlite3_int64>(id)) == SQLITE_OK);
        if (!bindResult || sqlite3_step(stmt) != SQLITE_DONE) {
                NF_LOG_ERROR("can't rename project: " << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return std::nullopt;
        }

        const auto changed = sqlite3_changes(m_db);
        sqlite3_finalize(stmt);
        if (changed != 1) {
                NF_LOG_ERROR("project does not exist: " << id);
                return std::nullopt;
        }

        return getProjectById(static_cast<int64_t>(id));
}

bool NfDatabase::removeProject(uint64_t id)
{
        constexpr auto removeProjectSql = "DELETE FROM projects WHERE id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db,
                              removeProjectSql,
                              -1,
                              &stmt,
                              nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare project removal: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        auto result = sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(id));
        if (result == SQLITE_OK)
                result = sqlite3_step(stmt);
        const bool projectRemoved =
                result == SQLITE_DONE && sqlite3_changes(m_db) == 1;
        sqlite3_finalize(stmt);
        if (!projectRemoved) {
                NF_LOG_ERROR("can't remove project: " << sqlite3_errmsg(m_db));
                return false;
        }

        constexpr auto removeOrphanImagesSql = R"(
            DELETE FROM images
            WHERE NOT EXISTS (
                SELECT 1 FROM library_images
                WHERE library_images.image_id = images.id
            )
            AND NOT EXISTS (
                SELECT 1 FROM project_images
                WHERE project_images.image_id = images.id
            );
        )";
        if (sqlite3_exec(m_db,
                         removeOrphanImagesSql,
                         nullptr,
                         nullptr,
                         nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't remove orphan project images: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        constexpr auto removeOrphanFoldersSql = R"(
            DELETE FROM folders
            WHERE NOT EXISTS (
                SELECT 1 FROM library_folders
                WHERE library_folders.folder_id = folders.id
            )
            AND NOT EXISTS (
                SELECT 1 FROM images
                WHERE images.folder_id = folders.id
            );
        )";
        if (sqlite3_exec(m_db,
                         removeOrphanFoldersSql,
                         nullptr,
                         nullptr,
                         nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't remove orphan project folders: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        return true;
}

std::optional<NfProjectData>
NfDatabase::getProjectByName(const std::string& name) const
{
        const char* sql = R"(SELECT
                            id,
                            name,
                            description,
                            path,
                            modified_date
                            FROM projects
                            WHERE name = ? LIMIT 1)";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("Can't prepare project lookup: "
                             << sqlite3_errmsg(m_db));
                return std::nullopt;
        }

        sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);

        NfProjectData project;
        const int rc = sqlite3_step(stmt);
        if (rc == SQLITE_ROW) {
                size_t index = 0;
                project.id = static_cast<int64_t>(sqlite3_column_int64(stmt, index++));
                const auto* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt,
                                                                                     index++));
                if (text)
                        project.name = text;

                text = reinterpret_cast<const char*>(sqlite3_column_text(stmt,
                                                                         index++));
                if (text)
                        project.description = text;

                text = reinterpret_cast<const char*>(sqlite3_column_text(stmt,
                                                                         index++));
                if (text)
                        project.path = NfFileUtils::pathFromUtf8(text);

                project.status = static_cast<NfProjectStatus>(sqlite3_column_int(stmt,
                                                                                 index++));
                project.updated = sqliteColumnTimePoint(stmt, index++);
                project.numberOfPhotos = sqlite3_column_int(stmt, index++);
        } else if (rc != SQLITE_DONE) {
                NF_LOG_ERROR("Can't retrieve project: "
                             << sqlite3_errmsg(m_db));

                sqlite3_finalize(stmt);
                return std::nullopt;
        }

        sqlite3_finalize(stmt);

        if (rc == SQLITE_DONE)
                return std::nullopt;

        return project;
}

std::vector<NfPhotoId>
NfDatabase::validateProjectPhotoIds(int64_t projectId,
                                    const std::vector<NfPhotoId> &ids) const
{
        std::vector<NfPhotoId> validIds;
        constexpr auto sql = R"(
            SELECT 1
            FROM images AS i
            JOIN project_images AS pi ON pi.image_id = i.id
            WHERE pi.project_id = ? AND i.photo_id = ?
            LIMIT 1;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare project photo lookup: "
                             << sqlite3_errmsg(m_db));
                return validIds;
        }

        for (const auto& id : ids) {
                const auto photoId = std::bit_cast<int64_t>(id.value());
                if (sqlite3_bind_int64(stmt, 1, projectId) != SQLITE_OK
                    || sqlite3_bind_int64(stmt, 2, photoId) != SQLITE_OK) {
                        NF_LOG_ERROR("can't bind project photo id: "
                                     << sqlite3_errmsg(m_db));
                        sqlite3_finalize(stmt);
                        return {};
                }

                const auto result = sqlite3_step(stmt);
                if (result == SQLITE_ROW) {
                        validIds.push_back(id);
                } else if (result != SQLITE_DONE) {
                        NF_LOG_ERROR("can't validate project photo id: "
                                     << sqlite3_errmsg(m_db));
                        sqlite3_finalize(stmt);
                        return {};
                }

                sqlite3_reset(stmt);
                sqlite3_clear_bindings(stmt);
        }

        sqlite3_finalize(stmt);

        return validIds;
}

bool NfDatabase::addImageToProject(int64_t projectId, int64_t imageId)
{
        constexpr auto sql = R"(
            INSERT OR IGNORE INTO project_images (project_id, image_id)
            VALUES (?, ?);
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare project image insert: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        sqlite3_bind_int64(stmt, 1, projectId);
        sqlite3_bind_int64(stmt, 2, imageId);
        const auto result = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (result != SQLITE_DONE) {
                NF_LOG_ERROR("can't add image to project: " << sqlite3_errmsg(m_db));
                return false;
        }

        constexpr auto updateSql =
                "UPDATE projects SET modified_date = unixepoch() WHERE id = ?;";
        if (sqlite3_prepare_v2(m_db, updateSql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare project timestamp update: "
                             << sqlite3_errmsg(m_db));
                return false;
        }
        sqlite3_bind_int64(stmt, 1, projectId);
        const auto updateResult = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (updateResult != SQLITE_DONE) {
                NF_LOG_ERROR("can't update project timestamp: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        return true;
}

bool NfDatabase::removeImageFromProject(int64_t projectId,
                                        const NfPhotoId& photoId)
{
        if (!m_db || projectId <= 0 || !photoId.isValid()) {
                NF_LOG_ERROR("invalid database, project id, or photo id");
                return false;
        }

        constexpr auto removeProjectImageSql = R"(
            DELETE FROM project_images
            WHERE project_id = ?
              AND image_id IN (
                  SELECT id FROM images WHERE photo_id = ?
              );
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db,
                              removeProjectImageSql,
                              -1,
                              &stmt,
                              nullptr)
            != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare project image removal statement: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        if (sqlite3_bind_int64(stmt, 1, projectId) != SQLITE_OK
            || sqlite3_bind_int64(stmt,
                                  2,
                                  static_cast<int64_t>(photoId.value()))
                    != SQLITE_OK
            || sqlite3_step(stmt) != SQLITE_DONE) {
                NF_LOG_ERROR("can't remove photo association from project: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return false;
        }

        sqlite3_finalize(stmt);

        constexpr auto removeOrphanImageSql = R"(
            DELETE FROM images
            WHERE photo_id = ?
              AND NOT EXISTS (
                  SELECT 1
                  FROM library_images AS li
                  WHERE li.image_id = images.id
              )
              AND NOT EXISTS (
                  SELECT 1
                  FROM project_images AS pi
                  WHERE pi.image_id = images.id
              );
        )";

        if (sqlite3_prepare_v2(m_db,
                               removeOrphanImageSql,
                               -1,
                               &stmt,
                               nullptr)
            != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare orphan image removal: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        if (sqlite3_bind_int64(stmt,
                               1,
                               static_cast<int64_t>(photoId.value())) != SQLITE_OK
            || sqlite3_step(stmt) != SQLITE_DONE) {
                NF_LOG_ERROR("can't remove orphan image: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return false;
        }
        sqlite3_finalize(stmt);

        constexpr auto updateSql =
                "UPDATE projects SET modified_date = unixepoch() WHERE id = ?;";
        if (sqlite3_prepare_v2(m_db, updateSql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare project modified date update: "
                             << sqlite3_errmsg(m_db));
                return false;
        }

        if (sqlite3_bind_int64(stmt, 1, projectId) != SQLITE_OK
            || sqlite3_step(stmt) != SQLITE_DONE) {
                NF_LOG_ERROR("can't update project modified date: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return false;
        }
        sqlite3_finalize(stmt);

        return true;
}

NfImageRecords NfDatabase::getProjectImages(int64_t projectId) const
{
        NfImageRecords images;
        constexpr auto sql = R"(
            SELECT i.file_name,
                   i.file_size,
                   i.format,
                   i.datetime_taken,
                   f.path,
                   i.favorite,
                   i.rating,
                   pi.pick_status
            FROM project_images AS pi
            JOIN images AS i ON i.id = pi.image_id
            JOIN folders AS f ON f.id = i.folder_id
            WHERE pi.project_id = ?
            ORDER BY f.path, i.file_name COLLATE NOCASE;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare project image query: "
                             << sqlite3_errmsg(m_db));
                return images;
        }

        sqlite3_bind_int64(stmt, 1, projectId);
        int result = SQLITE_OK;
        while ((result = sqlite3_step(stmt)) == SQLITE_ROW) {
                int index = 0;
                const auto* fileName = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, index++));
                const auto fileSize = static_cast<std::uintmax_t>(
                        sqlite3_column_int64(stmt, index++));
                const auto format = static_cast<NfPhoto::PhotoFormat>(
                        sqlite3_column_int(stmt, index++));
                const auto dateTaken = sqliteColumnTimePoint(stmt, index++);
                const auto* folderPath = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, index++));
                const bool favorite = sqlite3_column_int(stmt, index++) != 0;
                const int rating = sqlite3_column_type(stmt, index) == SQLITE_NULL
                        ? 0
                        : sqlite3_column_int(stmt, index);
                ++index;
                const int pickStatus = sqlite3_column_int(stmt, index++);

                images.push_back({
                        .path = folderPath && fileName
                                ? NfFileUtils::pathFromUtf8(folderPath)
                                        / NfFileUtils::pathFromUtf8(fileName)
                                : std::filesystem::path{},
                        .name = fileName ? fileName : "",
                        .sizeOnDisk = fileSize,
                        .format = format,
                        .dateTaken = dateTaken,
                        .favorite = favorite,
                        .rating = rating,
                        .pickStatus = pickStatus
                });
        }

        if (result != SQLITE_DONE)
                NF_LOG_ERROR("can't query project images: " << sqlite3_errmsg(m_db));
        sqlite3_finalize(stmt);
        return images;
}

/*std::vector<std::unique_ptr<NfRepresentationRecord>>
NfDatabase::getRepresentations(int libraryId) const
{
}*/

void NfDatabase::populateSourceData(NfRepresentationRecord *record)
{
        using RepresentationType = NfLibraryRepresentation::RepresentationType;
        switch (static_cast<RepresentationType>(record->type)) {
        case RepresentationType::DateTime:
                record->sourceData = std::make_unique<NfDatetimeSourceRecord>();
                loadDateTimeSource(record->sourceData.get(), record->libraryId);
                break;
        case RepresentationType::Canonical:
                record->sourceData = std::make_unique<NfCanonicalSourceRecord>();
                loadCanonicalSource(record->sourceData.get(), record->libraryId);
                break;
        case RepresentationType::Equipment:
                record->sourceData = std::make_unique<NfEquipmentSourceRecord>();
                loadEquipmentSource(record->sourceData.get(), record->libraryId);
                break;
        case RepresentationType::Collections:
                record->sourceData = std::make_unique<NfCollectionsSourceRecord>();
                loadCollectionsSource(record->sourceData.get(), record->libraryId);
                break;
        case RepresentationType::Keywords:
                record->sourceData = std::make_unique<NfKeywordsSourceRecord>();
                loadKeywordsSource(record->sourceData.get(), record->libraryId);
                break;
        }
}

void NfDatabase::loadDateTimeSource(NfSourceRecord *source, int64_t libraryId)
{
        NF_LOG_DEBUG("called");
        auto* record = static_cast<NfDatetimeSourceRecord*>(source);

        const char* sql =
                "SELECT i.datetime_taken "
                "FROM images i "
                "WHERE i.datetime_taken IS NOT NULL "
                "AND EXISTS (SELECT 1 FROM library_images li "
                            "WHERE li.image_id = i.id AND li.library_id = ?) "
                "ORDER BY i.datetime_taken;";

        sqlite3_stmt* stmt = nullptr;

        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) == SQLITE_OK) {

                sqlite3_bind_int64(stmt, 1, libraryId);

                while (sqlite3_step(stmt) == SQLITE_ROW) {
                        record->entries.push_back({
                                        sqlite3_column_int64(stmt, 0)
                                });
                }
        }

        sqlite3_finalize(stmt);
}

void NfDatabase::loadCanonicalSource(NfSourceRecord* source, int64_t libraryId)
{
        auto* record = static_cast<NfCanonicalSourceRecord*>(source);
        const char* sql =
                "SELECT f.id, f.path, COUNT(i.id) "
                "FROM folders f "
                "JOIN library_folders lf ON lf.folder_id = f.id "
                "LEFT JOIN images i ON i.folder_id = f.id "
                "AND EXISTS (SELECT 1 FROM library_images li "
                            "WHERE li.image_id = i.id AND li.library_id = ?) "
                "WHERE lf.library_id = ? "
                "GROUP BY f.id, f.path "
                "ORDER BY f.path ASC;";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_int64(stmt, 1, libraryId);
                sqlite3_bind_int64(stmt, 2, libraryId);
                while (sqlite3_step(stmt) == SQLITE_ROW) {
                        auto id = sqlite3_column_int(stmt, 0);
                        const auto* path = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
                        record->folders.push_back({
                                id,
                                path ? path : "",
                                sqlite3_column_int64(stmt, 2)
                        });
                }
        } else {
                // Log sqlite3_errmsg(m_db)
        }

        sqlite3_finalize(stmt);
}

void NfDatabase::loadEquipmentSource(NfSourceRecord *source, int64_t libraryId)
{
        auto* record = static_cast<NfEquipmentSourceRecord*>(source);

        // Load only Cameras that have associated images
        const char* sqlCameras =
                "SELECT c.id, c.maker, c.model, COUNT(DISTINCT i.id) "
                "FROM cameras c "
                "INNER JOIN images i ON c.id = i.camera_id "
                "INNER JOIN library_images li ON li.image_id = i.id "
                "WHERE li.library_id = ? "
                "GROUP BY c.id, c.maker, c.model "
                "ORDER BY c.maker ASC, c.model ASC;";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sqlCameras, -1, &stmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_int64(stmt, 1, libraryId);
                while (sqlite3_step(stmt) == SQLITE_ROW) {
                        int id = sqlite3_column_int(stmt, 0);
                        const char* maker = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
                        const char* model = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
                                record->cameras.push_back({id,
                                                           maker ? maker : "",
                                                           model ? model : "",
                                                           sqlite3_column_int64(stmt, 3)});
                }
        }
        sqlite3_finalize(stmt);

        // Load only Lenses that have associated images
        const char* sqlLenses =
                "SELECT l.id, l.name, COUNT(DISTINCT i.id) "
                "FROM lenses l "
                "INNER JOIN images i ON l.id = i.lens_id "
                "INNER JOIN library_images li ON li.image_id = i.id "
                "WHERE li.library_id = ? "
                "GROUP BY l.id, l.name "
                "ORDER BY l.name ASC;";

        if (sqlite3_prepare_v2(m_db, sqlLenses, -1, &stmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_int64(stmt, 1, libraryId);
                while (sqlite3_step(stmt) == SQLITE_ROW) {
                        auto id = sqlite3_column_int(stmt, 0);
                        const auto* name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));

                        record->lenses.push_back({id,
                                                  name ? name : "",
                                                  sqlite3_column_int64(stmt, 2)});
                }
        }

        sqlite3_finalize(stmt);
}

void NfDatabase::loadCollectionsSource(NfSourceRecord *source, int64_t libraryId)
{
        /*auto* record = static_cast<NfCollectionsSourceRecord*>(source.get());

        // Join collections with image_collections (or images) to find non-empty sets
        // Assuming a many-to-many relationship table 'image_collections'
        const char* sql =
                "SELECT DISTINCT c.id, c.name "
                "FROM collections c "
                "INNER JOIN image_collections ic ON c.id = ic.collection_id "
                "ORDER BY c.name ASC;";

        sqlite3_stmt* stmt;

        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
                while (sqlite3_step(stmt) == SQLITE_ROW) {
                        int id = sqlite3_column_int(stmt, 0);
                        const char* name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));

                        record->collections.push_back({ id, name ? name : "" });
                }
        }

        sqlite3_finalize(stmt);*/
}

void NfDatabase::loadKeywordsSource(NfSourceRecord* source, int64_t libraryId)
{
        auto* record = static_cast<NfKeywordsSourceRecord*>(source);
        constexpr auto sql = R"(
            WITH RECURSIVE visible_keywords(id) AS (
                SELECT DISTINCT ik.keyword_id
                FROM image_keywords AS ik
                JOIN images AS i ON i.id = ik.image_id
                JOIN library_images AS li ON li.image_id = i.id
                WHERE li.library_id = ?
                UNION
                SELECT k.parent_id
                FROM keywords AS k
                JOIN visible_keywords AS visible ON visible.id = k.id
                WHERE k.parent_id IS NOT NULL
            ),
            library_keyword_counts(id, photo_count) AS (
                SELECT ik.keyword_id, COUNT(DISTINCT ik.image_id)
                FROM image_keywords AS ik
                JOIN images AS i ON i.id = ik.image_id
                JOIN library_images AS li ON li.image_id = i.id
                WHERE li.library_id = ?
                GROUP BY ik.keyword_id
            )
            SELECT k.id, k.name, COALESCE(k.parent_id, -1),
                   COALESCE(counts.photo_count, 0)
            FROM keywords AS k
            JOIN visible_keywords AS visible ON visible.id = k.id
            LEFT JOIN library_keyword_counts AS counts ON counts.id = k.id
            ORDER BY k.parent_id IS NOT NULL, k.parent_id, k.name COLLATE NOCASE;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                NF_LOG_ERROR("can't prepare keyword representation query: "
                             << sqlite3_errmsg(m_db));
                return;
        }
        if (sqlite3_bind_int64(stmt, 1, libraryId) != SQLITE_OK
            || sqlite3_bind_int64(stmt, 2, libraryId) != SQLITE_OK) {
                NF_LOG_ERROR("can't bind keyword representation query: "
                             << sqlite3_errmsg(m_db));
                sqlite3_finalize(stmt);
                return;
        }

        int result = SQLITE_OK;
        while ((result = sqlite3_step(stmt)) == SQLITE_ROW) {
                const auto* name = reinterpret_cast<const char*>(
                        sqlite3_column_text(stmt, 1));
                record->keywords.push_back({
                        .id = sqlite3_column_int64(stmt, 0),
                        .name = name ? name : "",
                        .parentId = sqlite3_column_int64(stmt, 2),
                        .photoCount = sqlite3_column_int64(stmt, 3)
                });
        }
        if (result != SQLITE_DONE)
                NF_LOG_ERROR("can't load keyword representation: "
                             << sqlite3_errmsg(m_db));
        sqlite3_finalize(stmt);
}

} // namespace NfCore
