/**
 * File name: NfRemoveProjectDialog.cpp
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

#include "NfRemoveProjectDialog.h"
#include "NfChoiceGroup.h"
#include "NfQtPathUtils.h"

#include <QDialogButtonBox>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QVBoxLayout>

namespace NfDesktop {

NfRemoveProjectDialog::NfRemoveProjectDialog(const NfCore::NfProjectData& project,
                                             QWidget* parent)
        : QDialog(parent)
{
        setObjectName(QStringLiteral("NfRemoveProjectDialog"));
        setWindowTitle(tr("Remove Project"));
        setModal(true);
        setMinimumWidth(560);
        setMaximumWidth(560);
        const auto* screen = parentWidget() ? parentWidget()->screen()
                                            : QGuiApplication::primaryScreen();
        if (screen)
                setMaximumHeight(qMax(400, screen->availableGeometry().height() - 16));

        setAttribute(Qt::WA_StyledBackground);

        auto* mainLayout = new QVBoxLayout(this);
        mainLayout->setContentsMargins(0, 0, 0, 0);
        mainLayout->setSpacing(0);

        auto* body = new QWidget(this);
        body->setObjectName(QStringLiteral("RemoveProjectBody"));
        body->setAttribute(Qt::WA_StyledBackground);
        auto* bodyLayout = new QVBoxLayout(body);
        bodyLayout->setContentsMargins(22, 22, 22, 22);
        bodyLayout->setSpacing(0);

        auto* infoPanel = new QFrame(body);
        infoPanel->setObjectName(QStringLiteral("RemoveProjectInfoPanel"));
        auto* infoLayout = new QVBoxLayout(infoPanel);
        infoLayout->setContentsMargins(16, 14, 16, 14);
        infoLayout->setSpacing(12);

        auto* projectRow = new QWidget(infoPanel);
        projectRow->setObjectName(QStringLiteral("RemoveProjectNameRow"));
        projectRow->setAttribute(Qt::WA_StyledBackground);
        auto* projectRowLayout = new QHBoxLayout(projectRow);
        projectRowLayout->setContentsMargins(0, 0, 0, 0);
        projectRowLayout->setSpacing(14);
        auto* projectLabel = new QLabel(tr("Project"), projectRow);
        projectLabel->setObjectName(QStringLiteral("RemoveProjectNameLabel"));
        projectLabel->setFixedWidth(96);
        auto* projectName = new QLabel(QString::fromStdString(project.name), projectRow);
        projectName->setObjectName(QStringLiteral("RemoveProjectNameValue"));
        projectRowLayout->addWidget(projectLabel);
        projectRowLayout->addWidget(projectName, 1);
        infoLayout->addWidget(projectRow);

        auto* divider = new QFrame(infoPanel);
        divider->setObjectName(QStringLiteral("RemoveProjectInfoDivider"));
        divider->setFixedHeight(1);
        infoLayout->addWidget(divider);

        auto* pathRow = new QWidget(infoPanel);
        pathRow->setObjectName(QStringLiteral("RemoveProjectPathRow"));
        pathRow->setAttribute(Qt::WA_StyledBackground);
        auto* pathRowLayout = new QHBoxLayout(pathRow);
        pathRowLayout->setContentsMargins(0, 0, 0, 0);
        pathRowLayout->setSpacing(14);
        auto* pathLabel = new QLabel(tr("Project folder"), pathRow);
        pathLabel->setObjectName(QStringLiteral("RemoveProjectPathLabel"));
        pathLabel->setFixedWidth(96);
        const auto projectPath = NfUi::NfQtPathUtils::fromPath(project.path);
        auto* pathValue = new QLabel(projectPath, pathRow);
        pathValue->setObjectName(QStringLiteral("RemoveProjectPathValue"));
        pathValue->setWordWrap(true);
        pathValue->setTextInteractionFlags(Qt::TextSelectableByMouse);
        pathValue->setToolTip(projectPath);
        pathRowLayout->addWidget(pathLabel);
        pathRowLayout->addWidget(pathValue, 1);
        infoLayout->addWidget(pathRow);

        bodyLayout->addWidget(infoPanel);
        bodyLayout->addSpacing(20);

        auto* optionsTitle = new QLabel(tr("What should happen to the project folder?"), body);
        optionsTitle->setObjectName(QStringLiteral("RemoveProjectOptionsTitle"));
        bodyLayout->addWidget(optionsTitle);
        bodyLayout->addSpacing(8);

        auto* optionsFrame = new QFrame(body);
        optionsFrame->setObjectName(QStringLiteral("RemoveProjectOptionsFrame"));
        auto* optionsLayout = new QVBoxLayout(optionsFrame);
        optionsLayout->setContentsMargins(0, 0, 0, 0);
        optionsLayout->setSpacing(0);
        m_folderChoices = new NfChoiceGroup(optionsFrame);
        optionsLayout->addWidget(m_folderChoices);
        m_folderChoices->addChoice(
                tr("Remove from the project list only"),
                tr("The project folder and all its files will remain untouched."));
        m_folderChoices->addChoice(
                tr("Clean up the folder and keep original photos"),
                tr("Original photos will remain. Other files and folders inside the "
                   "project folder will be removed."));
        m_folderChoices->addChoice(
                tr("Delete the project folder"),
                tr("The project folder and everything inside it will be permanently deleted."));

        m_folderChoices->setCurrentIndex(0);
        bodyLayout->addWidget(optionsFrame);

        auto* scrollArea = new QScrollArea(this);
        scrollArea->setObjectName(QStringLiteral("RemoveProjectScrollArea"));
        scrollArea->setFrameShape(QFrame::NoFrame);
        scrollArea->setWidgetResizable(true);
        scrollArea->setWidget(body);
        mainLayout->addWidget(scrollArea, 1);

        auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Cancel
                                               | QDialogButtonBox::Ok,
                                               this);
        buttonBox->setFixedHeight(40);
        auto* removeButton = buttonBox->button(QDialogButtonBox::Ok);
        removeButton->setObjectName(QStringLiteral("RemoveProjectConfirmButton"));
        removeButton->setText(tr("Remove Project"));
        removeButton->setIcon(QIcon());
        auto* cancelButton = buttonBox->button(QDialogButtonBox::Cancel);
        cancelButton->setObjectName(QStringLiteral("RemoveProjectCancelButton"));
        cancelButton->setText(tr("Cancel"));
        cancelButton->setIcon(QIcon());

        auto* footer = new QWidget(this);
        footer->setObjectName(QStringLiteral("RemoveProjectFooter"));
        footer->setAttribute(Qt::WA_StyledBackground);
        footer->setFixedHeight(72);
        auto* buttonLayout = new QHBoxLayout(footer);
        buttonLayout->setContentsMargins(22, 8, 22, 8);
        buttonLayout->addStretch();
        buttonLayout->addWidget(buttonBox);
        mainLayout->addWidget(footer);

        const auto availableContentHeight = qMax(0, maximumHeight() - footer->height());
        scrollArea->setMinimumHeight(qMin(body->sizeHint().height(),
                                          availableContentHeight));

        QObject::connect(buttonBox, &QDialogButtonBox::accepted,
                         this, &QDialog::accept);
        QObject::connect(buttonBox, &QDialogButtonBox::rejected,
                         this, &QDialog::reject);
}

NfCore::NfRemoveProjectFolderAction NfRemoveProjectDialog::folderAction() const
{
        if (m_folderChoices->currentIndex() == 1)
                return NfCore::NfRemoveProjectFolderAction::KeepOriginals;
        if (m_folderChoices->currentIndex() == 2)
                return NfCore::NfRemoveProjectFolderAction::Delete;
        return NfCore::NfRemoveProjectFolderAction::Keep;
}

} // namespace NfDesktop
