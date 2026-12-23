/**
 * File name: NfImportDialogWidgets.cpp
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

#include "NfImportDialogWidgets.h"
#include "NfQtPathUtils.h"
#include "NfContext.h"
#include "NfProjectsAdapter.h"
#include "NfUiProjectsModeState.h"
#include "NfUiState.h"
#include "core/NfErrorCode.h"
#include "core/library/NfLibrary.h"
#include "core/projects/NfProjectInfo.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QFrame>
#include <QScrollArea>
#include <QSizePolicy>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>

namespace NfDesktop {

NfImportMetadataWidget::NfImportMetadataWidget(QWidget* parent)
        : QWidget(parent)
{
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(10);

        auto* sidecarHeading = new QLabel(tr("SIDECAR METADATA"), this);
        sidecarHeading->setObjectName(QStringLiteral("ImportSectionHeading"));
        layout->addWidget(sidecarHeading);

        m_loadSidecars = new QCheckBox(
                tr("Load metadata from XMP sidecars"), this);
        m_loadSidecars->setChecked(true);
        layout->addWidget(m_loadSidecars);

        m_overwriteExisting = new QCheckBox(
                tr("Overwrite existing metadata values"), this);
        auto* overwriteLayout = new QHBoxLayout;
        overwriteLayout->setContentsMargins(24, 0, 0, 0);
        overwriteLayout->addWidget(m_overwriteExisting);
        overwriteLayout->addStretch();
        layout->addLayout(overwriteLayout);
        QObject::connect(m_loadSidecars, &QCheckBox::toggled,
                         m_overwriteExisting, &QCheckBox::setEnabled);

        auto* hint = new QLabel(
                tr("Includes ratings, favorites and IPTC metadata."),
                this);
        hint->setObjectName(QStringLiteral("ImportMetadataHint"));
        hint->setWordWrap(true);
        layout->addWidget(hint);

        auto* divider = new QFrame(this);
        divider->setObjectName(QStringLiteral("ImportMetadataDivider"));
        divider->setFrameShape(QFrame::HLine);
        layout->addSpacing(4);
        layout->addWidget(divider);
        layout->addSpacing(4);

        auto* bulkHeading = new QLabel(
                tr("APPLY TO EVERY IMPORTED PHOTO"), this);
        bulkHeading->setObjectName(QStringLiteral("ImportSectionHeading"));
        layout->addWidget(bulkHeading);

        auto* form = new QGridLayout;
        form->setHorizontalSpacing(12);
        form->setVerticalSpacing(8);

        auto* sidecarFieldsHeading = new QLabel(tr("SIDECAR FIELDS"), this);
        sidecarFieldsHeading->setObjectName(
                QStringLiteral("ImportSubsectionHeading"));
        layout->addWidget(sidecarFieldsHeading);

        m_setRating = new QCheckBox(tr("Set rating"), this);
        m_rating = new QComboBox(this);
        m_rating->setObjectName(QStringLiteral("ImportMetadataRating"));
        m_rating->addItem(QStringLiteral("☆☆☆☆☆"), 0);
        m_rating->addItem(QStringLiteral("★☆☆☆☆"), 1);
        m_rating->addItem(QStringLiteral("★★☆☆☆"), 2);
        m_rating->addItem(QStringLiteral("★★★☆☆"), 3);
        m_rating->addItem(QStringLiteral("★★★★☆"), 4);
        m_rating->addItem(QStringLiteral("★★★★★"), 5);
        form->addWidget(m_setRating, 0, 0);
        form->addWidget(m_rating, 0, 1);

        m_setFavorite = new QCheckBox(tr("Set favorite"), this);
        m_favorite = new QComboBox(this);
        m_favorite->setObjectName(QStringLiteral("ImportMetadataFavorite"));
        m_favorite->addItem(tr("Yes"), true);
        m_favorite->addItem(tr("No"), false);
        form->addWidget(m_setFavorite, 1, 0);
        form->addWidget(m_favorite, 1, 1);
        layout->addLayout(form);

        layout->addStretch();
}

NfImportMetadataOptions NfImportMetadataWidget::sidecarOptions() const
{
        return {
                .loadSidecars = m_loadSidecars->isChecked(),
                .overwriteExisting = m_loadSidecars->isChecked()
                        && m_overwriteExisting->isChecked()
        };
}

NfBulkMetadataOptions NfImportMetadataWidget::bulkOptions() const
{
        NfBulkMetadataOptions result;
        if (m_setRating->isChecked())
                result.rating = m_rating->currentData().toInt();
        if (m_setFavorite->isChecked())
                result.favorite = m_favorite->currentData().toBool();
        return result;
}

NfImportIptcMetadataWidget::NfImportIptcMetadataWidget(QWidget* parent)
        : QWidget(parent)
{
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(10);

        auto* heading = new QLabel(tr("IPTC METADATA"), this);
        heading->setObjectName(QStringLiteral("ImportSectionHeading"));
        layout->addWidget(heading);

        auto* hint = new QLabel(
                tr("Apply selected IPTC values to every imported photo."),
                this);
        hint->setObjectName(QStringLiteral("ImportMetadataHint"));
        hint->setWordWrap(true);
        layout->addWidget(hint);

        auto* iptcScrollArea = new QScrollArea(this);
        iptcScrollArea->setObjectName(QStringLiteral("ImportIptcScrollArea"));
        iptcScrollArea->setWidgetResizable(true);
        iptcScrollArea->setFrameShape(QFrame::NoFrame);
        iptcScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        iptcScrollArea->setSizePolicy(QSizePolicy::Expanding,
                                      QSizePolicy::Expanding);
        auto* iptcContent = new QWidget(iptcScrollArea);
        iptcContent->setObjectName(QStringLiteral("ImportIptcContent"));
        auto* iptcForm = new QGridLayout(iptcContent);
        iptcForm->setContentsMargins(0, 0, 0, 0);
        iptcForm->setHorizontalSpacing(12);
        iptcForm->setVerticalSpacing(8);

        auto addTextRow = [this, iptcForm](int row,
                                          const QString& objectName,
                                          const QString& label,
                                          QCheckBox*& checkBox,
                                          QLineEdit*& edit) {
                checkBox = new QCheckBox(label, this);
                edit = new QLineEdit(this);
                edit->setObjectName(objectName);
                iptcForm->addWidget(checkBox, row, 0);
                iptcForm->addWidget(edit, row, 1);
        };
        addTextRow(0, QStringLiteral("ImportIptcTitle"),
                   tr("Title"), m_setTitle, m_title);
        addTextRow(1, QStringLiteral("ImportIptcCreator"),
                   tr("Creator"), m_setCreator, m_creator);
        addTextRow(2, QStringLiteral("ImportIptcCopyright"),
                   tr("Copyright"), m_setCopyright, m_copyright);
        addTextRow(3, QStringLiteral("ImportIptcKeywords"),
                   tr("Keywords"), m_setKeywords, m_keywords);
        addTextRow(4, QStringLiteral("ImportIptcCaption"),
                   tr("Caption"), m_setCaption, m_caption);

        iptcScrollArea->setWidget(iptcContent);
        layout->addWidget(iptcScrollArea, 1);
}

NfBulkMetadataOptions NfImportIptcMetadataWidget::options() const
{
        NfBulkMetadataOptions result;
        if (m_setTitle->isChecked())
                result.title = m_title->text();
        if (m_setCreator->isChecked())
                result.creator = m_creator->text();
        if (m_setCopyright->isChecked())
                result.copyright = m_copyright->text();
        if (m_setKeywords->isChecked())
                result.keywords = m_keywords->text();
        if (m_setCaption->isChecked())
                result.caption = m_caption->text();
        return result;
}

NfImportCurrentProjectGeneralWidget::NfImportCurrentProjectGeneralWidget(
        const NfCore::NfPhotoSource& source,
        const NfCore::NfProjectData& project,
        QWidget* parent)
        : QWidget(parent)
        , m_source{source}
{
        setObjectName(QStringLiteral("ImportProjectBody"));
        setAttribute(Qt::WA_StyledBackground);

        auto* bodyLayout = new QVBoxLayout(this);
        bodyLayout->setContentsMargins(0, 0, 0, 0);
        bodyLayout->setSpacing(0);

        auto* infoPanel = new QFrame(this);
        infoPanel->setObjectName(QStringLiteral("ImportProjectInfoPanel"));
        auto* infoLayout = new QVBoxLayout(infoPanel);
        infoLayout->setContentsMargins(16, 14, 16, 14);
        infoLayout->setSpacing(12);

        auto* projectRow = new QWidget(infoPanel);
        projectRow->setObjectName(QStringLiteral("ImportProjectNameRow"));
        projectRow->setAttribute(Qt::WA_StyledBackground);
        auto* projectRowLayout = new QHBoxLayout(projectRow);
        projectRowLayout->setContentsMargins(0, 0, 0, 0);
        projectRowLayout->setSpacing(14);
        auto* projectLabel = new QLabel(tr("Project"), projectRow);
        projectLabel->setObjectName(QStringLiteral("ImportProjectNameLabel"));
        projectLabel->setFixedWidth(96);
        auto* projectNameLabel = new QLabel(QString::fromStdString(project.name),
                                            projectRow);
        projectNameLabel->setObjectName(QStringLiteral("ImportProjectNameValue"));
        projectRowLayout->addWidget(projectLabel);
        projectRowLayout->addWidget(projectNameLabel, 1);
        infoLayout->addWidget(projectRow);

        auto* divider = new QFrame(infoPanel);
        divider->setObjectName(QStringLiteral("ImportProjectInfoDivider"));
        divider->setFixedHeight(1);
        infoLayout->addWidget(divider);

        auto* pathRow = new QWidget(infoPanel);
        pathRow->setObjectName(QStringLiteral("ImportProjectPathRow"));
        pathRow->setAttribute(Qt::WA_StyledBackground);
        auto* pathRowLayout = new QHBoxLayout(pathRow);
        pathRowLayout->setContentsMargins(0, 0, 0, 0);
        pathRowLayout->setSpacing(14);
        auto* projectPathLabel = new QLabel(tr("Project path"), pathRow);
        projectPathLabel->setObjectName(QStringLiteral("ImportProjectPathLabel"));
        projectPathLabel->setFixedWidth(96);
        const auto projectPath = NfUi::NfQtPathUtils::fromPath(project.path);
        auto* projectPathValue = new QLabel(projectPath, pathRow);
        projectPathValue->setObjectName(QStringLiteral("ImportProjectPathValue"));
        projectPathValue->setWordWrap(true);
        projectPathValue->setTextInteractionFlags(Qt::TextSelectableByMouse);
        projectPathValue->setToolTip(projectPath);
        pathRowLayout->addWidget(projectPathLabel);
        pathRowLayout->addWidget(projectPathValue, 1);
        infoLayout->addWidget(pathRow);

        bodyLayout->addWidget(infoPanel);
        bodyLayout->addSpacing(20);

        auto* sourceHeader = new QHBoxLayout;
        auto* sourceLabel = new QLabel(tr("From folder"), this);
        sourceLabel->setObjectName(QStringLiteral("ImportProjectSourceLabel"));
        sourceHeader->addWidget(sourceLabel);
        sourceHeader->addStretch();
        auto* sourceHint = new QLabel(tr("type a path or browse"), this);
        sourceHint->setObjectName(QStringLiteral("ImportProjectSourceHint"));
        sourceHeader->addWidget(sourceHint);
        bodyLayout->addLayout(sourceHeader);
        bodyLayout->addSpacing(8);

        auto* sourceRow = new QHBoxLayout;
        sourceRow->setSpacing(12);
        m_sourcePathEdit = new QLineEdit(this);
        m_sourcePathEdit->setObjectName(QStringLiteral("ImportProjectSourcePath"));
        m_sourcePathEdit->setPlaceholderText(
                tr("Select a folder to import from..."));
        if (const auto* filesystemSource =
                    std::get_if<NfCore::NfFilesystemPhotoSource>(&m_source)) {
                m_sourcePathEdit->setText(
                        NfUi::NfQtPathUtils::fromPath(filesystemSource->path()));
        }
        sourceRow->addWidget(m_sourcePathEdit, 1);
        auto* browseButton = new QPushButton(tr("Browse..."), this);
        browseButton->setObjectName(QStringLiteral("ImportProjectBrowseButton"));
        sourceRow->addWidget(browseButton);
        bodyLayout->addLayout(sourceRow);
        QObject::connect(browseButton, &QPushButton::clicked, this, [this]() {
                const auto folder = QFileDialog::getExistingDirectory(
                        this, tr("Select Source Folder"), m_sourcePathEdit->text());
                if (!folder.isEmpty())
                        m_sourcePathEdit->setText(folder);
        });
}

NfCore::NfPhotoSource NfImportCurrentProjectGeneralWidget::source() const
{
        auto source = m_source;
        const auto path = NfUi::NfQtPathUtils::toPath(m_sourcePathEdit->text());
        if (auto* filesystemSource =
                    std::get_if<NfCore::NfFilesystemPhotoSource>(&source)) {
                filesystemSource->setPath(path);
        } else {
                source = NfCore::NfFilesystemPhotoSource{path};
        }
        return source;
}

NfImportLibraryGeneralWidget::NfImportLibraryGeneralWidget(
        const NfCore::NfPhotoSource& source,
        const std::vector<std::unique_ptr<NfCore::NfLibrary>>& libraries,
        std::int64_t currentLibraryId,
        QWidget* parent)
        : QWidget(parent)
{
        setObjectName(QStringLiteral("ImportLibraryBody"));
        setAttribute(Qt::WA_StyledBackground);

        auto* bodyLayout = new QVBoxLayout(this);
        bodyLayout->setContentsMargins(0, 0, 0, 0);
        bodyLayout->setSpacing(0);

        auto* infoPanel = new QFrame(this);
        infoPanel->setObjectName(QStringLiteral("ImportLibraryInfoPanel"));
        auto* infoLayout = new QVBoxLayout(infoPanel);
        infoLayout->setContentsMargins(16, 14, 16, 14);
        infoLayout->setSpacing(12);

        auto* libraryRow = new QWidget(infoPanel);
        libraryRow->setObjectName(QStringLiteral("ImportLibraryNameRow"));
        libraryRow->setAttribute(Qt::WA_StyledBackground);
        auto* libraryRowLayout = new QHBoxLayout(libraryRow);
        libraryRowLayout->setContentsMargins(0, 0, 0, 0);
        libraryRowLayout->setSpacing(14);

        auto* libraryLabel = new QLabel(tr("Library"), libraryRow);
        libraryLabel->setObjectName(QStringLiteral("ImportLibraryNameLabel"));
        libraryLabel->setFixedWidth(96);
        m_libraryCombo = new QComboBox(libraryRow);
        m_libraryCombo->setObjectName(QStringLiteral("ImportLibraryTargetCombo"));
        int currentLibraryIndex = -1;
        for (const auto& library : libraries) {
                if (!library)
                        continue;
                m_libraryCombo->addItem(
                        QString::fromStdString(library->name()),
                        QVariant::fromValue<qlonglong>(library->id()));
                if (library->id() == currentLibraryId)
                        currentLibraryIndex = m_libraryCombo->count() - 1;
        }
        if (currentLibraryIndex >= 0)
                m_libraryCombo->setCurrentIndex(currentLibraryIndex);
        libraryRowLayout->addWidget(libraryLabel);
        libraryRowLayout->addWidget(m_libraryCombo, 1);
        infoLayout->addWidget(libraryRow);
        bodyLayout->addWidget(infoPanel);

        auto* behaviorHint = new QLabel(
                tr("Photos are indexed in the selected library. "
                   "The source folder and files remain in place."),
                this);
        behaviorHint->setObjectName(QStringLiteral("ImportLibraryBehaviorHint"));
        behaviorHint->setWordWrap(true);
        bodyLayout->addSpacing(10);
        bodyLayout->addWidget(behaviorHint);
        bodyLayout->addSpacing(18);

        auto* sourceHeader = new QHBoxLayout;
        auto* sourceLabel = new QLabel(tr("From folder"), this);
        sourceLabel->setObjectName(QStringLiteral("ImportLibrarySourceLabel"));
        sourceHeader->addWidget(sourceLabel);
        sourceHeader->addStretch();
        auto* sourceHint = new QLabel(tr("type a path or browse"), this);
        sourceHint->setObjectName(QStringLiteral("ImportLibrarySourceHint"));
        sourceHeader->addWidget(sourceHint);
        bodyLayout->addLayout(sourceHeader);
        bodyLayout->addSpacing(8);

        auto* sourceRow = new QHBoxLayout;
        sourceRow->setSpacing(12);
        m_sourcePathEdit = new QLineEdit(this);
        m_sourcePathEdit->setObjectName(QStringLiteral("ImportLibrarySourcePath"));
        m_sourcePathEdit->setPlaceholderText(
                tr("Select a folder to import from..."));
        if (const auto* filesystemSource =
                    std::get_if<NfCore::NfFilesystemPhotoSource>(&source)) {
                m_sourcePathEdit->setText(
                        NfUi::NfQtPathUtils::fromPath(filesystemSource->path()));
        }
        sourceRow->addWidget(m_sourcePathEdit, 1);
        auto* browseButton = new QPushButton(tr("Browse..."), this);
        browseButton->setObjectName(QStringLiteral("ImportLibraryBrowseButton"));
        sourceRow->addWidget(browseButton);
        bodyLayout->addLayout(sourceRow);
        QObject::connect(browseButton, &QPushButton::clicked, this, [this]() {
                const auto folder = QFileDialog::getExistingDirectory(
                        this, tr("Select Source Folder"), m_sourcePathEdit->text());
                if (!folder.isEmpty())
                        m_sourcePathEdit->setText(folder);
        });
}

std::filesystem::path NfImportLibraryGeneralWidget::sourceFolder() const
{
        return NfUi::NfQtPathUtils::toPath(m_sourcePathEdit->text());
}

std::int64_t NfImportLibraryGeneralWidget::selectedLibraryId() const
{
        return m_libraryCombo->currentData().toLongLong();
}

NfImportNewProjectGeneralWidget::NfImportNewProjectGeneralWidget(
        const NfCore::NfPhotoSource& source,
        const NfUi::NfContext& context,
        QWidget* parent)
        : QWidget(parent)
        , m_context{context}
{
        setObjectName(QStringLiteral("ImportNewProjectBody"));
        setAttribute(Qt::WA_StyledBackground);

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(12);

        auto* projectForm = new QFormLayout;
        m_nameEdit = new QLineEdit(this);
        m_nameEdit->setText(tr("New Project"));
        m_descriptionEdit = new QTextEdit(this);
        m_descriptionEdit->setFixedHeight(64);
        m_descriptionEdit->setTabChangesFocus(true);
        m_pathEdit = new QLineEdit(this);
        m_pathEdit->setText(NfUi::NfQtPathUtils::fromPath(
                m_context.core()->settings().projectsPath));
        m_folderNameEdit = new QLineEdit(this);
        m_folderNameEdit->setText(
                QDate::currentDate().toString("yyyy-MM-dd-")
                + m_nameEdit->text());
        projectForm->addRow(tr("Project name"), m_nameEdit);
        projectForm->addRow(tr("Description"), m_descriptionEdit);
        projectForm->addRow(tr("Project path"), m_pathEdit);
        projectForm->addRow(tr("Project folder name"), m_folderNameEdit);
        layout->addLayout(projectForm);

        auto* pathRow = new QHBoxLayout;
        pathRow->addStretch();
        auto* browseProjectButton = new QPushButton(tr("Browse location..."), this);
        pathRow->addWidget(browseProjectButton);
        layout->addLayout(pathRow);
        QObject::connect(browseProjectButton, &QPushButton::clicked, this, [this]() {
                const auto directory = QFileDialog::getExistingDirectory(
                        this, tr("Select Project Location"), m_pathEdit->text());
                if (!directory.isEmpty())
                        m_pathEdit->setText(directory);
        });

        auto* sourceLabel = new QLabel(tr("From folder"), this);
        layout->addWidget(sourceLabel);
        auto* sourceRow = new QHBoxLayout;
        m_sourcePathEdit = new QLineEdit(this);
        m_sourcePathEdit->setPlaceholderText(
                tr("Select a folder to import from..."));
        if (const auto* filesystemSource =
                    std::get_if<NfCore::NfFilesystemPhotoSource>(&source)) {
                m_sourcePathEdit->setText(
                        NfUi::NfQtPathUtils::fromPath(filesystemSource->path()));
        }
        sourceRow->addWidget(m_sourcePathEdit, 1);
        auto* browseSourceButton = new QPushButton(tr("Browse..."), this);
        sourceRow->addWidget(browseSourceButton);
        layout->addLayout(sourceRow);
        QObject::connect(browseSourceButton, &QPushButton::clicked, this, [this]() {
                const auto folder = QFileDialog::getExistingDirectory(
                        this, tr("Select Source Folder"), m_sourcePathEdit->text());
                if (!folder.isEmpty())
                        m_sourcePathEdit->setText(folder);
        });

        m_errorLabel = new QLabel(this);
        m_errorLabel->setWordWrap(true);
        m_errorLabel->hide();
        layout->addWidget(m_errorLabel);
        layout->addStretch();
}

NfCore::NfPhotoSource NfImportNewProjectGeneralWidget::source() const
{
        return NfCore::NfFilesystemPhotoSource{
                NfUi::NfQtPathUtils::toPath(m_sourcePathEdit->text())};
}

std::optional<NfCore::NfProjectData>
NfImportNewProjectGeneralWidget::createProject()
{
        m_errorLabel->hide();
        const auto name = m_nameEdit->text().trimmed();
        const auto parentPath = NfUi::NfQtPathUtils::toPath(
                m_pathEdit->text().trimmed());
        const auto folderName = m_folderNameEdit->text().trimmed();
        const auto projectPath = parentPath
                / NfUi::NfQtPathUtils::toPath(folderName);

        const QRegularExpression invalidChars(R"([<>:"/\\|?*\x00-\x1F])");
        std::error_code fileError;
        if (name.isEmpty() || name.size() > 100
            || name.contains(invalidChars) || name.endsWith('.')) {
                m_errorLabel->setText(tr("Enter a valid project name."));
        } else if (parentPath.empty()
                   || !std::filesystem::is_directory(parentPath, fileError)
                   || fileError) {
                m_errorLabel->setText(tr("Select an existing project location."));
        } else if (folderName.isEmpty()
                   || folderName.contains(invalidChars)
                   || std::filesystem::exists(projectPath, fileError)) {
                m_errorLabel->setText(
                        tr("Enter a valid folder name that does not already exist."));
        }

        if (!m_errorLabel->text().isEmpty()) {
                m_errorLabel->show();
                return std::nullopt;
        }

        NfCore::NfProjectInfo info{
                .name = name.toStdString(),
                .description = m_descriptionEdit->toPlainText().trimmed().toStdString(),
                .path = projectPath
        };
        NfCore::NfErrorCode errorCode;
        const auto projectId = m_context.projectsAdapter->addProject(
                std::move(info), errorCode);
        if (projectId <= 0 || errorCode != NfCore::NfErrorCode::NoError) {
                m_errorLabel->setText(tr("Could not create the project."));
                m_errorLabel->show();
                return std::nullopt;
        }

        m_context.uiState->projectsModeState()->setCurrentProject(projectId);
        return m_context.projectsAdapter->getProject(
                static_cast<std::uint64_t>(projectId));
}

NfImportTabsWidget::NfImportTabsWidget(QWidget* generalWidget, QWidget* parent)
        : QWidget(parent)
        , m_metadataWidget{new NfImportMetadataWidget(this)}
        , m_iptcMetadataWidget{new NfImportIptcMetadataWidget(this)}
        , m_tabs{new QTabWidget(this)}
{
        m_tabs->setObjectName(QStringLiteral("ImportTabs"));
        m_tabs->setTabPosition(QTabWidget::North);
        m_tabs->setTabBarAutoHide(false);
        m_tabs->addTab(generalWidget, tr("General"));
        m_tabs->addTab(m_metadataWidget, tr("Metadata"));
        m_tabs->addTab(m_iptcMetadataWidget, tr("IPTC Metadata"));

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(22, 22, 22, 22);
        layout->addWidget(m_tabs);
}

NfImportMetadataOptions NfImportTabsWidget::metadataOptions() const
{
        return m_metadataWidget->sidecarOptions();
}

NfBulkMetadataOptions NfImportTabsWidget::bulkMetadataOptions() const
{
        auto result = m_metadataWidget->bulkOptions();
        const auto iptcOptions = m_iptcMetadataWidget->options();
        result.title = iptcOptions.title;
        result.creator = iptcOptions.creator;
        result.copyright = iptcOptions.copyright;
        result.keywords = iptcOptions.keywords;
        result.caption = iptcOptions.caption;
        return result;
}

} // namespace NfDesktop
