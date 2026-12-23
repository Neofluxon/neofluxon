/**
 * File name: NfUiProjectModeState.cpp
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

#include "NfUiProjectModeState.h"
#include "NfUiBrowserState.h"

using namespace NfCore;

namespace NfUi {

NfUiProjectModeState::NfUiProjectModeState(QObject* parent)
    : QObject(parent)
    , m_browserState{new NfUiBrowserState(this)}
{
}

void NfUiProjectModeState::setProjectId(int64_t id)
{
        m_projectId = id;
        emit projectIdChanged(m_projectId);
}

int64_t NfUiProjectModeState::projectId() const
{
        return m_projectId;
}

void NfUiProjectModeState::setQuery(const NfProjectQuery& q)
{
        const auto projectIdChanged = m_projectId != q.projectId;
        m_projectId = q.projectId;
        m_query = q;
        if (projectIdChanged)
                emit this->projectIdChanged(m_projectId);
        emit queryChanged(m_query);
}

const NfProjectQuery& NfUiProjectModeState::query() const
{
        return m_query;
}

NfUiBrowserState* NfUiProjectModeState::browser() const
{
        return m_browserState;
}

} // namespace NfUi
