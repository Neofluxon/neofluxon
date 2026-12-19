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
#include "NfQtPathUtils.h"

#include <QButtonGroup>
#include <QDialogButtonBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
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
        optionsLayout->setContentsMargins(12, 10, 12, 10);
        optionsLayout->setSpacing(8);
        auto* optionGroup = new QButtonGroup(optionsFrame);

        const auto addOption = [optionsLayout, optionGroup, optionsFrame](
                                       const QString& title,
                                       const QString& description,
                                       const QString& objectName) {
                auto* option = new QFrame(optionsFrame);
                option->setObjectName(QStringLiteral("RemoveProjectOption"));
                auto* optionLayout = new QVBoxLayout(option);
                optionLayout->setContentsMargins(8, 6, 8, 6);
                optionLayout->setSpacing(4);
                auto* radio = new QRadioButton(title, option);
                radio->setObjectName(objectName);
                optionGroup->addButton(radio);
                auto* detail = new QLabel(description, option);
                detail->setObjectName(QStringLiteral("RemoveProjectOptionDescription"));
                detail->setWordWrap(true);
                detail->setContentsMargins(22, 0, 0, 0);
                optionLayout->addWidget(radio);
                optionLayout->addWidget(detail);
                optionsLayout->addWidget(option);
                return radio;
        };

        m_keepFilesOption = addOption(
                tr("Remove from the project list only"),
                tr("The project folder and all its files will remain untouched."),
                QStringLiteral("RemoveProjectKeepFilesOption"));
        m_keepOriginalsOption = addOption(
                tr("Clean up the folder and keep original photos"),
                tr("Original photos will remain. Other files and folders inside the "
                   "project folder will be removed."),
                QStringLiteral("RemoveProjectKeepOriginalsOption"));
        m_deleteFolderOption = addOption(
                tr("Delete the project folder"),
                tr("The project folder and everything inside it will be permanently deleted."),
                QStringLiteral("RemoveProjectDeleteFolderOption"));

        m_keepFilesOption->setChecked(true);
        bodyLayout->addWidget(optionsFrame);
        mainLayout->addWidget(body);

        auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Cancel
                                               | QDialogButtonBox::Ok,
                                               this);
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

NfCore::NfRemoveProjectFolderAction NfRemoveProjectDialog::folderAction() const
{
        if (m_keepOriginalsOption->isChecked())
                return NfCore::NfRemoveProjectFolderAction::KeepOriginals;
        if (m_deleteFolderOption->isChecked())
                return NfCore::NfRemoveProjectFolderAction::Delete;
        return NfCore::NfRemoveProjectFolderAction::Keep;
}

} // namespace NfDesktop
