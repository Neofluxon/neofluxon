/**
 * File name: NfAssetIngest.cpp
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

#include "NfAssetIngest.h"
#include "NfUiState.h"
#include "NfUiLibraryModeState.h"
#include "NfUiProjectsModeState.h"
#include "NfContext.h"
#include "NfDesktopContext.h"
#include "NfLibraryAdapter.h"
#include "NfProjectsAdapter.h"
#include "widgets/NfImportToCurrentProjectDialog.h"
#include "widgets/NfImportToLibraryDialog.h"
#include "widgets/NfImportToNewProjectDialog.h"
#include "core/NfPhotoSource.h"
#include "core/NfLogger.h"
#include "core/library/NfLibrary.h"

#include <QWidget>
#include <QDialog>
#include <QString>

#include <algorithm>
#include <cstdint>

using namespace NfCore;
using namespace NfUi;

namespace NfDesktop {

NfAssetIngest::NfAssetIngest(const NfDesktopContext &ctx,
                             QWidget* parent)
        : QObject(parent)
        , m_parentWidget{parent}
        , m_context{ctx}
{
}

void NfAssetIngest::addNewProject(const NfPhotoSource& source)
{
        NfImportToNewProjectDialog dialog(
                source, *m_context.uiContext, m_parentWidget);
        if (dialog.exec() != QDialog::Accepted || !dialog.project())
                return;

        m_context.projects()->importSource(
                static_cast<std::uint64_t>(dialog.project()->id),
                dialog.source());
}

void NfAssetIngest::addToCurrentProject(const NfPhotoSource& source)
{
        const auto projectId = m_context.uiState()->projectsModeState()->currentProject();
        if (projectId <= 0 || !m_context.projects()->getProject(projectId)) {
                NF_LOG_ERROR("cannot import photos: no project is selected");
                return;
        }

        m_context.projects()->importSource(projectId, source);
}

void NfAssetIngest::showImportToCurrentProjectDialog(const NfPhotoSource& source)
{
        const auto projectId = m_context.uiState()->projectsModeState()->currentProject();
        if (projectId <= 0) {
                NF_LOG_ERROR("cannot show import dialog: no project is selected");
                return;
        }

        const auto project = m_context.projects()->getProject(projectId);
        if (!project) {
                NF_LOG_ERROR("cannot show import dialog: current project not found");
                return;
        }

        NfImportToCurrentProjectDialog dialog(source, *project, m_parentWidget);
        if (dialog.exec() == QDialog::Accepted)
                addToCurrentProject(dialog.source());
}

void NfAssetIngest::showImportToLibraryDialog(const NfPhotoSource& source)
{
        const auto libraryId = m_context.uiState()->libraryModeState()->currentLibrary();
        if (libraryId <= 0) {
                NF_LOG_ERROR("cannot show import dialog: no library is selected");
                return;
        }

        const auto libraries = m_context.library()->libraries();
        const auto currentLibraryFound = std::any_of(
                libraries.begin(),
                libraries.end(),
                [libraryId](const auto& library) {
                        return library && library->id() == libraryId;
                });
        if (!currentLibraryFound) {
                NF_LOG_ERROR("cannot show import dialog: current library not found");
                return;
        }

        NfImportToLibraryDialog dialog(source,
                                       libraries,
                                       libraryId,
                                       m_parentWidget);
        if (dialog.exec() != QDialog::Accepted)
                return;

        const auto selectedLibraryId = dialog.selectedLibraryId();
        if (selectedLibraryId <= 0) {
                NF_LOG_ERROR("cannot import photos: no library is selected");
                return;
        }

        m_context.library()->importPath(
                dialog.sourceFolder(),
                static_cast<std::uint64_t>(selectedLibraryId));
}

} // namespace NfDesktop
