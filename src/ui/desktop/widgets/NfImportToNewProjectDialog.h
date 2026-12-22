/**
 * File name: NfImportToNewProjectDialog.h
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

#ifndef NF_IMPORT_TO_NEW_PROJECT_DIALOG_H
#define NF_IMPORT_TO_NEW_PROJECT_DIALOG_H

#include "NfImportDialogWidgets.h"

#include <QDialog>

#include <optional>

namespace NfUi {
struct NfContext;
}

namespace NfDesktop {

class NfImportToNewProjectDialog : public QDialog
{
        Q_OBJECT

public:
        explicit NfImportToNewProjectDialog(
                const NfCore::NfPhotoSource& source,
                const NfUi::NfContext& context,
                QWidget* parent = nullptr);

        NfCore::NfPhotoSource source() const;
        const std::optional<NfCore::NfProjectData>& project() const;
        NfImportMetadataOptions metadataOptions() const;
        NfBulkMetadataOptions bulkMetadataOptions() const;

private:
        void accept() override;

        NfImportNewProjectGeneralWidget* m_generalWidget{nullptr};
        NfImportTabsWidget* m_tabsWidget{nullptr};
        std::optional<NfCore::NfProjectData> m_project;
};

} // namespace NfDesktop

#endif // NF_IMPORT_TO_NEW_PROJECT_DIALOG_H
