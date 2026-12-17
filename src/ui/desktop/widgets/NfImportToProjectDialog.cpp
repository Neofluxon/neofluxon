/**
 * File name: NfImportToProjectDialog.cpp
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

#include "NfImportToProjectDialog.h"
#include "NfQtPathUtils.h"

#include <QDialogButtonBox>
#include <QFrame>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

using namespace NfCore;

namespace NfDesktop {

NfImportToProjectDialog::NfImportToProjectDialog(const NfPhotoSource& source,
                                                 const NfProjectData& project,
                                                 QWidget* parent)
        : QDialog(parent)
        , m_source{source}
{
        setObjectName(QStringLiteral("NfImportToProjectDialog"));
        setWindowTitle(tr("Import to Current Project"));
        setModal(true);
        setMinimumWidth(520);
        setMaximumWidth(520);
        setAttribute(Qt::WA_StyledBackground);

        auto* mainLayout = new QVBoxLayout(this);
        mainLayout->setContentsMargins(0, 0, 0, 0);
        mainLayout->setSpacing(0);

        auto* body = new QWidget(this);
        body->setObjectName(QStringLiteral("ImportProjectBody"));
        body->setAttribute(Qt::WA_StyledBackground);
        auto* bodyLayout = new QVBoxLayout(body);
        bodyLayout->setContentsMargins(22, 22, 22, 22);
        bodyLayout->setSpacing(0);

        auto* infoPanel = new QFrame(body);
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
        auto* projectNameLabel = new QLabel(QString::fromStdString(project.name), projectRow);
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
        auto* sourceLabel = new QLabel(tr("From folder"), body);
        sourceLabel->setObjectName(QStringLiteral("ImportProjectSourceLabel"));
        sourceHeader->addWidget(sourceLabel);
        sourceHeader->addStretch();
        auto* sourceHint = new QLabel(tr("type a path or browse"), body);
        sourceHint->setObjectName(QStringLiteral("ImportProjectSourceHint"));
        sourceHeader->addWidget(sourceHint);
        bodyLayout->addLayout(sourceHeader);
        bodyLayout->addSpacing(8);

        auto* sourceRow = new QHBoxLayout;
        sourceRow->setSpacing(12);
        m_sourcePathEdit = new QLineEdit(this);
        m_sourcePathEdit->setObjectName(QStringLiteral("ImportProjectSourcePath"));
        m_sourcePathEdit->setPlaceholderText(tr("Select a folder to import from..."));
        if (const auto* filesystemSource =
                    std::get_if<NfFilesystemPhotoSource>(&m_source)) {
                m_sourcePathEdit->setText(
                        NfUi::NfQtPathUtils::fromPath(filesystemSource->path()));
        }
        sourceRow->addWidget(m_sourcePathEdit, 1);
        auto* browseButton = new QPushButton(tr("Browse..."), this);
        browseButton->setObjectName(QStringLiteral("ImportProjectBrowseButton"));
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
        importButton->setObjectName(QStringLiteral("ImportProjectConfirmButton"));
        importButton->setText(tr("Import"));
        importButton->setIcon(QIcon());
        auto* cancelButton = buttonBox->button(QDialogButtonBox::Cancel);
        cancelButton->setObjectName(QStringLiteral("ImportProjectCancelButton"));
        cancelButton->setText(tr("Cancel"));
        cancelButton->setIcon(QIcon());

        auto* footer = new QWidget(this);
        footer->setObjectName(QStringLiteral("ImportProjectFooter"));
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

NfPhotoSource NfImportToProjectDialog::source() const
{
        auto source = m_source;
        const auto path = NfUi::NfQtPathUtils::toPath(m_sourcePathEdit->text());
        if (auto* filesystemSource =
                    std::get_if<NfFilesystemPhotoSource>(&source)) {
                filesystemSource->setPath(path);
        } else {
                source = NfFilesystemPhotoSource{path};
        }

        return source;
}

} // namespace NfDesktop
