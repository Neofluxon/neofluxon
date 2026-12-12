/**
 * File name: NfArchiveProjectDialog.cpp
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
 * Neofluxon is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 */

#include "NfArchiveProjectDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

namespace NfDesktop {

NfArchiveProjectDialog::NfArchiveProjectDialog(const QString& projectName,
                                               const QStringList& libraryNames,
                                               const QString& currentLibrary,
                                               QWidget* parent)
        : NfDialog(parent)
{
        setWindowTitle(tr("Archive Project"));
        setModal(true);
        setMinimumWidth(620);
        resize(700, 580);

        auto* mainLayout = new QVBoxLayout(contentWidget());
        mainLayout->setContentsMargins(20, 14, 20, 18);
        mainLayout->setSpacing(10);

        auto* headerLayout = new QHBoxLayout;
        auto* title = new QLabel(tr("Archive Project"), contentWidget());
        title->setObjectName("ArchiveDialogTitle");
        auto* closeButton = new QToolButton(contentWidget());
        closeButton->setObjectName("ArchiveDialogCloseButton");
        closeButton->setText(QStringLiteral("×"));
        closeButton->setToolTip(tr("Close"));
        closeButton->setAccessibleName(tr("Close"));
        closeButton->setFixedSize(28, 28);
        headerLayout->addWidget(title);
        headerLayout->addStretch();
        headerLayout->addWidget(closeButton);
        mainLayout->addLayout(headerLayout);

        auto* divider = new QFrame(contentWidget());
        divider->setFrameShape(QFrame::HLine);
        divider->setObjectName("ArchiveDialogDivider");
        mainLayout->addWidget(divider);

        auto* prompt = new QLabel(
                tr("Archive \"%1\"?").arg(projectName), contentWidget());
        prompt->setObjectName("ArchiveProjectPrompt");
        mainLayout->addWidget(prompt);

        auto* summary = new QLabel(
                tr("142 photos (3.4 GB)  •  18 Picked  •  12 Rejected"),
                contentWidget());
        summary->setObjectName("ArchiveProjectSummary");
        mainLayout->addWidget(summary);

        auto* description = new QLabel(
                tr("Archived projects are moved out of your active Projects list "
                   "and opened in read-only mode until unarchived."),
                contentWidget());
        description->setObjectName("ArchiveProjectDescription");
        description->setWordWrap(true);
        mainLayout->addWidget(description);

        auto* libraryLayout = new QHBoxLayout;
        auto* libraryLabel = new QLabel(tr("Index photos in library:"),
                                        contentWidget());
        auto* libraryCombo = new QComboBox(contentWidget());
        libraryCombo->setObjectName("ArchiveLibraryCombo");
        libraryCombo->addItems(libraryNames);
        const int currentLibraryIndex = libraryCombo->findText(currentLibrary);
        if (currentLibraryIndex >= 0)
                libraryCombo->setCurrentIndex(currentLibraryIndex);
        libraryLayout->addWidget(libraryLabel);
        libraryLayout->addWidget(libraryCombo, 1);
        mainLayout->addLayout(libraryLayout);
        auto* libraryDescription = new QLabel(
                tr("Photos remain in the archived project and are indexed in this library."),
                contentWidget());
        libraryDescription->setObjectName("ArchiveOptionDescription");
        mainLayout->addWidget(libraryDescription);

        auto* optionsTitle = new QLabel(tr("Cleanup & Storage Options"),
                                        contentWidget());
        optionsTitle->setObjectName("ArchiveOptionsTitle");
        mainLayout->addWidget(optionsTitle);

        auto* optionsFrame = new QFrame(contentWidget());
        optionsFrame->setObjectName("ArchiveOptionsFrame");
        auto* optionsLayout = new QVBoxLayout(optionsFrame);
        optionsLayout->setContentsMargins(12, 10, 12, 10);
        optionsLayout->setSpacing(8);

        auto* deleteRejected = new QCheckBox(
                tr("Permanently delete 12 Rejected photos from disk (280 MB)"),
                optionsFrame);
        optionsLayout->addWidget(deleteRejected);
        auto* deleteWarning = new QLabel(
                tr("This permanently removes the original photo files and cannot be undone."),
                optionsFrame);
        deleteWarning->setObjectName("ArchiveOptionWarning");
        deleteWarning->setContentsMargins(22, 0, 0, 0);
        deleteWarning->setWordWrap(true);
        optionsLayout->addWidget(deleteWarning);

        auto* keepThumbnails = new QCheckBox(
                tr("Keep generated thumbnails in cache (42 MB)"), optionsFrame);
        keepThumbnails->setChecked(true);
        optionsLayout->addWidget(keepThumbnails);
        auto* thumbnailDescription = new QLabel(
                tr("If unchecked, thumbnails can be regenerated when needed."),
                optionsFrame);
        thumbnailDescription->setObjectName("ArchiveOptionDescription");
        thumbnailDescription->setContentsMargins(22, 0, 0, 0);
        optionsLayout->addWidget(thumbnailDescription);

        auto* moveFolder = new QCheckBox(
                tr("Move project folder to directory:"), optionsFrame);
        moveFolder->setChecked(true);
        optionsLayout->addWidget(moveFolder);
        auto* moveDescription = new QLabel(
                tr("If unchecked, the project folder stays in its current location."),
                optionsFrame);
        moveDescription->setObjectName("ArchiveOptionDescription");
        moveDescription->setContentsMargins(22, 0, 0, 0);
        optionsLayout->addWidget(moveDescription);

        auto* pathLayout = new QHBoxLayout;
        pathLayout->setContentsMargins(22, 0, 0, 0);
        auto* archivePath = new QLineEdit(
                QStringLiteral("/home/iurie/Pictures/neofluxon/Archive"),
                optionsFrame);
        archivePath->setReadOnly(true);
        auto* browseButton = new QPushButton(tr("Browse"), optionsFrame);
        pathLayout->addWidget(archivePath, 1);
        pathLayout->addWidget(browseButton);
        optionsLayout->addLayout(pathLayout);
        auto* storageEstimate = new QLabel(
                tr("Example estimate: deleting rejected originals reclaims about 280 MB; "
                   "keeping thumbnails uses about 42 MB."),
                optionsFrame);
        storageEstimate->setObjectName("ArchiveOptionDescription");
        storageEstimate->setWordWrap(true);
        optionsLayout->addWidget(storageEstimate);
        mainLayout->addWidget(optionsFrame);

        auto* buttonLayout = new QHBoxLayout;
        buttonLayout->addStretch();
        auto* cancelButton = new QPushButton(tr("Cancel"), contentWidget());
        auto* archiveButton = new QPushButton(tr("Archive Project"), contentWidget());
        archiveButton->setObjectName("ArchiveConfirmButton");
        buttonLayout->addWidget(cancelButton);
        buttonLayout->addWidget(archiveButton);
        mainLayout->addLayout(buttonLayout);

        QObject::connect(closeButton, &QToolButton::clicked,
                         this, &QDialog::reject);
        QObject::connect(cancelButton, &QPushButton::clicked,
                         this, &QDialog::reject);
}

} // namespace NfDesktop
