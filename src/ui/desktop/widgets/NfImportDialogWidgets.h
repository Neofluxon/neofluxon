/**
 * File name: NfImportDialogWidgets.h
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

#ifndef NF_IMPORT_DIALOG_WIDGETS_H
#define NF_IMPORT_DIALOG_WIDGETS_H

#include "core/NfPhotoSource.h"
#include "core/projects/NfProjectData.h"

#include <QWidget>
#include <QString>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <vector>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QTabWidget;
class QTextEdit;

namespace NfCore {
class NfLibrary;
}

namespace NfUi {
struct NfContext;
}

namespace NfDesktop {

struct NfImportMetadataOptions
{
        bool loadSidecars{true};
        bool overwriteExisting{false};
};

struct NfBulkMetadataOptions
{
        std::optional<int> rating;
        std::optional<bool> favorite;
        std::optional<QString> title;
        std::optional<QString> creator;
        std::optional<QString> copyright;
        std::optional<QString> keywords;
        std::optional<QString> caption;
};

class NfImportMetadataWidget : public QWidget
{
        Q_OBJECT

public:
        explicit NfImportMetadataWidget(QWidget* parent = nullptr);
        NfImportMetadataOptions sidecarOptions() const;
        NfBulkMetadataOptions bulkOptions() const;

private:
        QCheckBox* m_loadSidecars{nullptr};
        QCheckBox* m_overwriteExisting{nullptr};
        QCheckBox* m_setRating{nullptr};
        QComboBox* m_rating{nullptr};
        QCheckBox* m_setFavorite{nullptr};
        QComboBox* m_favorite{nullptr};
};

class NfImportIptcMetadataWidget : public QWidget
{
        Q_OBJECT

public:
        explicit NfImportIptcMetadataWidget(QWidget* parent = nullptr);
        NfBulkMetadataOptions options() const;

private:
        QCheckBox* m_setTitle{nullptr};
        QLineEdit* m_title{nullptr};
        QCheckBox* m_setCreator{nullptr};
        QLineEdit* m_creator{nullptr};
        QCheckBox* m_setCopyright{nullptr};
        QLineEdit* m_copyright{nullptr};
        QCheckBox* m_setKeywords{nullptr};
        QLineEdit* m_keywords{nullptr};
        QCheckBox* m_setCaption{nullptr};
        QLineEdit* m_caption{nullptr};
};

class NfImportTabsWidget : public QWidget
{
        Q_OBJECT

public:
        explicit NfImportTabsWidget(QWidget* generalWidget,
                                    QWidget* parent = nullptr);
        NfImportMetadataOptions metadataOptions() const;
        NfBulkMetadataOptions bulkMetadataOptions() const;

private:
        NfImportMetadataWidget* m_metadataWidget{nullptr};
        NfImportIptcMetadataWidget* m_iptcMetadataWidget{nullptr};
        QTabWidget* m_tabs{nullptr};
};

class NfImportCurrentProjectGeneralWidget : public QWidget
{
        Q_OBJECT

public:
        NfImportCurrentProjectGeneralWidget(
                const NfCore::NfPhotoSource& source,
                const NfCore::NfProjectData& project,
                QWidget* parent = nullptr);
        NfCore::NfPhotoSource source() const;

private:
        NfCore::NfPhotoSource m_source;
        QLineEdit* m_sourcePathEdit{nullptr};
};

class NfImportLibraryGeneralWidget : public QWidget
{
        Q_OBJECT

public:
        NfImportLibraryGeneralWidget(
                const NfCore::NfPhotoSource& source,
                const std::vector<std::unique_ptr<NfCore::NfLibrary>>& libraries,
                std::int64_t currentLibraryId,
                QWidget* parent = nullptr);
        std::filesystem::path sourceFolder() const;
        std::int64_t selectedLibraryId() const;

private:
        QComboBox* m_libraryCombo{nullptr};
        QLineEdit* m_sourcePathEdit{nullptr};
};

class NfImportNewProjectGeneralWidget : public QWidget
{
        Q_OBJECT

public:
        NfImportNewProjectGeneralWidget(
                const NfCore::NfPhotoSource& source,
                const NfUi::NfContext& context,
                QWidget* parent = nullptr);
        NfCore::NfPhotoSource source() const;
        std::optional<NfCore::NfProjectData> createProject();

private:
        const NfUi::NfContext& m_context;
        QLineEdit* m_nameEdit{nullptr};
        QLineEdit* m_pathEdit{nullptr};
        QLineEdit* m_folderNameEdit{nullptr};
        QLineEdit* m_sourcePathEdit{nullptr};
        QTextEdit* m_descriptionEdit{nullptr};
        QLabel* m_errorLabel{nullptr};
};

} // namespace NfDesktop

#endif // NF_IMPORT_DIALOG_WIDGETS_H
