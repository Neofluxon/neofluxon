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

/**
 * File name: NfIngestModeDialog.h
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
#include <QPushButton>
#include <QVBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QFrame>

using namespace NfUi;

namespace NfDesktop {

NfIngestModeDialog::NfIngestModeDialog(const NfContext& ctx,
                                       QWidget* parent)
        : QDialog(parent, Qt::FramelessWindowHint | Qt::Dialog)
        , m_context{ctx}
{
        setObjectName("IngestModeDialog");
        setMinimumWidth(440);
        setAttribute(Qt::WA_StyledBackground, true);
        setAttribute(Qt::WA_TranslucentBackground);

        auto* card = new QFrame(this);
        card->setObjectName(QStringLiteral("DialogCard"));
        card->setAttribute(Qt::WA_StyledBackground, true);

        auto* outerLayout = new QVBoxLayout(this);
        outerLayout->setContentsMargins(0, 0, 0, 0);
        outerLayout->setSpacing(0);
        outerLayout->addWidget(card);

        auto* mainLayout = new QVBoxLayout(card);
        mainLayout->addWidget(new QLabel(tr("Choose how to import")));

        auto newProjectButton = new NfActionCardButton(QIcon(":/icons/new-project.svg"),
                                                       tr("Import into New Project"),
                                                       tr("Create a project and import photos into it"));
        newProjectButton->setCheckable(true);
        mainLayout->addWidget(newProjectButton);

        auto currentProjectButton = new NfActionCardButton(QIcon(":/icons/project.svg"),
                                                           tr("Add to Current Project"),
                                                           tr("Import photos into the current selected project"));
        currentProjectButton->setCheckable(true);
        mainLayout->addWidget(currentProjectButton);

        auto currentLibraryButton = new NfActionCardButton(QIcon(":/icons/library.svg"),
                                                           tr("Import into Current Library"),
                                                           tr("Index photos into the current selected library"));
        currentLibraryButton->setCheckable(true);
        mainLayout->addWidget(currentLibraryButton);

        auto buttonsGroup = new QButtonGroup(this);
        buttonsGroup->addButton(currentProjectButton);
        buttonsGroup->addButton(currentLibraryButton);
        buttonsGroup->addButton(newProjectButton);
}

} // namespace NfDesktop

