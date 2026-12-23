/**
 * File name: NfProjectModeState.h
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

#ifndef NF_UI_PROJECT_STATE_H
#define NF_UI_PROJECT_STATE_H

#include "core/projects/NfProjectQuery.h"

#include <QObject>

#include <cstdint>

namespace NfUi {

class NfUiBrowserState;

class NfUiProjectModeState : public QObject
{
    Q_OBJECT

public:
        explicit NfUiProjectModeState(QObject* parent = nullptr);
        void setProjectId(int64_t id);
        int64_t projectId() const;
        void setQuery(const NfCore::NfProjectQuery& query);
        const NfCore::NfProjectQuery& query() const;
        NfUiBrowserState* browser() const;

signals:
        void projectIdChanged(int64_t projectId);
        void queryChanged(const NfCore::NfProjectQuery& query);

private:
        int64_t m_projectId{};
        NfCore::NfProjectQuery m_query;
        NfUiBrowserState *m_browserState;
};

} // namespace NfUi

#endif // NF_UI_PROJECT_STATE_H
