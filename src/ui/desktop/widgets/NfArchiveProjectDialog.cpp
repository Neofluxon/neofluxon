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
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QToolButton>
#include <QVBoxLayout>

namespace NfDesktop {

NfArchiveProjectDialog::NfArchiveProjectDialog(const QString& projectName,
                                               const QList<QPair<QString, qint64>>& libraries,
                                               qint64 currentLibraryId,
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

        auto* description = new QLabel(
                tr("Project photos will be added to the selected library. "
                   "You can also move the photo files or delete rejected photos."),
                contentWidget());
        description->setObjectName("ArchiveProjectDescription");
        description->setWordWrap(true);
        mainLayout->addWidget(description);

        auto* libraryLayout = new QHBoxLayout;
        auto* libraryLabel = new QLabel(tr("Index photos in library:"),
                                        contentWidget());
        m_libraryCombo = new QComboBox(contentWidget());
        m_libraryCombo->setObjectName("ArchiveLibraryCombo");
        for (const auto& [name, id] : libraries)
                m_libraryCombo->addItem(name, id);
        const int currentLibraryIndex =
                m_libraryCombo->findData(currentLibraryId);
        if (currentLibraryIndex >= 0)
                m_libraryCombo->setCurrentIndex(currentLibraryIndex);
        libraryLayout->addWidget(libraryLabel);
        libraryLayout->addWidget(m_libraryCombo, 1);
        mainLayout->addLayout(libraryLayout);
        auto* libraryDescription = new QLabel(
                tr("Project photos are added to this library."),
                contentWidget());
        libraryDescription->setObjectName("ArchiveOptionDescription");
        mainLayout->addWidget(libraryDescription);

        auto* optionsTitle = new QLabel(tr("Archive Options"),
                                        contentWidget());
        optionsTitle->setObjectName("ArchiveOptionsTitle");
        mainLayout->addWidget(optionsTitle);

        auto* optionsFrame = new QFrame(contentWidget());
        optionsFrame->setObjectName("ArchiveOptionsFrame");
        auto* optionsLayout = new QVBoxLayout(optionsFrame);
        optionsLayout->setContentsMargins(12, 10, 12, 10);
        optionsLayout->setSpacing(8);

        m_deleteRejected = new QCheckBox(
                tr("Permanently delete rejected photos from disk"),
                optionsFrame);
        optionsLayout->addWidget(m_deleteRejected);
        auto* deleteWarning = new QLabel(
                tr("This permanently removes the original photo files and cannot be undone."),
                optionsFrame);
        deleteWarning->setObjectName("ArchiveOptionWarning");
        deleteWarning->setContentsMargins(22, 0, 0, 0);
        deleteWarning->setWordWrap(true);
        optionsLayout->addWidget(deleteWarning);

        m_moveFolder = new QCheckBox(
                tr("Move project photos to directory:"), optionsFrame);
        m_moveFolder->setChecked(true);
        optionsLayout->addWidget(m_moveFolder);
        auto* moveDescription = new QLabel(
                tr("If unchecked, photo files stay in their current locations."),
                optionsFrame);
        moveDescription->setObjectName("ArchiveOptionDescription");
        moveDescription->setContentsMargins(22, 0, 0, 0);
        optionsLayout->addWidget(moveDescription);

        auto* pathLayout = new QHBoxLayout;
        pathLayout->setContentsMargins(22, 0, 0, 0);
        m_archivePath = new QLineEdit(
                QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
                        + QStringLiteral("/Neofluxon/Archive"),
                optionsFrame);
        m_archivePath->setReadOnly(true);
        m_browseButton = new QPushButton(tr("Browse"), optionsFrame);
        pathLayout->addWidget(m_archivePath, 1);
        pathLayout->addWidget(m_browseButton);
        optionsLayout->addLayout(pathLayout);
        mainLayout->addWidget(optionsFrame);

        auto* buttonLayout = new QHBoxLayout;
        buttonLayout->addStretch();
        auto* cancelButton = new QPushButton(tr("Cancel"), contentWidget());
        auto* archiveButton = new QPushButton(tr("Archive Project"), contentWidget());
        archiveButton->setObjectName("ArchiveConfirmButton");
        archiveButton->setEnabled(m_libraryCombo->count() > 0);
        buttonLayout->addWidget(cancelButton);
        buttonLayout->addWidget(archiveButton);
        mainLayout->addLayout(buttonLayout);

        QObject::connect(closeButton, &QToolButton::clicked,
                         this, &QDialog::reject);
        QObject::connect(cancelButton, &QPushButton::clicked,
                         this, &QDialog::reject);
        QObject::connect(archiveButton, &QPushButton::clicked,
                         this, &QDialog::accept);
        QObject::connect(m_browseButton, &QPushButton::clicked,
                         this, [this]() {
                                 const auto path = QFileDialog::getExistingDirectory(
                                         this,
                                         tr("Archive Directory"),
                                         m_archivePath->text());
                                 if (!path.isEmpty())
                                         m_archivePath->setText(path);
                         });
        const auto updateArchivePathEnabled = [this](bool enabled) {
                m_archivePath->setEnabled(enabled);
                m_browseButton->setEnabled(enabled);
        };
        updateArchivePathEnabled(m_moveFolder->isChecked());
        QObject::connect(m_moveFolder, &QCheckBox::toggled,
                         this, updateArchivePathEnabled);
}

NfCore::NfArchiveProjectOptions NfArchiveProjectDialog::archiveOptions() const
{
        return {
                .libraryId = m_libraryCombo->currentData().toLongLong(),
                .deleteRejectedPhotos = m_deleteRejected->isChecked(),
                .mode = m_moveFolder->isChecked()
                        ? NfCore::NfArchiveProjectOptions::Mode::Move
                        : NfCore::NfArchiveProjectOptions::Mode::InPlace,
                .customProjectPath = m_moveFolder->isChecked()
                        ? std::filesystem::path{m_archivePath->text().toStdString()}
                        : std::filesystem::path{}
        };
}

} // namespace NfDesktop
