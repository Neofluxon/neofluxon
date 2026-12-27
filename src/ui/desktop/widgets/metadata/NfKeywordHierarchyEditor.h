/**
 * File name: NfKeywordHierarchyEditor.h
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
 * Neofluxon is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef NF_KEYWORD_HIERARCHY_EDITOR_H
#define NF_KEYWORD_HIERARCHY_EDITOR_H

#include <QWidget>

namespace NfUi {
class NfKeywordHierarchyAdapter;
}

class QPushButton;
class QTreeView;

namespace NfDesktop {

class NfKeywordHierarchyModel;

class NfKeywordHierarchyEditor : public QWidget {
        Q_OBJECT

public:
        explicit NfKeywordHierarchyEditor(
                NfUi::NfKeywordHierarchyAdapter* adapter,
                QWidget* parent = nullptr);

private:
        int64_t selectedKeywordId() const;
        void addKeyword(bool asChild);
        void renameKeyword();
        void removeKeyword();
        void importHierarchy();
        void exportHierarchy();
        void updateActions();
        void selectKeyword(int64_t keywordId);

        NfKeywordHierarchyModel* m_model;
        QTreeView* m_tree;
        QPushButton* m_addRootButton;
        QPushButton* m_addChildButton;
        QPushButton* m_renameButton;
        QPushButton* m_removeButton;
};

} // namespace NfDesktop

#endif // NF_KEYWORD_HIERARCHY_EDITOR_H
