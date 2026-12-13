/**
 * File name: NfArchiveProjectDialog.h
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

#ifndef NF_ARCHIVE_PROJECT_DIALOG_H
#define NF_ARCHIVE_PROJECT_DIALOG_H

#include "NfDialog.h"
#include "core/projects/NfArchiveProjectTaskData.h"

#include <QList>
#include <QPair>
#include <QString>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QPushButton;

namespace NfDesktop {

class NfArchiveProjectDialog : public NfDialog
{
        Q_OBJECT

public:
        explicit NfArchiveProjectDialog(const QString& projectName,
                                        const QList<QPair<QString, qint64>>& libraries,
                                        qint64 currentLibraryId,
                                        QWidget* parent = nullptr);
        NfCore::NfArchiveProjectOptions archiveOptions() const;

private:
        QComboBox* m_libraryCombo{nullptr};
        QCheckBox* m_deleteRejected{nullptr};
        QCheckBox* m_moveFolder{nullptr};
        QLineEdit* m_archivePath{nullptr};
        QPushButton* m_browseButton{nullptr};
};

} // namespace NfDesktop

#endif // NF_ARCHIVE_PROJECT_DIALOG_H
