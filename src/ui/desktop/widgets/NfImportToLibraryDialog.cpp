/**
 * File name: NfImportToLibraryDialog.cpp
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

#include "NfImportToLibraryDialog.h"
#include "NfQtPathUtils.h"
#include "core/library/NfLibrary.h"

#include <QDialogButtonBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace NfDesktop {

std::filesystem::path NfImportToLibraryDialog::sourceFolder() const
{
        return NfUi::NfQtPathUtils::toPath(m_sourcePathEdit->text());
}

std::int64_t NfImportToLibraryDialog::selectedLibraryId() const
{
        return m_libraryCombo->currentData().toLongLong();
}

NfImportToLibraryDialog::NfImportToLibraryDialog(
        const NfCore::NfPhotoSource& source,
        const std::vector<std::unique_ptr<NfCore::NfLibrary>>& libraries,
        std::int64_t currentLibraryId,
        QWidget* parent)
        : QDialog(parent)
{
        setObjectName(QStringLiteral("NfImportToLibraryDialog"));
        setWindowTitle(tr("Import to Library"));
        setModal(true);
        setMinimumWidth(520);
        setMaximumWidth(520);
        setAttribute(Qt::WA_StyledBackground);

        auto* mainLayout = new QVBoxLayout(this);
        mainLayout->setContentsMargins(0, 0, 0, 0);
        mainLayout->setSpacing(0);

        auto* body = new QWidget(this);
        body->setObjectName(QStringLiteral("ImportLibraryBody"));
        body->setAttribute(Qt::WA_StyledBackground);
        auto* bodyLayout = new QVBoxLayout(body);
        bodyLayout->setContentsMargins(22, 22, 22, 22);
        bodyLayout->setSpacing(0);

        auto* infoPanel = new QFrame(body);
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

                m_libraryCombo->addItem(QString::fromStdString(library->name()),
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
                body);
        behaviorHint->setObjectName(QStringLiteral("ImportLibraryBehaviorHint"));
        behaviorHint->setWordWrap(true);
        bodyLayout->addSpacing(10);
        bodyLayout->addWidget(behaviorHint);
        bodyLayout->addSpacing(18);

        auto* sourceHeader = new QHBoxLayout;
        auto* sourceLabel = new QLabel(tr("From folder"), body);
        sourceLabel->setObjectName(QStringLiteral("ImportLibrarySourceLabel"));
        sourceHeader->addWidget(sourceLabel);
        sourceHeader->addStretch();
        auto* sourceHint = new QLabel(tr("type a path or browse"), body);
        sourceHint->setObjectName(QStringLiteral("ImportLibrarySourceHint"));
        sourceHeader->addWidget(sourceHint);
        bodyLayout->addLayout(sourceHeader);
        bodyLayout->addSpacing(8);

        auto* sourceRow = new QHBoxLayout;
        sourceRow->setSpacing(12);
        m_sourcePathEdit = new QLineEdit(this);
        m_sourcePathEdit->setObjectName(QStringLiteral("ImportLibrarySourcePath"));
        m_sourcePathEdit->setPlaceholderText(tr("Select a folder to import from..."));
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

        QObject::connect(browseButton,
                         &QPushButton::clicked,
                         this,
                         [this]() {
                                 const auto folder = QFileDialog::getExistingDirectory(
                                         this,
                                         tr("Select Source Folder"),
                                         m_sourcePathEdit->text());
                                 if (!folder.isEmpty())
                                         m_sourcePathEdit->setText(folder);
                         });
        mainLayout->addWidget(body);

        auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Cancel
                                               | QDialogButtonBox::Ok,
                                               this);
        auto* importButton = buttonBox->button(QDialogButtonBox::Ok);
        importButton->setObjectName(QStringLiteral("ImportLibraryConfirmButton"));
        importButton->setText(tr("Import"));
        importButton->setIcon(QIcon());
        auto* cancelButton = buttonBox->button(QDialogButtonBox::Cancel);
        cancelButton->setObjectName(QStringLiteral("ImportLibraryCancelButton"));
        cancelButton->setText(tr("Cancel"));
        cancelButton->setIcon(QIcon());

        auto* footer = new QWidget(this);
        footer->setObjectName(QStringLiteral("ImportLibraryFooter"));
        footer->setAttribute(Qt::WA_StyledBackground);
        auto* buttonLayout = new QHBoxLayout(footer);
        buttonLayout->setContentsMargins(22, 16, 22, 16);
        buttonLayout->addStretch();
        buttonLayout->addWidget(buttonBox);
        mainLayout->addWidget(footer);

        QObject::connect(buttonBox, &QDialogButtonBox::accepted,
                         this, &QDialog::accept);
        QObject::connect(buttonBox, &QDialogButtonBox::rejected,
                         this, &QDialog::reject);
}

} // namespace NfDesktop
