/**
 * File name: NfNewProjectDialog.h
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

#ifndef NF_NEW_PROJECT_DIALOG_H
#define NF_NEW_PROJECT_DIALOG_H

#include "NfDialog.h"

#include <QString>

#include <filesystem>

class QLineEdit;
class QLabel;
class QTextEdit;
class QDialogButtonBox;
class QPushButton;

namespace NfUi {
class NfContext;
}

namespace NfDesktop {

class NfNewProjectDialog: public NfDialog
{
        Q_OBJECT

 public:
        explicit NfNewProjectDialog(const NfUi::NfContext& ctx,
                                    QWidget* parent = nullptr);

        QString name() const;
        QString description() const;
        std::filesystem::path path() const;

 private:
        void projectNameEdited();
        void projectPathEdited();
        void browse();
        void folderNameEdited();
        void validateInputs();
        bool validateProjectName(QString &errorText) const;
        bool validateParentPath(QString &errorText) const;
        bool validateFolderName(QString &errorText) const;
        QString generateFolderName(const QString &text);
        void validateProjectPath(bool ignoreIfExists = false);
        void accept() override;

        const NfUi::NfContext& m_context;

        // Project name
        QLineEdit* m_nameEdit{nullptr};
        QLabel* m_nameErrorLabel{nullptr};

        // Project description
        QTextEdit* m_descriptionEdit{nullptr};
        // Project path
        QLineEdit* m_pathEdit{nullptr};
        QLabel* m_pathErrorLabel{nullptr};
        QPushButton* m_browseButton{nullptr};
        // Folder name
        QLineEdit* m_folderNameEdit{nullptr};
        QLabel* m_folderNameErrorLabel{nullptr};
        bool m_isCustomFolderName{false};

        QLabel *m_createErrorLabel{nullptr};

        QDialogButtonBox* m_buttonBox{nullptr};
        QPushButton* m_dialogButtonOk{nullptr};

        std::filesystem::path m_projectsDefaultPath;
        std::filesystem::path m_folderPath;
};

} // namespace NfDesktop

#endif // NF_NEW_PROJECT_DIALOG_H
