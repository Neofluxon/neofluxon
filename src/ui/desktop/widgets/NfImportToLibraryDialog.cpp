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
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "NfImportToLibraryDialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace NfDesktop {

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

        m_generalWidget = new NfImportLibraryGeneralWidget(
                source, libraries, currentLibraryId, this);
        m_tabsWidget = new NfImportTabsWidget(m_generalWidget, this);
        mainLayout->addWidget(m_tabsWidget, 1);

        auto* buttonBox = new QDialogButtonBox(
                QDialogButtonBox::Cancel | QDialogButtonBox::Ok, this);
        auto* importButton = buttonBox->button(QDialogButtonBox::Ok);
        importButton->setObjectName(
                QStringLiteral("ImportLibraryConfirmButton"));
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

std::filesystem::path NfImportToLibraryDialog::sourceFolder() const
{
        return m_generalWidget->sourceFolder();
}

std::int64_t NfImportToLibraryDialog::selectedLibraryId() const
{
        return m_generalWidget->selectedLibraryId();
}

NfImportMetadataOptions NfImportToLibraryDialog::metadataOptions() const
{
        return m_tabsWidget->metadataOptions();
}

NfBulkMetadataOptions NfImportToLibraryDialog::bulkMetadataOptions() const
{
        return m_tabsWidget->bulkMetadataOptions();
}

} // namespace NfDesktop
