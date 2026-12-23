/**
 * File name: NfUiState.cpp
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

#include "NfUiState.h"
#include "NfUiProjectModeState.h"
#include "NfUiProjectsModeState.h"
#include "NfUiFolderModeState.h"
#include "NfUiLibraryModeState.h"
#include "NfUiBrowserState.h"
#include "core/NfApplicationPaths.h"
#include "core/library/NfLibraryRepresentation.h"
#include "core/projects/NfProjectQuery.h"
#include "core/utils/NfFileUtils.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStringList>

#include <algorithm>
#include <set>
#include <variant>
#include <vector>

using namespace NfCore;

namespace NfUi {

namespace {

QString pathToString(const std::filesystem::path& path)
{
        const auto utf8Path = path.u8string();
        return QString::fromUtf8(reinterpret_cast<const char*>(utf8Path.data()),
                                 static_cast<qsizetype>(utf8Path.size()));
}

QString settingsFilePath()
{
        const auto configPath = NfApplicationPaths().configDirectory() /
                                "ui-state.ini";
        return pathToString(configPath);
}

QVariant settingValue(QSettings& settings,
                      const QString& key,
                      const QString& legacyKey,
                      const QVariant& defaultValue = {})
{
        if (settings.contains(key))
                return settings.value(key);
        return settings.value(legacyKey, defaultValue);
}

std::filesystem::path stringToPath(const QString& path)
{
        const auto utf8Path = path.toUtf8();
        return NfFileUtils::pathFromUtf8(
                std::string_view{utf8Path.constData(),
                                 static_cast<std::size_t>(utf8Path.size())});
}

void saveBrowserState(QSettings& settings,
                      const QString& key,
                      const NfUiBrowserState* state)
{
        settings.setValue(key + QStringLiteral("/viewMode"),
                          static_cast<int>(state->viewMode()));
        settings.setValue(key + QStringLiteral("/currentPhoto"),
                          pathToString(state->currentPhoto().path()));
        settings.setValue(key + QStringLiteral("/scanRecursively"),
                          state->scanRecursively());

        QStringList formats;
        const auto& filter = state->formatFilter();
        if (filter.contains(NfPhoto::PhotoFormat::Raw))
                formats.append(QStringLiteral("raw"));
        if (filter.contains(NfPhoto::PhotoFormat::Jpeg))
                formats.append(QStringLiteral("jpeg"));
        if (filter.contains(NfPhoto::PhotoFormat::Png))
                formats.append(QStringLiteral("png"));
        settings.setValue(key + QStringLiteral("/formatFilter"), formats);

        QStringList ratings;
        for (const auto rating : state->ratingFilter())
                ratings.append(QString::number(rating));
        settings.setValue(key + QStringLiteral("/ratingFilter"), ratings);

        QStringList pickStatuses;
        for (const auto status : state->pickStatusFilter())
                pickStatuses.append(QString::number(status));
        settings.setValue(key + QStringLiteral("/pickStatusFilter"), pickStatuses);
        settings.setValue(key + QStringLiteral("/favoriteFilter"),
                          state->favoriteFilter());

        std::vector<int> sortFields;
        for (const auto field : state->sortingFields())
                sortFields.push_back(static_cast<int>(field));
        std::sort(sortFields.begin(), sortFields.end());
        QStringList serializedSortFields;
        for (const auto field : sortFields)
                serializedSortFields.append(QString::number(field));
        settings.setValue(key + QStringLiteral("/sortingFields"),
                          serializedSortFields);
        settings.setValue(key + QStringLiteral("/sortOrder"),
                          static_cast<int>(state->sortOrder()));
}

void restoreBrowserState(QSettings& settings,
                         const QString& key,
                         const QString& legacyKey,
                         NfUiBrowserState* state)
{
        const auto viewMode = settingValue(
                settings, key + QStringLiteral("/viewMode"),
                legacyKey + QStringLiteral("/viewMode"),
                static_cast<int>(NfUiBrowserState::ViewMode::Grid)).toInt();
        if (viewMode == static_cast<int>(NfUiBrowserState::ViewMode::Preview))
                state->setViewMode(NfUiBrowserState::ViewMode::Preview);
        else
                state->setViewMode(NfUiBrowserState::ViewMode::Grid);

        const auto photoPath = settingValue(
                settings, key + QStringLiteral("/currentPhoto"),
                legacyKey + QStringLiteral("/currentPhoto")).toString();
        if (!photoPath.isEmpty())
                state->setCurrentPhoto(NfPhoto{stringToPath(photoPath)});

        NfUiBrowserState::PhotoFormatFilter filter;
        const auto formats = settingValue(
                settings, key + QStringLiteral("/formatFilter"),
                legacyKey + QStringLiteral("/formatFilter")).toStringList();
        if (formats.contains(QStringLiteral("raw")))
                filter.insert(NfPhoto::PhotoFormat::Raw);
        if (formats.contains(QStringLiteral("jpeg")))
                filter.insert(NfPhoto::PhotoFormat::Jpeg);
        if (formats.contains(QStringLiteral("png")))
                filter.insert(NfPhoto::PhotoFormat::Png);
        state->setFormatFilter(filter);

        state->setScanRecursively(settingValue(
                settings, key + QStringLiteral("/scanRecursively"),
                legacyKey + QStringLiteral("/scanRecursively"), false).toBool());

        const auto intSetFromSettings = [](const QStringList& values) {
                std::set<int> result;
                for (const auto& value : values) {
                        bool ok = false;
                        const auto number = value.toInt(&ok);
                        if (ok)
                                result.insert(number);
                }
                return result;
        };
        state->setRatingFilter(intSetFromSettings(settingValue(
                settings, key + QStringLiteral("/ratingFilter"),
                legacyKey + QStringLiteral("/ratingFilter")).toStringList()));
        state->setPickStatusFilter(intSetFromSettings(settingValue(
                settings, key + QStringLiteral("/pickStatusFilter"),
                legacyKey + QStringLiteral("/pickStatusFilter")).toStringList()));
        state->setFavoriteFilter(settingValue(
                settings, key + QStringLiteral("/favoriteFilter"),
                legacyKey + QStringLiteral("/favoriteFilter"), false).toBool());

        NfUiBrowserState::SortFields sortFields;
        const auto sortFieldValues = settingValue(
                settings, key + QStringLiteral("/sortingFields"),
                legacyKey + QStringLiteral("/sortingFields")).toStringList();
        for (const auto& value : sortFieldValues) {
                bool ok = false;
                const auto rawField = value.toInt(&ok);
                if (ok
                    && rawField >= static_cast<int>(NfUiBrowserState::SortField::Name)
                    && rawField <= static_cast<int>(NfUiBrowserState::SortField::Favorite))
                        sortFields.insert(
                                static_cast<NfUiBrowserState::SortField>(rawField));
        }
        state->setSortFields(sortFields);

        const auto rawSortOrder = settingValue(
                settings, key + QStringLiteral("/sortOrder"),
                legacyKey + QStringLiteral("/sortOrder"),
                static_cast<int>(NfUiBrowserState::SortOrder::Ascending)).toInt();
        state->setSortOrder(
                rawSortOrder == static_cast<int>(NfUiBrowserState::SortOrder::Descending)
                        ? NfUiBrowserState::SortOrder::Descending
                        : NfUiBrowserState::SortOrder::Ascending);
}

void saveProjectQuery(QSettings& settings, const NfProjectQuery& query)
{
        const auto key = QStringLiteral("Project.Query");
        settings.remove(key);
        settings.setValue(key + QStringLiteral("/projectId"),
                          QString::number(static_cast<qlonglong>(query.projectId)));
        settings.setValue(key + QStringLiteral("/hasFilter"),
                          query.filter.has_value());
        if (!query.filter)
                return;

        if (query.filter->favorite)
                settings.setValue(key + QStringLiteral("/favorite"),
                                  *query.filter->favorite);
        if (query.filter->rating)
                settings.setValue(key + QStringLiteral("/rating"),
                                  *query.filter->rating);
        if (query.filter->pickFlags)
                settings.setValue(key + QStringLiteral("/pickFlags"),
                                  *query.filter->pickFlags);
}

void restoreProjectQuery(QSettings& settings, NfUiProjectModeState* state)
{
        const auto key = QStringLiteral("Project.Query");
        if (!settings.contains(key + QStringLiteral("/projectId")))
                return;

        bool ok = false;
        NfProjectQuery query;
        query.projectId = settings.value(key + QStringLiteral("/projectId"))
                                  .toString().toLongLong(&ok);
        if (!ok)
                return;

        if (settings.value(key + QStringLiteral("/hasFilter")).toBool()) {
                NfPhotoFilter filter;
                if (settings.contains(key + QStringLiteral("/favorite")))
                        filter.favorite = settings.value(
                                key + QStringLiteral("/favorite")).toBool();
                if (settings.contains(key + QStringLiteral("/rating"))) {
                        const auto rating = settings.value(
                                key + QStringLiteral("/rating")).toInt(&ok);
                        if (!ok)
                                return;
                        filter.rating = rating;
                }
                if (settings.contains(key + QStringLiteral("/pickFlags"))) {
                        const auto pickFlags = settings.value(
                                key + QStringLiteral("/pickFlags")).toInt(&ok);
                        if (!ok)
                                return;
                        filter.pickFlags = pickFlags;
                }
                query.filter = filter;
        }

        state->setQuery(query);
}

void saveLibraryQuery(QSettings& settings, const NfLibraryQuery& query)
{
        const auto key = QStringLiteral("Library.Query");
        settings.remove(key);
        settings.setValue(key + QStringLiteral("/libraryId"),
                          QString::number(static_cast<qlonglong>(query.libraryId)));
        settings.setValue(key + QStringLiteral("/representationType"),
                          static_cast<int>(query.representationType));

        const auto& value = query.queryValue;
        if (std::holds_alternative<std::monostate>(value)) {
                settings.setValue(key + QStringLiteral("/valueType"), QStringLiteral("none"));
        } else if (const auto* intValue = std::get_if<int>(&value)) {
                settings.setValue(key + QStringLiteral("/valueType"), QStringLiteral("int"));
                settings.setValue(key + QStringLiteral("/value"), *intValue);
        } else if (const auto* int64Value = std::get_if<int64_t>(&value)) {
                settings.setValue(key + QStringLiteral("/valueType"), QStringLiteral("int64"));
                settings.setValue(key + QStringLiteral("/value"),
                                  QString::number(static_cast<qlonglong>(*int64Value)));
        } else if (const auto* stringValue = std::get_if<std::string>(&value)) {
                settings.setValue(key + QStringLiteral("/valueType"), QStringLiteral("string"));
                settings.setValue(key + QStringLiteral("/value"),
                                  QString::fromStdString(*stringValue));
        } else if (const auto* dateRange = std::get_if<NfDateRange>(&value)) {
                settings.setValue(key + QStringLiteral("/valueType"), QStringLiteral("dateRange"));
                settings.setValue(key + QStringLiteral("/startTicks"),
                                  QString::number(static_cast<qlonglong>(dateRange->start_ticks)));
                settings.setValue(key + QStringLiteral("/endTicks"),
                                  QString::number(static_cast<qlonglong>(dateRange->end_ticks)));
        } else if (const auto* equipment = std::get_if<NfEquipmentValue>(&value)) {
                settings.setValue(key + QStringLiteral("/valueType"), QStringLiteral("equipment"));
                settings.setValue(key + QStringLiteral("/equipmentKind"),
                                  static_cast<int>(equipment->kind));
                settings.setValue(key + QStringLiteral("/value"),
                                  QString::number(static_cast<qlonglong>(equipment->id)));
        }
}

void restoreLibraryQuery(QSettings& settings,
                         NfUiLibraryModeState* state)
{
        using RepresentationType = NfLibraryRepresentation::RepresentationType;
        const auto newKey = QStringLiteral("Library.Query");
        const auto legacyKey = QStringLiteral("ui/library/query");
        const auto newRepresentationKey =
                newKey + QStringLiteral("/representationType");
        const auto key = settings.contains(newRepresentationKey)
                                 ? newKey
                                 : legacyKey;
        const auto representationKey = key + QStringLiteral("/representationType");
        if (!settings.contains(representationKey))
                return;

        bool ok = false;
        const auto libraryId = settings.value(key + QStringLiteral("/libraryId"))
                                              .toString().toLongLong(&ok);
        if (!ok)
                return;

        const auto rawRepresentation = settings.value(representationKey).toInt(&ok);
        if (!ok || rawRepresentation < static_cast<int>(RepresentationType::None)
            || rawRepresentation > static_cast<int>(RepresentationType::Keywords))
                return;

        NfLibraryQuery query;
        query.libraryId = libraryId;
        query.representationType = static_cast<RepresentationType>(rawRepresentation);

        const auto valueType = settings.value(key + QStringLiteral("/valueType")).toString();
        if (valueType == QStringLiteral("int")) {
                const auto value = settings.value(key + QStringLiteral("/value")).toInt(&ok);
                if (!ok)
                        return;
                query.queryValue = value;
        } else if (valueType == QStringLiteral("int64")) {
                const auto value = settings.value(key + QStringLiteral("/value"))
                                           .toString().toLongLong(&ok);
                if (!ok)
                        return;
                query.queryValue = static_cast<int64_t>(value);
        } else if (valueType == QStringLiteral("string")) {
                query.queryValue = settings.value(key + QStringLiteral("/value"))
                                           .toString().toStdString();
        } else if (valueType == QStringLiteral("dateRange")) {
                const auto start = settings.value(key + QStringLiteral("/startTicks"))
                                           .toString().toLongLong(&ok);
                if (!ok)
                        return;
                const auto end = settings.value(key + QStringLiteral("/endTicks"))
                                         .toString().toLongLong(&ok);
                if (!ok)
                        return;
                query.queryValue = NfDateRange{start, end};
        } else if (valueType == QStringLiteral("equipment")) {
                const auto rawKind = settings.value(key + QStringLiteral("/equipmentKind")).toInt(&ok);
                if (!ok || (rawKind != static_cast<int>(NfEquipmentValue::Kind::Camera)
                            && rawKind != static_cast<int>(NfEquipmentValue::Kind::Lens)))
                        return;
                const auto id = settings.value(key + QStringLiteral("/value"))
                                        .toString().toLongLong(&ok);
                if (!ok)
                        return;
                query.queryValue = NfEquipmentValue{
                        static_cast<NfEquipmentValue::Kind>(rawKind), id};
        } else if (valueType != QStringLiteral("none")) {
                return;
        }

        state->setQuery(query);
}

} // namespace

NfUiState::NfUiState(QObject* parent)
        : QObject(parent)
        , m_uiMode{NfUiMode::Projects}
        , m_projectModeState{new NfUiProjectModeState(this)}
        , m_projectsModeState{new NfUiProjectsModeState(this)}
        , m_folderModeState{new NfUiFolderModeState(this)}
        , m_libraryModeState{new NfUiLibraryModeState(this)}
{
        QSettings settings(settingsFilePath(), QSettings::IniFormat);

        const auto savedMode = settingValue(
                settings, QStringLiteral("UI/mode"), QStringLiteral("ui/mode"),
                static_cast<int>(NfUiMode::Projects)).toInt();
        if (savedMode >= static_cast<int>(NfUiMode::Projects) &&
            savedMode <= static_cast<int>(NfUiMode::Library))
                m_uiMode = static_cast<NfUiMode>(savedMode);

        const auto folderPath = settingValue(
                settings, QStringLiteral("Folders/path"),
                QStringLiteral("ui/folders/path")).toString();
        if (!folderPath.isEmpty())
                m_folderModeState->setPath(stringToPath(folderPath));

        bool ok = false;
        const auto currentProject = settingValue(
                settings, QStringLiteral("Projects/currentId"),
                QStringLiteral("ui/projects/currentId"))
                                           .toString().toLongLong(&ok);
        if (ok)
                m_projectsModeState->setCurrentProject(currentProject);

        const auto projectId = settingValue(
                settings, QStringLiteral("Project/currentId"),
                QStringLiteral("ui/project/currentId"))
                                       .toString().toLongLong(&ok);
        if (ok)
                m_projectModeState->setProjectId(projectId);
        restoreProjectQuery(settings, m_projectModeState);

        const auto currentLibrary = settingValue(
                settings, QStringLiteral("Library/currentId"),
                QStringLiteral("ui/library/currentId"))
                                            .toString().toLongLong(&ok);
        if (ok)
                m_libraryModeState->setCurrentLibrary(currentLibrary);

        restoreLibraryQuery(settings, m_libraryModeState);
        restoreBrowserState(settings, QStringLiteral("Browser.Folders"),
                            QStringLiteral("ui/folders/browser"),
                            m_folderModeState->browser());
        restoreBrowserState(settings, QStringLiteral("Browser.Library"),
                            QStringLiteral("ui/library/browser"),
                            m_libraryModeState->browser());
        restoreBrowserState(settings, QStringLiteral("Browser.Project"),
                            QStringLiteral("ui/project/browser"),
                            m_projectModeState->browser());
        const auto recursiveScanKey =
                QStringLiteral("Browser.Folders/scanRecursively");
        const auto recursiveScan = settings.contains(recursiveScanKey)
                                           ? settings.value(recursiveScanKey)
                                           : settings.value(
                                                   QStringLiteral("Folders/scanRecursively"),
                                                   settings.value(
                                                           QStringLiteral("ui/folders/scanRecursively"),
                                                           false));
        m_folderModeState->browser()->setScanRecursively(recursiveScan.toBool());

        settings.beginGroup(QStringLiteral("Metadata.Sections"));
        auto metadataKeys = settings.allKeys();
        settings.endGroup();
        if (metadataKeys.empty()) {
                settings.beginGroup(QStringLiteral("ui/metadata/sections"));
                metadataKeys = settings.allKeys();
        } else {
                settings.beginGroup(QStringLiteral("Metadata.Sections"));
        }
        for (const auto& section : metadataKeys)
                m_metadataSectionStates.insert(section, settings.value(section).toBool());
        settings.endGroup();

        QObject::connect(this, &NfUiState::modeChanged,
                         this, &NfUiState::saveState);
        QObject::connect(m_folderModeState,
                         &NfUiFolderModeState::pathChanged,
                         this,
                         &NfUiState::saveState);
        QObject::connect(m_folderModeState->browser(),
                         &NfUiBrowserState::scanRecursivelyChanged,
                         this,
                         &NfUiState::saveState);
        QObject::connect(m_libraryModeState,
                         &NfUiLibraryModeState::currentLibraryChanged,
                         this,
                         &NfUiState::saveState);
        QObject::connect(m_libraryModeState,
                         &NfUiLibraryModeState::queryChanged,
                         this,
                         &NfUiState::saveState);
        QObject::connect(m_projectsModeState,
                         &NfUiProjectsModeState::currentProjectChanged,
                         this,
                         &NfUiState::saveState);
        QObject::connect(m_projectModeState,
                         &NfUiProjectModeState::projectIdChanged,
                         this,
                         &NfUiState::saveState);
        QObject::connect(m_projectModeState,
                         &NfUiProjectModeState::queryChanged,
                         this,
                         &NfUiState::saveState);

        const auto connectBrowserState = [this](NfUiBrowserState* browser) {
                QObject::connect(browser,
                                 &NfUiBrowserState::scanRecursivelyChanged,
                                 this,
                                 &NfUiState::saveState);
                QObject::connect(browser,
                                 &NfUiBrowserState::viewModeChanged,
                                 this,
                                 &NfUiState::saveState);
                QObject::connect(browser,
                                 &NfUiBrowserState::currentPhotoChanged,
                                 this,
                                 &NfUiState::saveState);
                QObject::connect(browser,
                                 &NfUiBrowserState::formatFilterChanged,
                                 this,
                                 &NfUiState::saveState);
                QObject::connect(browser,
                                 &NfUiBrowserState::ratingFilterChanged,
                                 this,
                                 &NfUiState::saveState);
                QObject::connect(browser,
                                 &NfUiBrowserState::pickStatusFilterChanged,
                                 this,
                                 &NfUiState::saveState);
                QObject::connect(browser,
                                 &NfUiBrowserState::favoriteFilterChanged,
                                 this,
                                 &NfUiState::saveState);
                QObject::connect(browser,
                                 &NfUiBrowserState::sortingUpdated,
                                 this,
                                 &NfUiState::saveState);
        };
        connectBrowserState(m_folderModeState->browser());
        connectBrowserState(m_libraryModeState->browser());
        connectBrowserState(m_projectModeState->browser());
}

NfUiBrowserState* NfUiState::browserState() const
{
        switch (mode()) {
        case NfUi::NfUiMode::Folders:
                return folderModeState()->browser();
        case NfUi::NfUiMode::Library:
                return libraryModeState()->browser();
        case NfUi::NfUiMode::Project:
                return projectModeState()->browser();
        default:
                return nullptr;
        }
}

NfUiProjectModeState* NfUiState::projectModeState() const
{
        return m_projectModeState;
}

NfUiProjectsModeState* NfUiState::projectsModeState() const
{
        return m_projectsModeState;
}

NfUiFolderModeState* NfUiState::folderModeState() const
{
        return m_folderModeState;
}

NfUiLibraryModeState* NfUiState::libraryModeState() const
{
        return m_libraryModeState;
}

NfUiMode NfUiState::mode() const
{
        return m_uiMode;
}

bool NfUiState::metadataSectionExpanded(const QString& section) const
{
        return m_metadataSectionStates.value(section, false);
}

void NfUiState::setMetadataSectionExpanded(const QString& section, bool expanded)
{
        if (m_metadataSectionStates.value(section, false) == expanded &&
            m_metadataSectionStates.contains(section))
                return;

        m_metadataSectionStates.insert(section, expanded);
        saveState();
}

void NfUiState::saveState()
{
        const auto path = settingsFilePath();
        const auto directory = QFileInfo(path).absolutePath();
        if (!QDir().mkpath(directory)) {
                qWarning() << "Could not create UI settings directory:" << directory;
                return;
        }

        QSettings settings(path, QSettings::IniFormat);
        settings.remove(QStringLiteral("ui"));
        settings.setValue(QStringLiteral("UI/mode"), static_cast<int>(m_uiMode));
        settings.setValue(QStringLiteral("Folders/path"),
                          pathToString(m_folderModeState->path()));
        settings.remove(QStringLiteral("Folders/scanRecursively"));
        settings.setValue(QStringLiteral("Projects/currentId"),
                          QString::number(static_cast<qlonglong>(
                                  m_projectsModeState->currentProject())));
        settings.setValue(QStringLiteral("Project/currentId"),
                          QString::number(static_cast<qlonglong>(
                                  m_projectModeState->projectId())));
        saveProjectQuery(settings, m_projectModeState->query());
        settings.setValue(QStringLiteral("Library/currentId"),
                          QString::number(static_cast<qlonglong>(
                                  m_libraryModeState->currentLibrary())));
        saveLibraryQuery(settings, m_libraryModeState->query());
        saveBrowserState(settings, QStringLiteral("Browser.Folders"),
                         m_folderModeState->browser());
        saveBrowserState(settings, QStringLiteral("Browser.Library"),
                         m_libraryModeState->browser());
        saveBrowserState(settings, QStringLiteral("Browser.Project"),
                         m_projectModeState->browser());
        settings.remove(QStringLiteral("Metadata.Sections"));
        for (auto it = m_metadataSectionStates.cbegin();
             it != m_metadataSectionStates.cend(); ++it) {
                settings.setValue(QStringLiteral("Metadata.Sections/") + it.key(),
                                  it.value());
        }

        settings.sync();

        if (settings.status() != QSettings::NoError)
                qWarning() << "Could not save UI state to" << path;
}

void NfUiState::setMode(NfUiMode mode)
{
        if (m_uiMode == mode)
                return;

        m_uiMode = mode;
        emit modeChanged(m_uiMode);
}

} // namespace NfUi
