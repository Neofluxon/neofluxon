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
#include "NfUiProjectsModeState.h"
#include "NfContext.h"
#include "NfDesktopContext.h"
#include "NfProjectsAdapter.h"
#include "NfIngestModeDialog.h"
#include "widgets/NfImportToProjectDialog.h"
#include "NfNewProjectDialog.h"
#include "core/NfPhotoSource.h"
#include "core/NfLogger.h"

#include <QWidget>
#include <QDialog>
#include <QString>
#include <QCoreApplication>
#include <QMessageBox>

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

void NfAssetIngest::ingest(const NfPhotoSource& source)
{
        NfIngestModeDialog dialog(m_parentWidget);
        if (dialog.exec() != QDialog::Accepted)
                return;

        switch(dialog.ingestMode()) {
        case NfIngestModeDialog::IngestMode::NewProject:
                addNewProject(source);
                break;
        case NfIngestModeDialog::IngestMode::CurrentProject:
                addToCurrentProject(source);
                break;
        case NfIngestModeDialog::IngestMode::Library:
                addToLibrary(source);
                break;
        }
}

void NfAssetIngest::addNewProject(const NfPhotoSource& source)
{
        NfNewProjectDialog dialog(*m_context.uiContext, m_parentWidget);
        if (dialog.exec() != QDialog::Accepted)
                return;

        addToCurrentProject(source);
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

        NfImportToProjectDialog dialog(source, *project, m_parentWidget);
        dialog.exec();
}

void NfAssetIngest::addToLibrary(const NfPhotoSource& source)
{
}

} // namespace NfDesktop
