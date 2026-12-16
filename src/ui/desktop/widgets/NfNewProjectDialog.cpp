/**
 * File name: NfNewProjectDialog.cpp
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

#include "NfNewProjectDialog.h"
#include "NfContext.h"
#include "NfSeparator.h"
#include "NfQtPathUtils.h"
#include "core/projects/NfProjectInfo.h"
#include "core/NfSettings.h"
#include "core/NeofluxonCore.h"
#include "core/NfLogger.h"
#include "core/NfErrorCode.h"
#include "NfProjectsAdapter.h"
#include "NfUiState.h"
#include "NfUiProjectsModeState.h"

#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QLabel>
#include <QRegularExpression>
#include <QDate>

using namespace NfUi;
using namespace NfCore;

namespace NfDesktop {

NfNewProjectDialog::NfNewProjectDialog(const NfContext& ctx, QWidget* parent)
        : QDialog(parent)
        , m_context{ctx}
        , m_projectsDefaultPath{m_context.core()->settings().projectsPath}
{
        setWindowTitle(tr("New Project"));
        setModal(true);
        setMinimumWidth(440);

        auto* mainLayout = new QVBoxLayout(this);
        mainLayout->setContentsMargins(0, 0, 0, 0);
        mainLayout->setSpacing(12);
        auto* formLayout = new QFormLayout;
        formLayout->setContentsMargins(20, 12, 20, 0);

        m_nameEdit = new QLineEdit;
        m_nameEdit->setPlaceholderText(tr("Project name"));
        m_nameEdit->setText(tr("New Project"));
        m_nameErrorLabel = new QLabel;
        m_nameErrorLabel->hide();
        QObject::connect(m_nameEdit,
                         &QLineEdit::textEdited,
                         this,
                         &NfNewProjectDialog::projectNameEdited);


        m_descriptionEdit = new QTextEdit;
        m_descriptionEdit->setPlaceholderText(tr("Enter a project description..."));
        m_descriptionEdit->setFixedHeight(75);
        m_descriptionEdit->setTabChangesFocus(true);

        formLayout->addRow(tr("Project name:"), m_nameEdit);
        formLayout->addRow(m_nameErrorLabel);
        formLayout->addRow(tr("Description:"), m_descriptionEdit);

        mainLayout->addLayout(formLayout);

        // Project path
        auto* folderLayout = new QVBoxLayout;
        folderLayout->setContentsMargins(20, 0, 20, 0);
        auto* folderLabel = new QLabel(tr("Project path:"));
        folderLayout->addWidget(folderLabel);

        m_pathErrorLabel = new QLabel;
        m_pathErrorLabel->hide();
        folderLayout->addWidget(m_pathErrorLabel);

        auto* pathLayout = new QHBoxLayout;
        m_pathEdit = new QLineEdit(this);
        auto pathText = NfQtPathUtils::fromPath(m_projectsDefaultPath);
        m_pathEdit->setText(pathText.endsWith(QDir::separator())
                            ? pathText : pathText + QDir::separator());
        QObject::connect(m_pathEdit,
                         &QLineEdit::textEdited,
                         this,
                         &NfNewProjectDialog::projectPathEdited);
        m_browseButton = new QPushButton(tr("Browse..."));
        QObject::connect(m_browseButton,
                         &QPushButton::clicked,
                         this,
                         &NfNewProjectDialog::browse);
        pathLayout->addWidget(m_pathEdit);
        pathLayout->addWidget(m_browseButton);
        folderLayout->addLayout(pathLayout);
        folderLayout->addWidget(m_pathErrorLabel);
        mainLayout->addLayout(folderLayout);

        // Project folder name
        auto* folderNameLabel = new QLabel(tr("Project folder name:"));
        folderLayout->addWidget(folderNameLabel);
        m_folderNameEdit = new QLineEdit;
        m_folderNameEdit->setText(generateFolderName(m_nameEdit->text()));
        QObject::connect(m_folderNameEdit,
                         &QLineEdit::textEdited,
                         this,
                         &NfNewProjectDialog::folderNameEdited);
        folderLayout->addWidget(m_folderNameEdit);
        m_folderNameErrorLabel = new QLabel;
        folderLayout->addWidget(m_folderNameErrorLabel);
        m_folderNameErrorLabel->hide();

        m_createErrorLabel = new QLabel;
        folderLayout->addWidget(m_createErrorLabel);
        m_createErrorLabel->hide();

        // Dialog buttons
        auto* buttonSeparator =
                new NfSeparator(this, NfSeparator::Orientation::Horizontal);
        buttonSeparator->setObjectName(QStringLiteral("NewProjectDialogSeparator"));
        mainLayout->addWidget(buttonSeparator);

        m_buttonBox = new QDialogButtonBox(QDialogButtonBox::Cancel |
                                           QDialogButtonBox::Ok,
                                           this);
        m_dialogButtonOk = m_buttonBox->button(QDialogButtonBox::Ok);
        m_dialogButtonOk->setText(tr("Create project"));
        m_dialogButtonOk->setIcon(QIcon());

        auto dialogButton = m_buttonBox->button(QDialogButtonBox::Cancel);
        dialogButton->setText(tr("Cancel"));
        dialogButton->setIcon(QIcon());
        QObject::connect(m_buttonBox,
                         &QDialogButtonBox::accepted,
                         this,
                         &NfNewProjectDialog::accept);
        QObject::connect(m_buttonBox,
                         &QDialogButtonBox::rejected,
                         this,
                         &NfNewProjectDialog::reject);
        auto* buttonLayout = new QHBoxLayout;
        buttonLayout->setContentsMargins(20, 0, 20, 18);
        buttonLayout->addStretch();
        buttonLayout->addWidget(m_buttonBox);
        mainLayout->addLayout(buttonLayout);

        validateInputs();
}

QString NfNewProjectDialog::name() const
{
        return m_nameEdit->text().trimmed();
}

QString NfNewProjectDialog::description() const
{
        return m_descriptionEdit->toPlainText().trimmed();
}

std::filesystem::path NfNewProjectDialog::path() const
{
        return NfQtPathUtils::toPath(m_pathEdit->text().trimmed())
                / NfQtPathUtils::toPath(m_folderNameEdit->text().trimmed());
}

void NfNewProjectDialog::projectNameEdited()
{
        if (!m_isCustomFolderName) {
                auto text = m_nameEdit->text().isEmpty()
                        ? m_nameEdit->placeholderText() : m_nameEdit->text();
                m_folderNameEdit->setText(generateFolderName(text));
        }

        validateInputs();
}

void NfNewProjectDialog::projectPathEdited()
{
        validateInputs();
}

void NfNewProjectDialog::browse()
{
        const auto directory = QFileDialog::getExistingDirectory(this,
                                                                 tr("Select Project Location"),
                                                                 NfQtPathUtils::fromPath(m_folderPath));

        if (directory.isEmpty())
                return;

        m_pathEdit->setText(directory.endsWith(QDir::separator())
                            ? directory : directory + QDir::separator());

        projectPathEdited();
}

void NfNewProjectDialog::folderNameEdited()
{
        m_isCustomFolderName = true;
        validateInputs();
}

void NfNewProjectDialog::validateInputs()
{
        bool isOk = false;
        m_createErrorLabel->setText("");
        m_createErrorLabel->hide();

        QString errorText;
        if (!validateProjectName(errorText)) {
                m_nameErrorLabel->setText(errorText);
                m_nameErrorLabel->show();
                m_dialogButtonOk->setEnabled(false);
        } else {
                m_nameErrorLabel->setText("");
                m_nameErrorLabel->hide();
                m_dialogButtonOk->setEnabled(true);
                isOk = true;
        }

        errorText.clear();
        if (!validateParentPath(errorText)) {
                m_pathErrorLabel->setText(errorText);
                m_pathErrorLabel->show();
                m_dialogButtonOk->setEnabled(false);
                isOk = false;
        } else {
                isOk = isOk && true;
                m_pathErrorLabel->setText("");
                m_pathErrorLabel->hide();
                m_dialogButtonOk->setEnabled(isOk);
        }

        errorText.clear();
        if (!validateFolderName(errorText)) {
                m_folderNameErrorLabel->setText(errorText);
                m_folderNameErrorLabel->show();
                m_dialogButtonOk->setEnabled(false);
                isOk = false;
        } else {
                isOk = isOk && true;
                m_folderNameErrorLabel->setText("");
                m_folderNameErrorLabel->hide();
                m_dialogButtonOk->setEnabled(isOk);
        }
}

bool NfNewProjectDialog::validateProjectName(QString &errorText) const
{
        const QString value = m_nameEdit->text().trimmed();
        if (value.isEmpty()) {
                errorText = "Project name is empty";
                return false;
        }

        if (value.size() > 100) {
                errorText = "Project name too long, max 100 characters";
                return false;
        }

        const QRegularExpression invalidChars(R"([<>:"/\\|?*\x00-\x1F])");
        if (value.contains(invalidChars) || value.endsWith('.')) {
                errorText = "Poject name contains invalid characters";
                return false;
        }

        const QRegularExpression reservedNames(
                   R"(^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\..*)?$)",
                   QRegularExpression::CaseInsensitiveOption);
        if (value.contains(reservedNames)) {
                errorText = "Poject name contains invalid characters";
                return false;
        }

        return true;
}

bool NfNewProjectDialog::validateParentPath(QString &errorText) const
{
        auto parentPath = m_pathEdit->text().trimmed();
        if (parentPath.isEmpty()) {
                errorText = tr("Porject path is empty");
                return false;
        }

        std::error_code ec;
        if (!std::filesystem::exists(NfQtPathUtils::toPath(parentPath), ec)) {
                errorText = tr("Porject path doesn't exist");
                return false;
        }

        return true;
}

bool NfNewProjectDialog::validateFolderName(QString &errorText) const
{
        auto folderName = m_folderNameEdit->text().trimmed();
        if (folderName.isEmpty()) {
                errorText = tr("Porject name is empty");
                return false;
        }

        auto projectPath = path();
        std::error_code ec;
        if (std::filesystem::exists(projectPath, ec)) {
                errorText = tr("Porject folder '%1' already exists").arg(folderName);
                return false;
        }

        return true;
}

QString NfNewProjectDialog::generateFolderName(const QString &text)
{
        const auto date = QDate::currentDate().toString("yyyy-MM-dd");
        QString sufixText = text.trimmed();
        sufixText.replace(QRegularExpression(R"([<>:"/\\|?*\x00-\x1F])"), "_");

        while (sufixText.endsWith('.') || sufixText.endsWith(' '))
                sufixText.chop(1);

        return date + "-" + sufixText;
}

void NfNewProjectDialog::accept()
{
        m_createErrorLabel->setText("");
        m_createErrorLabel->hide();

        NfProjectInfo info {
                .name = name().toStdString(),
                .description = description().toStdString(),
                .path = path()
        };

        NfErrorCode ec;
        auto id = m_context.projectsAdapter->addProject(std::move(info), ec);
        if (id > 0 && ec == NfErrorCode::NoError) {
                m_context.uiState->projectsModeState()->setCurrentProject(id);
                QDialog::accept();
                return;
        }

        QString errorMessage;

        switch (ec) {
        case NfErrorCode::ProjectExists:
                errorMessage = tr("A project with the name '%1' already exists.")
                        .arg(name());
                break;

        case NfErrorCode::CreatePathError:
                errorMessage = tr("Can't create project directory '%1'.")
                        .arg(m_folderNameEdit->text());
                break;

        case NfErrorCode::DbError:
                errorMessage = tr("Database error: can't add project.");
                break;

        default:
                errorMessage = tr("An error occurred while adding the project.");
                break;
        }

        m_createErrorLabel->setText(errorMessage);
        m_createErrorLabel->show();
}

} // namespace NfDesktop

