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
#include "NfContext.h"
#include "NfDesktopContext.h"
#include "NfProjectsAdapter.h"
#include "NfIngestModeDialog.h"
#include "NfUiProjectsModeState.h"
#include "core/NfLogger.h"

#include <QWidget>
#include <QDialog>
#include <QString>
#include <QCoreApplication>
#include <QMessageBox>

using namespace NfUi;

namespace NfDesktop {

NfAssetIngest::NfAssetIngest(const NfDesktopContext &ctx,
                                     QWidget* parent)
        : QObject(parent)
        , m_parentWidget{parent}
        , m_context{ctx}
{
}

void NfAssetIngest::ingest()
{
        if (NfIngestModeDialog(*m_context.uiContext, m_parentWidget).exec()
            != QDialog::Accepted) {
                NF_LOG_DEBUG("close dialog called");
                return;
        }

        NF_LOG_DEBUG("called");
}

} // namespace NfDesktop
