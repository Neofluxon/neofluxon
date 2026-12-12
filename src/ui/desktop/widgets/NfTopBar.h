/**
 * File name: NfTopBar.h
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

#ifndef NF_TOPBAR_H
#define NF_TOPBAR_H

#include "NfStyledWidget.h"
#include "NfUiState.h"

namespace NfUi {
class NfUiBrowserState;
}

class QLabel;
class QToolButton;
class QHBoxLayout;

namespace NfDesktop {

class NfDesktopContext;
class NfBrowserViewModeBar;

class NfTopBar : public NfStyledWidget {
        Q_OBJECT

public:
        explicit NfTopBar(const NfDesktopContext& ctx, QWidget *parent = nullptr);
        virtual ~NfTopBar() = default;

protected:
        void showProjectsControls();
        void showFolderControls();
        void showLibraryControls();

protected slots:
        void onModeChanged(NfUi::NfUiMode mode);

private:
        void createCurrentProjectControls(QHBoxLayout *topBarLayout);
        void showBrowserViewModeBar(NfUi::NfUiBrowserState* state);
        void updateLibraryName(uint64_t libraryId);
        void updateProjectName(uint64_t projectId);

        const NfDesktopContext& m_context;
        NfBrowserViewModeBar *m_browserViewModeBar{nullptr};
        QLabel* m_libraryName{nullptr};
        QToolButton* m_projectButton{nullptr};
};

} // namespace NfDesktop

#endif // NF_TOPBAR_H
