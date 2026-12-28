/**
 * File name: NfKeywordPicker.h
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
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef NF_KEYWORD_PICKER_H
#define NF_KEYWORD_PICKER_H

#include <QFrame>
#include <QList>
#include <QModelIndex>

#include <cstdint>
#include <functional>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QModelIndex;
class QPushButton;
class QRect;
class QScreen;
class QStackedWidget;
class QTreeView;
class QVBoxLayout;
class QWidget;

namespace NfUi {
class NfKeywordHierarchyAdapter;
}

namespace NfDesktop {

class NfKeywordHierarchyModel;

class NfKeywordPicker : public QFrame
{
        Q_OBJECT

public:
        explicit NfKeywordPicker(NfUi::NfKeywordHierarchyAdapter* adapter,
                                 quint64 photoId,
                                 QWidget* parent = nullptr);
        void showBelow(const QRect& anchorGlobalRect, QScreen* screen);

signals:
        void keywordAssigned(QString nodeId, bool assigned);
        void keywordCreated(QString nodeId, QString parentId, bool assigned);

private:
        void setupUi();
        void setupSearchPage();
        void setupBrowsePage();
        void setupCreationForm(QVBoxLayout* layout);
        void connectSignals();
        void refreshSearchResults();
        void refreshRecentKeywords();
        void refreshParentSelector();
        void toggleKeyword(int64_t keywordId);
        void beginCreation(int64_t parentId, const QString& name = {});
        void createKeyword(bool assignToPhoto);
        void preserveTreeState(const std::function<void()>& operation);
        void restoreExpanded(const QList<int64_t>& expandedIds);
        QString displayLabel(const QModelIndex& index) const;

        NfUi::NfKeywordHierarchyAdapter* m_adapter;
        quint64 m_photoId;
        NfKeywordHierarchyModel* m_model{nullptr};
        QStackedWidget* m_pages{nullptr};
        QWidget* m_searchPage{nullptr};
        QWidget* m_browsePage{nullptr};
        QLineEdit* m_searchInput{nullptr};
        QListWidget* m_recentList{nullptr};
        QListWidget* m_matchesList{nullptr};
        QTreeView* m_tree{nullptr};
        QPushButton* m_backButton{nullptr};
        QPushButton* m_browseButton{nullptr};
        QPushButton* m_createAction{nullptr};
        QPushButton* m_createHereButton{nullptr};
        QWidget* m_creationForm{nullptr};
        QLabel* m_creationHeading{nullptr};
        QLineEdit* m_creationName{nullptr};
        QComboBox* m_parentSelector{nullptr};
        QLabel* m_creationError{nullptr};
        QPushButton* m_cancelCreationButton{nullptr};
        QPushButton* m_createOnlyButton{nullptr};
        QPushButton* m_createAndAssignButton{nullptr};
        QLabel* m_footer{nullptr};
        QLabel* m_browseHint{nullptr};
};

} // namespace NfDesktop

#endif // NF_KEYWORD_PICKER_H
