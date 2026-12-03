/**
 * File name: NfIngestModeDialog.cpp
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

#include "NfIngestModeDialog.h"
#include "NfActionCardButton.h"

#include <QButtonGroup>
#include <QVBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QFrame>
#include <QDialogButtonBox>

namespace NfDesktop {

NfIngestModeDialog::NfIngestModeDialog(QWidget* parent)
        : QDialog(parent, Qt::FramelessWindowHint | Qt::Dialog)
{
        setObjectName("IngestModeDialog");
        setMinimumWidth(440);
        setAttribute(Qt::WA_StyledBackground, true);
        setAttribute(Qt::WA_TranslucentBackground);

        // TODO: implement reusage dialog like this that uses QFrame.
        auto* card = new QFrame(this);
        card->setObjectName(QStringLiteral("DialogCard"));
        card->setAttribute(Qt::WA_StyledBackground, true);

        auto* outerLayout = new QVBoxLayout(this);
        outerLayout->setContentsMargins(0, 0, 0, 0);
        outerLayout->setSpacing(0);
        outerLayout->addWidget(card);

        auto* mainLayout = new QVBoxLayout(card);
        mainLayout->addWidget(new QLabel(tr("Choose how to import")));

        auto buttonsGroup = new QButtonGroup(this);

        auto addCardButton = [this,
                              buttonsGroup,
                              mainLayout] (const QIcon &icon,
                                           const QString &title,
                                           const QString &subtitle,
                                           IngestMode mode) {
                auto button = new NfActionCardButton(icon,
                                                     title,
                                                     subtitle);
                button->setCheckable(true);
                QObject::connect(button,
                                 &NfActionCardButton::clicked,
                                 this,
                                 [this, mode]() {
                                         m_mode = mode;
                                         accept();
                                 });

                buttonsGroup->addButton(button);
                mainLayout->addWidget(button);
        };

        addCardButton(QIcon(":/icons/new-project.svg"),
                      tr("Import into New Project"),
                      tr("Create a project and import photos into it"),
                      IngestMode::NewProject);
        addCardButton(QIcon(":/icons/project.svg"),
                      tr("Add to Current Project"),
                      tr("Import photos into the current selected project"),
                      IngestMode::CurrentProject);
        addCardButton(QIcon(":/icons/library.svg"),
                      tr("Import into Current Library"),
                      tr("Index photos into the current selected library"),
                      IngestMode::Library);

        auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Cancel,
                                              card);
        auto cancelButton = buttonBox->button(QDialogButtonBox::Cancel);
        cancelButton->setText(tr("Cancel"));
        cancelButton->setIcon(QIcon());
        mainLayout->addWidget(buttonBox);
        QObject::connect(buttonBox,
                         &QDialogButtonBox::rejected,
                         this,
                         &NfIngestModeDialog::reject);
}

NfIngestModeDialog::IngestMode NfIngestModeDialog::ingestMode() const
{
        return m_mode;
}

} // namespace NfDesktop

