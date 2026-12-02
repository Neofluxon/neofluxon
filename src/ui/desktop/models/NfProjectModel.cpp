/**
 * File name: NfProjectModel.cpp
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

#include "NfProjectModel.h"
#include "NfContext.h"
#include "NfDesktopContext.h"
#include "NfUiState.h"
#include "NfUiProjectModeState.h"
#include "NfBrowserModel.h"
#include "core/projects/NfProjectQuery.h"
#include "core/projects/NfProjectPhotoSource.h"

using namespace NfCore;
using namespace NfUi;

namespace NfDesktop {

NfProjectModel::NfProjectModel(const NfDesktopContext& ctx, QObject *parent)
        : QObject(parent)
        , m_context{ctx}
        , m_browserModel{new NfBrowserModel(m_context.uiContext, this)}
{
        QObject::connect(m_context.uiState()->projectModeState(),
                         &NfUiProjectModeState::queryChanged,
                         this,
                         &NfProjectModel::setQuery);
}

void NfProjectModel::setQuery(const NfProjectQuery &query)
{
        m_browserModel->setSource(NfProjectPhotoSource{query});
}

NfBrowserModel* NfProjectModel::browser() const
{
        return m_browserModel;
}

} // namespace NfDesktop
