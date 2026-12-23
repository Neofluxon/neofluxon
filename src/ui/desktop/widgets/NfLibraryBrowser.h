/**
 * File name: NfLibraryBrowser.h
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

#ifndef NF_LIBRARY_BROWSER_H
#define NF_LIBRARY_BROWSER_H

#include <QWidget>
#include <cstdint>

class QVBoxLayout;

namespace NfUi {
class NfUiLibraryModeState;
}

namespace NfDesktop {

class NfDesktopContext;
class NfLibraryTreeModel;
class NfLibraryListView;
class NfRepresentationListView;
class NfLibraryTreeView;

class NfLibraryBrowser : public QWidget
{
        Q_OBJECT

public:
        explicit NfLibraryBrowser(const NfDesktopContext& context,
                                  QWidget *parent = nullptr);

protected slots:
        void addLibrary();
        void renameLibrary(int64_t libraryId);
        void removeLibrary(int64_t libraryId);

private:
        void setupUi();
        void setCurrentLibrary();

private:
        const NfDesktopContext& m_context;
        NfUi::NfUiLibraryModeState *m_state;
        NfLibraryTreeModel *m_model;
        QVBoxLayout *m_mainLayout{nullptr};
        NfLibraryListView *m_libraryListView{nullptr};
        NfRepresentationListView *m_representationListView{nullptr};
        NfLibraryTreeView *m_libraryTreeView{nullptr};
};

} // namespace NfDesktop

#endif // NF_LIBRARY_BROWSER_H
