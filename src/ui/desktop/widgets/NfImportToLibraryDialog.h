/**
 * File name: NfImportToLibraryDialog.h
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

#ifndef NF_IMPORT_TO_LIBRARY_DIALOG_H
#define NF_IMPORT_TO_LIBRARY_DIALOG_H

#include "NfImportDialogWidgets.h"

#include <QDialog>

#include <cstdint>
#include <memory>
#include <vector>

namespace NfCore {
class NfLibrary;
}

namespace NfDesktop {

class NfImportToLibraryDialog : public QDialog
{
        Q_OBJECT

public:
        explicit NfImportToLibraryDialog(const NfCore::NfPhotoSource& source,
                                         const std::vector<std::unique_ptr<NfCore::NfLibrary>>& libraries,
                                         std::int64_t currentLibraryId,
                                         QWidget* parent = nullptr);

        std::filesystem::path sourceFolder() const;
        std::int64_t selectedLibraryId() const;
        NfImportMetadataOptions metadataOptions() const;
        NfBulkMetadataOptions bulkMetadataOptions() const;

private:
        NfImportLibraryGeneralWidget* m_generalWidget{nullptr};
        NfImportTabsWidget* m_tabsWidget{nullptr};
};

} // namespace NfDesktop

#endif // NF_IMPORT_TO_LIBRARY_DIALOG_H
