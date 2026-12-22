/**
 * File name: NfAssetIngest.h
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

#ifndef NF_ASSET_INGEST_H
#define NF_ASSET_INGEST_H

#include "core/NfPhotoSource.h"
#include "core/NfImportOptions.h"

#include <QObject>

class QWidget;

namespace NfUi {
class NfProjectsAdapter;
}

namespace NfDesktop {

class NfDesktopContext;

class NfAssetIngest: public QObject
{
        Q_OBJECT

public:
        explicit NfAssetIngest(const NfDesktopContext &ctx,
                               QWidget* parent = nullptr);

public slots:
        void addNewProject(const NfCore::NfPhotoSource& source);
        void addToCurrentProject(
                const NfCore::NfPhotoSource& source,
                NfCore::NfImportOptions options = {});
        void showImportToCurrentProjectDialog(const NfCore::NfPhotoSource& source);
        void showImportToLibraryDialog(const NfCore::NfPhotoSource& source);

private:
        const NfDesktopContext& m_context;
        QWidget *m_parentWidget;
};

} // namespace NfDesktopContext

#endif // NF_ASSET_INGEST_H
