/**
 * File name: NfLibraryModeState.h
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

#ifndef NF_UI_LIBRARY_STATE_H
#define NF_UI_LIBRARY_STATE_H

#include "core/library/NfLibraryQuery.h"

#include <QObject>

#include <cstdint>

namespace NfUi {

class NfUiBrowserState;

class NfUiLibraryModeState : public QObject
{
    Q_OBJECT

public:
        explicit NfUiLibraryModeState(QObject* parent = nullptr);
        void setQuery(const NfCore::NfLibraryQuery& query);
        const NfCore::NfLibraryQuery& query() const;
        NfUiBrowserState* browser() const;
        void setCurrentLibrary(int64_t libraryId);
        int64_t currentLibrary() const;

signals:
        void currentLibraryChanged(int64_t libraryId);
        void queryChanged(const NfCore::NfLibraryQuery& query);

private:
        int64_t m_currentLibrary{1};
        NfCore::NfLibraryQuery m_query;
        NfUiBrowserState *m_browserState;
};

} // namespace NfUi

#endif // NF_UI_LIBRARY_STATE_H
