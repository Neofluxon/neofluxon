/**
 * File name: NfImageMetadataModel.cpp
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

#include "NfPhotoMetadataModel.h"
#include "NfContext.h"
#include "NfMetadataAdapter.h"
#include "NfKeywordHierarchyAdapter.h"
#include "NfPhotoId.h"
#include "NfPhotoMetadata.h"
#include "NfUiState.h"
#include "NfUiFolderModeState.h"
#include "NfUiLibraryModeState.h"
#include "NfUiProjectModeState.h"
#include "NfUiBrowserState.h"
#include "core/NfLogger.h"
#include "core/utils/NfFileUtils.h"

#include <QDateTime>
#include <QDebug>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <string>
#include <ranges>

using namespace NfCore;
using namespace NfUi;

namespace NfDesktop {

NfPhotoMetadataModel::NfPhotoMetadataModel(NfContext* ctx, QObject* parent)
        : QAbstractTableModel(parent)
        , m_context{ctx}
        , m_keywordHierarchyAdapter{m_context->keywordHierarchyAdapter}
{
        QObject::connect(m_context->metadataAdapter,
                         &NfMetadataAdapter::metadataReady,
                         this,
                         &NfPhotoMetadataModel::metadataUpdated);
        QObject::connect(m_context->metadataAdapter,
                         &NfMetadataAdapter::metadataUpdated,
                         this,
                         &NfPhotoMetadataModel::metadataUpdateCompleted);

        QObject::connect(m_context->uiState->folderModeState()->browser(),
                         &NfUiBrowserState::currentPhotoChanged,
                         this,
                         &NfPhotoMetadataModel::setPhoto);

        QObject::connect(m_context->uiState->libraryModeState()->browser(),
                         &NfUiBrowserState::currentPhotoChanged,
                         this,
                         &NfPhotoMetadataModel::setPhoto);
        QObject::connect(m_context->uiState->projectModeState()->browser(),
                         &NfUiBrowserState::currentPhotoChanged,
                         this,
                         &NfPhotoMetadataModel::setPhoto);

        QObject::connect(m_keywordHierarchyAdapter,
                         &NfKeywordHierarchyAdapter::hierarchyChanged,
                         this,
                         [this] {
                                 if (m_photo.id().isValid())
                                         m_context->metadataAdapter->getMetadata(
                                                 m_photo);
                         });
        QObject::connect(m_keywordHierarchyAdapter,
                         &NfKeywordHierarchyAdapter::photoKeywordsChanged,
                         this,
                         [this](quint64 photoId) {
                                 if (m_photo.id().isValid()
                                     && m_photo.id().value() == photoId)
                                         m_context->metadataAdapter->getMetadata(
                                                 m_photo);
                         });
}

int NfPhotoMetadataModel::rowCount(const QModelIndex& parent) const
{
        if (parent.isValid())
                return 0;

        return m_items.size();
}

int NfPhotoMetadataModel::columnCount(const QModelIndex& parent) const
{
        if (parent.isValid())
                return 0;

        return 2;
}

QVariant NfPhotoMetadataModel::data(const QModelIndex& index, int role) const
{
        if (!index.isValid() || index.row() < 0
            || index.row() >= m_items.size())
                return QVariant();

        const auto& item = m_items.at(index.row());
        if (role == Qt::DisplayRole) {
                if (index.column() == 0)
                        return item.property;
                else if (index.column() == 1)
                        return item.value;
        } else if (role == Qt::EditRole && index.column() == 1) {
                if (item.property == tr("Rating"))
                        return m_metadata.rating
                                ? QVariant(*m_metadata.rating)
                                : QVariant{};
                if (item.property == tr("Favorite"))
                        return m_metadata.favorite
                                ? QVariant(*m_metadata.favorite)
                                : QVariant{};
                if (item.property == tr("Title"))
                        return QString::fromStdString(m_metadata.title);
                if (item.property == tr("Creator"))
                        return QString::fromStdString(m_metadata.author);
                if (item.property == tr("Copyright"))
                        return QString::fromStdString(m_metadata.license);
                if (item.property == tr("Caption"))
                        return QString::fromStdString(m_metadata.description);
        } else if (role == IsKeywordRowRole) {
                return item.property == tr("Keywords");
        } else if (role == KeywordChipsRole
                   && index.column() == 1
                   && item.property == tr("Keywords")) {
                return QVariant::fromValue(m_metadata.keywordsPaths);
        } else if (role == IsHeaderRole) {
                return item.isHeader;
        }

        return QVariant();
}

bool NfPhotoMetadataModel::setData(const QModelIndex& index,
                                   const QVariant& value,
                                   int role)
{
        if (!index.isValid() || index.column() != 1
            || index.row() < 0 || index.row() >= m_items.size()
            || role != Qt::EditRole)
                return false;

        const auto property = m_items.at(index.row()).property;
        NfPhotoMetadataUpdate update;
        if (property == tr("Rating")) {
                bool ok = false;
                const auto rating = value.toInt(&ok);
                if (!ok || rating < 0 || rating > 5)
                        return false;
                m_metadata.rating = rating;
                update.rating = rating;
                const auto stars = rating;
                m_items[index.row()].value =
                        QString(stars, QChar(u'★'))
                        + QString(5 - stars, QChar(u'☆'));
        } else if (property == tr("Favorite")) {
                m_metadata.favorite = value.toBool();
                update.favorite = m_metadata.favorite;
                m_items[index.row()].value = *m_metadata.favorite
                        ? QStringLiteral("♥") : QStringLiteral("♡");
        } else if (property == tr("Title")) {
                m_metadata.title = value.toString().toStdString();
                update.title = m_metadata.title;
                m_items[index.row()].value = value.toString();
        } else if (property == tr("Creator")) {
                m_metadata.author = value.toString().toStdString();
                update.author = m_metadata.author;
                m_items[index.row()].value = value.toString();
        } else if (property == tr("Copyright")) {
                m_metadata.license = value.toString().toStdString();
                update.license = m_metadata.license;
                m_items[index.row()].value = value.toString();
        } else if (property == tr("Caption")) {
                m_metadata.description = value.toString().toStdString();
                update.description = m_metadata.description;
                m_items[index.row()].value = value.toString();
        } else {
                return false;
        }

        emit dataChanged(index, index, {Qt::DisplayRole, Qt::EditRole});
        const auto persistence =
                m_context->uiState->mode() == NfUiMode::Folders
                ? NfMetadataPersistence::SidecarOnly
                : NfMetadataPersistence::SidecarAndDatabase;
        m_context->metadataAdapter->updateMetadata(m_photo, update, persistence);

        return true;
}

Qt::ItemFlags NfPhotoMetadataModel::flags(const QModelIndex& index) const
{
        auto itemFlags = QAbstractTableModel::flags(index);
        if (!index.isValid() || index.column() != 1
            || index.row() < 0 || index.row() >= m_items.size())
                return itemFlags;

        const auto& key = m_items.at(index.row()).property;
        if (key == tr("Rating") || key == tr("Favorite")
            || key == tr("Title") || key == tr("Caption") || key == tr("Creator")
            || key == tr("Copyright"))
                itemFlags |= Qt::ItemIsEditable;

        return itemFlags;
}

quint64 NfPhotoMetadataModel::photoId() const
{
        return m_photo.id().value();
}

QModelIndex NfPhotoMetadataModel::indexByProperty(const QString& property, int column) const
{
        for (int row = 0; row < rowCount(); row++) {
                if (m_items[static_cast<size_t>(row)].property == property)
                        return index(row, column);
        }

        return {};
}

std::expected<bool, QString>
NfPhotoMetadataModel::addKeyword(const QString& keywordPath)
{
        if (keywordPath.isEmpty())
                return std::unexpected(tr("Keyword cannot be empty"));

        NfPhotoMetadataUpdate update;
        update.keywordPaths.push_back(
                {0, keywordPath.toStdString()});
        update.addKeywords = true;
        m_context->metadataAdapter->updateMetadata(m_photo, update);

        return true;
}

void NfPhotoMetadataModel::removeKeyword(qint64 keywordId)
{
        const auto it = std::ranges::find_if(m_metadata.keywordsPaths,
                                       [keywordId](const auto &keyword) {
                                               return keyword.id == keywordId;
                                       });

        if (it == m_metadata.keywordsPaths.end())
                return;

        NfPhotoMetadataUpdate update;
        update.keywordPaths.push_back(*it);
        m_context->metadataAdapter->updateMetadata(m_photo, update);
}

QString NfPhotoMetadataModel::metadataUpdateErrorMessage(NfMetadataUpdateError error) const
{
        switch (error) {
        case NfMetadataUpdateError::None:
                return {};
        case NfMetadataUpdateError::SidecarAccess:
                return tr("Could not access the metadata sidecar.");
        case NfMetadataUpdateError::SidecarWrite:
                return tr("Could not write the metadata sidecar.");
        case NfMetadataUpdateError::DatabaseRatingUpdate:
                return tr("Could not update the photo rating.");
        case NfMetadataUpdateError::DatabaseFavoriteUpdate:
                return tr("Could not update the photo favorite status.");
        case NfMetadataUpdateError::DatabaseIptcUpdate:
                return tr("Could not update IPTC metadata.");
        case NfMetadataUpdateError::KeywordUpdate:
                return tr("Keyword path was not found or the photo keyword "
                          "assignment failed.");
        case NfMetadataUpdateError::Cancelled:
                return tr("Metadata update was cancelled.");
        case NfMetadataUpdateError::Unknown:
                return tr("Could not update metadata.");
        }

        return tr("Could not update metadata.");
}

QVariant NfPhotoMetadataModel::headerData(int section,
                                          Qt::Orientation orientation,
                                          int role) const
{
        if (role != Qt::DisplayRole)
                return QVariant();

        if (orientation == Qt::Horizontal) {
                if (section == 0)
                        return tr("Property");
                if (section == 1)
                        return tr("Value");
        }

        return QVariant();
}

void NfPhotoMetadataModel::setPhoto(const NfCore::NfPhoto &photo)
{
        if (m_photo.id() == photo.id())
                return;

        NF_LOG_DEBUG("set photo: " << photo.path());

        m_photo = photo;
        // TODO: implement metadata chache
        m_context->metadataAdapter->getMetadata(m_photo);
}

void NfPhotoMetadataModel::metadataUpdated(const NfPhotoId &photoId,
                                           const NfPhotoMetadata &metadata)
{
        NF_LOG_DEBUG("photoId: " << photoId.isValid());

        if (m_photo.id() != photoId)
                return;

        beginResetModel();
        setupMetadata(metadata);
        endResetModel();
}

void NfPhotoMetadataModel::metadataUpdateCompleted(const NfPhotoId& photoId,
                                                   const NfPhotoMetadataUpdate& update,
                                                   NfMetadataUpdateError error)
{
        if (photoId != m_photo.id() || update.keywordPaths.empty())
                return;

        if (error != NfMetadataUpdateError::None) {
                emit keywordUpdateFailed(metadataUpdateErrorMessage(error));
                return;
        }

        m_context->metadataAdapter->getMetadata(m_photo);
}

void NfPhotoMetadataModel::setupMetadata(const NfCore::NfPhotoMetadata& metadata)
{
        m_metadata = metadata;
        m_items.clear();

        NF_LOG_DEBUG("photo name: " << m_photo.name());

        // Image
        m_items.emplaceBack(tr("Name"),
                            QString::fromStdString(m_photo.name()));
        m_items.emplaceBack(tr("Path"),
                            QString::fromStdString(
                                    NfFileUtils::pathToUtf8(m_photo.path())));
        m_items.emplaceBack(tr("Size"),
                            metadata.fileSize && *metadata.fileSize >= 0
                            ? formatFileSize(
                                      static_cast<std::uint64_t>(*metadata.fileSize))
                            : QString{});
        m_items.emplaceBack(tr("Format"), QString::fromStdString(metadata.format));
        QString dimensions;
        if (metadata.width && metadata.height)
                dimensions = QStringLiteral("%1 × %2")
                        .arg(*metadata.width)
                        .arg(*metadata.height);
        m_items.emplaceBack(tr("Dimensions"), dimensions);

        // Capture
        m_items.emplaceBack(tr("Date taken"),
                            metadata.dateTaken
                            ? formatDate(*metadata.dateTaken)
                            : QString{});
        m_items.emplaceBack(tr("Camera maker"),
                            QString::fromStdString(metadata.cameraMaker));
        m_items.emplaceBack(tr("Camera model"),
                            QString::fromStdString(metadata.cameraModel));
        m_items.emplaceBack(tr("Lens"),
                            QString::fromStdString(metadata.lens));
        QString cameraAspectRatio;
        if (metadata.cameraAspectRatio && *metadata.cameraAspectRatio > 0.0) {
                const auto ratio = *metadata.cameraAspectRatio;
                if (std::abs(ratio - 1.5) < 0.005)
                        cameraAspectRatio = QStringLiteral("3:2");
                else if (std::abs(ratio - 1.0) < 0.005)
                        cameraAspectRatio = QStringLiteral("1:1");
                else if (std::abs(ratio - (4.0 / 3.0)) < 0.005)
                        cameraAspectRatio = QStringLiteral("4:3");
                else if (std::abs(ratio - (16.0 / 9.0)) < 0.005)
                        cameraAspectRatio = QStringLiteral("16:9");
                else if (std::abs(ratio - 1.25) < 0.005)
                        cameraAspectRatio = QStringLiteral("5:4");
                else if (std::abs(ratio - (7.0 / 6.0)) < 0.005)
                        cameraAspectRatio = QStringLiteral("7:6");
                else if (std::abs(ratio - 1.2) < 0.005)
                        cameraAspectRatio = QStringLiteral("6:5");
                else if (std::abs(ratio - 1.4) < 0.005)
                        cameraAspectRatio = QStringLiteral("7:5");
                else
                        cameraAspectRatio = QStringLiteral("%1:1")
                                .arg(ratio, 0, 'f', 2);
        }
        m_items.emplaceBack(tr("Aspect ratio"), cameraAspectRatio);
        m_items.emplaceBack(tr("ISO"),
                            metadata.iso && *metadata.iso >= 0
                            ? QString::number(*metadata.iso)
                            : QString{});
        m_items.emplaceBack(tr("Aperture"),
                            metadata.aperture && *metadata.aperture > 0.0
                            ? QStringLiteral("f/%1")
                            .arg(*metadata.aperture, 0, 'f', 1)
                            : QString{});
        m_items.emplaceBack(tr("Shutter speed"),
                            metadata.shutterSpeed
                            ? formatShutterSpeed(*metadata.shutterSpeed)
                            : QString{});
        m_items.emplaceBack(tr("Focal length"),
                            metadata.focalLength && *metadata.focalLength > 0.0
                            ? QStringLiteral("%1 mm")
                            .arg(*metadata.focalLength, 0, 'f', 0)
                            : QString{});

        // Location
        if (metadata.hasGps && metadata.latitude && metadata.longitude) {
                m_items.emplaceBack(tr("Latitude"),
                                    QString::number(*metadata.latitude, 'f', 6));
                m_items.emplaceBack(tr("Longitude"),
                                    QString::number(*metadata.longitude, 'f', 6));
                if (metadata.altitude)
                        m_items.emplaceBack(tr("Altitude"),
                                            QStringLiteral("%1 m")
                                            .arg(*metadata.altitude, 0, 'f', 1));
        }

        // Organization
        QString rating;
        if (metadata.rating) {
                const auto stars = std::clamp(*metadata.rating, 0, 5);
                rating = QString(stars, QChar(u'★'))
                        + QString(5 - stars, QChar(u'☆'));
        }
        m_items.emplaceBack(tr("Rating"), rating);
        m_items.emplaceBack(tr("Favorite"),
                            metadata.favorite
                            ? (*metadata.favorite
                               ? QStringLiteral("♥")
                               : QStringLiteral("♡"))
                            : QString{});

        // Description
        m_items.emplaceBack(tr("Title"),
                            QString::fromStdString(metadata.title));
        m_items.emplaceBack(tr("Caption"),
                            QString::fromStdString(metadata.description));
        m_items.emplaceBack(tr("Creator"),
                            QString::fromStdString(metadata.author));
        m_items.emplaceBack(tr("Copyright"),
                            QString::fromStdString(metadata.license));
        QStringList keywordPaths;
        for (const auto& keywordPath : metadata.keywordsPaths)
                keywordPaths.push_back(QString::fromStdString(keywordPath.path));
        m_items.emplaceBack(tr("Keywords"),
                            keywordPaths.join(QStringLiteral(", ")));

        // Technical
        m_items.emplaceBack(tr("Bit depth"),
                            metadata.bitDepth && *metadata.bitDepth > 0
                            ? QString::number(*metadata.bitDepth)
                            : QString{});
        m_items.emplaceBack(tr("Color space"),
                            QString::fromStdString(metadata.colorSpace));
        m_items.emplaceBack(tr("Orientation"),
                            metadata.orientation
                            ? QString::number(*metadata.orientation)
                            : QString{});
        m_items.emplaceBack(tr("EXIF"),
                            metadata.hasExif ? tr("Yes") : tr("No"));
}

QString NfPhotoMetadataModel::formatFileSize(std::uint64_t size)
{
        if (size < 1024)
                return QStringLiteral("%1 B").arg(size);

        if (size < 1024 * 1024)
                return QStringLiteral("%1 KB")
                        .arg(size / 1024.0, 0, 'f', 1);

        if (size < 1024ULL * 1024 * 1024)
                return QStringLiteral("%1 MB")
                        .arg(size / (1024.0 * 1024.0), 0, 'f', 1);

        return QStringLiteral("%1 GB")
                .arg(size / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);
}

QString NfPhotoMetadataModel::formatDate(const std::chrono::system_clock::time_point& date)
{
        const auto time = std::chrono::system_clock::to_time_t(date);
        const auto localTime = QDateTime::fromSecsSinceEpoch(time);

        return localTime.toString(QStringLiteral("yyyy-MM-dd hh:mm:ss"));
}

QString NfPhotoMetadataModel::formatShutterSpeed(double seconds)
{
        if (seconds <= 0.0)
                return {};

        if (seconds >= 1.0)
                return QStringLiteral("%1 s")
                        .arg(seconds, 0, 'f', seconds < 10.0 ? 1 : 0);

        const auto denominator = std::round(1.0 / seconds);

        return QStringLiteral("1/%1 s")
                .arg(static_cast<int>(denominator));
}

} // namespace NfDesktop
