/**
 * File name: NfProjectToolBar.h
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

#ifndef NF_PROJECT_TOOLBAR_H
#define NF_PROJECT_TOOLBAR_H

#include "NfStyledWidget.h"

#include <cstdint>

class QToolButton;

namespace NfDesktop {

class NfDesktopContext;

class NfProjectToolBar : public NfStyledWidget
{
        Q_OBJECT

public:
        explicit NfProjectToolBar(const NfDesktopContext& context,
                                  QWidget* parent = nullptr);
        ~NfProjectToolBar() override = default;

private:
        void openCurrentProject();
        void openCurrentProjectFolder();
        void renameCurrentProject();
        void updateProjectName(uint64_t projectId);

        const NfDesktopContext& m_context;
        QToolButton* m_projectButton{nullptr};
        QToolButton* m_projectMenuButton{nullptr};
        QToolButton* m_projectFolderButton{nullptr};
};

} // namespace NfDesktop

#endif // NF_PROJECT_TOOLBAR_H
