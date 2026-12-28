/**
 * File name: NfKeywordPicker.cpp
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
 * This program is free software; you can redistribute it and/or modify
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

#include "NfKeywordPicker.h"
#include "NfKeywordHierarchyAdapter.h"
#include "NfKeywordHierarchyModel.h"

#include <QComboBox>
#include <QCompleter>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRect>
#include <QScreen>
#include <QStackedWidget>
#include <QTimer>
#include <QTreeView>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>

namespace NfDesktop {

NfKeywordPicker::NfKeywordPicker(
        NfUi::NfKeywordHierarchyAdapter* adapter,
        quint64 photoId,
        QWidget* parent)
        : QFrame{parent, Qt::Popup | Qt::FramelessWindowHint}
        , m_adapter{adapter}
        , m_photoId{photoId}
        , m_model{new NfKeywordHierarchyModel(adapter, this)}
{
        setObjectName("NfKeywordPicker");
        setAttribute(Qt::WA_StyledBackground);
        setMinimumWidth(360);
        setMaximumWidth(480);
        m_model->setPhotoId(m_photoId);
        setupUi();
        refreshSearchResults();
        refreshRecentKeywords();
        refreshParentSelector();
}

void NfKeywordPicker::setupUi()
{
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(8, 8, 8, 8);
        layout->setSpacing(6);

        m_searchInput = new QLineEdit(this);
        m_searchInput->setObjectName("KeywordSearchInput");
        m_searchInput->setPlaceholderText(tr("Search or create keyword..."));
        layout->addWidget(m_searchInput);

        m_pages = new QStackedWidget(this);
        m_pages->setObjectName("KeywordPickerPages");
        m_searchPage = new QWidget(m_pages);
        m_browsePage = new QWidget(m_pages);
        m_searchPage->setObjectName("KeywordSearchPage");
        m_browsePage->setObjectName("KeywordBrowsePage");

        setupSearchPage();
        setupBrowsePage();

        m_pages->addWidget(m_searchPage);
        m_pages->addWidget(m_browsePage);
        layout->addWidget(m_pages);

        setupCreationForm(layout);

        connectSignals();
}

void NfKeywordPicker::setupSearchPage()
{
        auto* searchLayout = new QVBoxLayout(m_searchPage);
        searchLayout->setContentsMargins(0, 0, 0, 0);
        searchLayout->setSpacing(5);

        auto* recentHeader = new QLabel(tr("Recent Keywords"), m_searchPage);
        recentHeader->setObjectName("KeywordSectionHeader");
        searchLayout->addWidget(recentHeader);

        m_recentList = new QListWidget(m_searchPage);
        m_recentList->setObjectName("KeywordRecentList");
        m_recentList->setSelectionMode(QAbstractItemView::NoSelection);
        m_recentList->setMaximumHeight(180);
        searchLayout->addWidget(m_recentList);

        m_matchesList = new QListWidget(m_searchPage);
        m_matchesList->setObjectName("KeywordMatchesList");
        m_matchesList->setSelectionMode(QAbstractItemView::NoSelection);
        m_matchesList->setMaximumHeight(180);
        searchLayout->addWidget(m_matchesList);

        m_browseButton = new QPushButton(tr("Browse hierarchy..."), m_searchPage);
        m_browseButton->setObjectName("KeywordBrowseAction");
        searchLayout->addWidget(m_browseButton);

        m_createAction = new QPushButton(m_searchPage);
        m_createAction->setObjectName("KeywordCreateAction");
        m_createAction->setProperty("primary", true);
        searchLayout->addWidget(m_createAction);

        m_footer = new QLabel(tr("Type a keyword to search or create..."),
                              m_searchPage);
        m_footer->setObjectName("KeywordPickerHint");
        m_footer->setWordWrap(true);
        searchLayout->addWidget(m_footer);
}

void NfKeywordPicker::setupBrowsePage()
{
        auto* browseLayout = new QVBoxLayout(m_browsePage);
        browseLayout->setContentsMargins(0, 0, 0, 0);
        browseLayout->setSpacing(5);
        m_backButton = new QPushButton(tr("Back to search"), m_browsePage);
        m_backButton->setObjectName("KeywordBackAction");
        browseLayout->addWidget(m_backButton);

        m_tree = new QTreeView(m_browsePage);
        m_tree->setObjectName("KeywordHierarchyTree");
        m_tree->setModel(m_model);
        m_tree->setHeaderHidden(true);
        m_tree->setRootIsDecorated(true);
        m_tree->setUniformRowHeights(true);
        m_tree->setMinimumHeight(190);
        m_tree->setMaximumHeight(300);
        m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
        browseLayout->addWidget(m_tree, 1);

        m_createHereButton = new QPushButton(tr("+ Create new keyword here..."),
                                             m_browsePage);
        m_createHereButton->setObjectName("KeywordCreateHereAction");
        browseLayout->addWidget(m_createHereButton);

        m_browseHint = new QLabel(tr("Select an existing keyword to assign,"
                                     "or click '+' to create "
                                     "a child keyword."),
                                  m_browsePage);
        m_browseHint->setObjectName("KeywordPickerHint");
        m_browseHint->setWordWrap(true);
        browseLayout->addWidget(m_browseHint);
}

void NfKeywordPicker::setupCreationForm(QVBoxLayout* layout)
{
        m_creationForm = new QWidget(this);
        m_creationForm->setObjectName("KeywordCreationForm");
        auto* formLayout = new QVBoxLayout(m_creationForm);
        formLayout->setContentsMargins(0, 5, 0, 0);
        formLayout->setSpacing(5);

        m_creationHeading = new QLabel(tr("Create keyword"), m_creationForm);
        m_creationHeading->setObjectName("KeywordCreationHeading");
        formLayout->addWidget(m_creationHeading);

        m_creationName = new QLineEdit(m_creationForm);
        m_creationName->setObjectName("KeywordCreationName");
        m_creationName->setPlaceholderText(tr("Keyword name"));
        formLayout->addWidget(m_creationName);

        m_parentSelector = new QComboBox(m_creationForm);
        m_parentSelector->setObjectName("KeywordParentSelector");
        m_parentSelector->setEditable(true);
        m_parentSelector->setInsertPolicy(QComboBox::NoInsert);
        formLayout->addWidget(m_parentSelector);

        m_creationError = new QLabel(m_creationForm);
        m_creationError->setObjectName("KeywordCreationError");
        m_creationError->setWordWrap(true);
        formLayout->addWidget(m_creationError);

        auto* buttonLayout = new QHBoxLayout;
        m_cancelCreationButton = new QPushButton(tr("Cancel"), m_creationForm);
        m_cancelCreationButton->setObjectName("KeywordCancelButton");
        m_createOnlyButton = new QPushButton(tr("Create only"), m_creationForm);
        m_createOnlyButton->setObjectName("KeywordCreateOnlyButton");
        m_createAndAssignButton = new QPushButton(tr("Create and assign"),
                                                  m_creationForm);
        m_createAndAssignButton->setObjectName("KeywordCreateAndAssignButton");
        m_createAndAssignButton->setProperty("primary", true);
        buttonLayout->addWidget(m_cancelCreationButton);
        buttonLayout->addStretch();
        buttonLayout->addWidget(m_createOnlyButton);
        buttonLayout->addWidget(m_createAndAssignButton);
        formLayout->addLayout(buttonLayout);
        m_creationForm->hide();
        layout->addWidget(m_creationForm);
}

void NfKeywordPicker::connectSignals()
{
        QObject::connect(m_searchInput,
                         &QLineEdit::textChanged,
                         this,
                         [this] {
                                 refreshSearchResults();
                                 refreshRecentKeywords();
                         });
        QObject::connect(m_searchInput,
                         &QLineEdit::returnPressed,
                         this,
                         [this] {
                                 if (m_matchesList->count() == 1) {
                                         const auto& item = m_matchesList->item(0);
                                         toggleKeyword(item->data(Qt::UserRole).toLongLong());
                                         return;
                                 }

                                 if (!m_searchInput->text().trimmed().isEmpty())
                                         beginCreation(-1, m_searchInput->text().trimmed());
                         });
        QObject::connect(m_recentList,
                         &QListWidget::itemClicked,
                         this,
                         [this](QListWidgetItem* item) {
                                 const auto keywordId =
                                         item->data(Qt::UserRole).toLongLong();
                                 QTimer::singleShot(0, this, [this, keywordId] {
                                         toggleKeyword(keywordId);
                                 });
                         });
        QObject::connect(m_matchesList,
                         &QListWidget::itemClicked,
                         this,
                         [this](QListWidgetItem* item) {
                                 const auto keywordId =
                                         item->data(Qt::UserRole).toLongLong();
                                 QTimer::singleShot(0, this, [this, keywordId] {
                                         toggleKeyword(keywordId);
                                 });
                         });
        QObject::connect(m_browseButton,
                         &QPushButton::clicked,
                         this,
                         [this] {
                                 m_pages->setCurrentWidget(m_browsePage);
                         });
        QObject::connect(m_backButton,
                         &QPushButton::clicked,
                         this,
                         [this] {
                                 m_pages->setCurrentWidget(m_searchPage);
                         });
        QObject::connect(m_tree,
                         &QTreeView::clicked,
                         this,
                         [this](const QModelIndex& index) {
                                 const auto keywordId = m_model->keywordId(index);
                                 QTimer::singleShot(0, this, [this, keywordId] {
                                         toggleKeyword(keywordId);
                                 });
                         });
        QObject::connect(m_createAction,
                         &QPushButton::clicked,
                         this,
                         [this] {
                                 beginCreation(-1, m_searchInput->text().trimmed());
                         });
        QObject::connect(m_createHereButton,
                         &QPushButton::clicked,
                         this,
                         [this] {
                                 const auto selectedId =
                                         m_model->keywordId(m_tree->currentIndex());
                                 beginCreation(selectedId, {});
                         });
        QObject::connect(m_cancelCreationButton,
                         &QPushButton::clicked,
                         this,
                         [this] {
                                 m_creationForm->hide();
                         });
        QObject::connect(m_createOnlyButton,
                         &QPushButton::clicked,
                         this,
                         [this] {
                                 createKeyword(false);
                         });
        QObject::connect(m_createAndAssignButton,
                         &QPushButton::clicked,
                         this,
                         [this] {
                                 createKeyword(true);
                         });
}

void NfKeywordPicker::showBelow(const QRect& anchorGlobalRect, QScreen* screen)
{
        adjustSize();
        resize(std::max(width(), anchorGlobalRect.width()), height());
        auto position = anchorGlobalRect.bottomLeft() + QPoint{0, 1};
        if (screen) {
                const auto available = screen->availableGeometry();
                if (position.x() + width() > available.right())
                        position.setX(available.right() - width());
                if (position.y() + height() > available.bottom())
                        position.setY(anchorGlobalRect.top() - height());
                position.setX(std::max(position.x(), available.left()));
                position.setY(std::max(position.y(), available.top()));
        }
        move(position);
        show();
        m_searchInput->setFocus(Qt::PopupFocusReason);
        m_searchInput->selectAll();
}

QString NfKeywordPicker::displayLabel(const QModelIndex& index) const
{
        auto label = m_model->keywordPath(index);
        label += QString(" (%1)")
                .arg(index.data(NfKeywordHierarchyModel::KeywordPhotoCountRole)
                .toLongLong());
        return label;
}

void NfKeywordPicker::refreshSearchResults()
{
        const auto query = m_searchInput->text().trimmed();
        m_matchesList->clear();
        const bool searching = !query.isEmpty();
        m_recentList->setVisible(!searching);
        m_searchPage->findChild<QLabel*>("KeywordSectionHeader")
                ->setVisible(!searching);
        m_browseButton->setVisible(!searching);
        m_createAction->setVisible(searching);
        m_matchesList->setVisible(searching);
        if (!searching) {
                m_footer->setText(tr("Type a keyword to search or create..."));
                return;
        }

        const auto matches = m_model->searchMatches(query);
        for (const auto& index : matches) {
                auto* item = new QListWidgetItem(displayLabel(index), m_matchesList);
                item->setIcon(index.data(Qt::DecorationRole).value<QIcon>());
                item->setData(Qt::UserRole,
                              QVariant::fromValue<qlonglong>(
                              m_model->keywordId(index)));
        }
        m_createAction->setText(tr("+ Create keyword '%1'").arg(query));
        m_footer->setText(matches.isEmpty()
                          ? tr("No existing matches. Creating adds a new "
                               "keyword to the hierarchy.")
                          : tr("Choose an existing match to avoid "
                               "creating a duplicate."));
}

void NfKeywordPicker::refreshRecentKeywords()
{
        m_recentList->clear();
        const auto query = m_searchInput->text().trimmed();
        if (!query.isEmpty())
                return;

        for (const auto& index : m_model->recentKeywords()) {
                auto* item = new QListWidgetItem(displayLabel(index), m_recentList);
                item->setIcon(index.data(Qt::DecorationRole).value<QIcon>());
                item->setData(Qt::UserRole,
                              QVariant::fromValue<qlonglong>(
                                      m_model->keywordId(index)));
        }
}

void NfKeywordPicker::refreshParentSelector()
{
        const auto parentId = m_parentSelector->currentData().toLongLong();
        m_parentSelector->clear();
        m_parentSelector->addItem(tr("Top level"), QVariant::fromValue<qlonglong>(-1));
        for (int row = 0; row < m_model->rowCount(); ++row) {
                const auto rootIndex = m_model->index(row, 0);
                const auto append = [this](const auto& self,
                                           const QModelIndex& parent) -> void {
                        m_parentSelector->addItem(
                                m_model->keywordPath(parent),
                                QVariant::fromValue<qlonglong>(
                                        m_model->keywordId(parent)));
                        for (int child = 0; child < m_model->rowCount(parent); ++child)
                                self(self, m_model->index(child, 0, parent));
                };
                append(append, rootIndex);
        }

        auto* completer = m_parentSelector->completer();
        if (completer)
                completer->setCaseSensitivity(Qt::CaseInsensitive);
        const auto selectedIndex = m_parentSelector->findData(parentId);
        m_parentSelector->setCurrentIndex(selectedIndex >= 0 ? selectedIndex : 0);
}

void NfKeywordPicker::toggleKeyword(int64_t keywordId)
{
        const auto index = m_model->indexForKeyword(keywordId);
        if (!index.isValid() || m_photoId == 0)
                return;

        const bool assigned = !index.data(NfKeywordHierarchyModel::KeywordAssignedRole).toBool();
        bool succeeded = false;
        preserveTreeState([this, keywordId, assigned, &succeeded] {
                succeeded = m_model->assignKeyword(keywordId, assigned);
        });

        if (!succeeded) {
                const auto message = tr("Could not update the keyword assignment.");
                m_creationError->setText(message);
                m_footer->setText(message);
                m_browseHint->setText(message);
                return;
        }

        refreshParentSelector();
        refreshSearchResults();
        refreshRecentKeywords();

        emit keywordAssigned(QString::number(keywordId), assigned);
}

void NfKeywordPicker::beginCreation(int64_t parentId, const QString& name)
{
        refreshParentSelector();
        const auto parentIndex = m_parentSelector->findData(
                QVariant::fromValue<qlonglong>(parentId));
        m_parentSelector->setCurrentIndex(parentIndex >= 0 ? parentIndex : 0);
        m_creationHeading->setText(parentId >= 0
                ? tr("New keyword under '%1'")
                          .arg(m_model->keywordPath(
                                  m_model->indexForKeyword(parentId)))
                : tr("Create keyword"));
        m_creationName->setText(name);
        m_creationError->clear();
        m_creationForm->show();
        m_creationName->setFocus(Qt::PopupFocusReason);
        m_creationName->selectAll();

        adjustSize();
}

void NfKeywordPicker::createKeyword(bool assignToPhoto)
{
        const auto name = m_creationName->text().trimmed();
        if (name.isEmpty()) {
                m_creationError->setText(tr("Enter a keyword name."));
                m_creationName->setFocus();
                return;
        }

        const auto parentText = m_parentSelector->currentText().trimmed();
        const auto parentIndex =
                m_parentSelector->findText(parentText, Qt::MatchExactly);
        if (parentIndex < 0) {
                m_creationError->setText(
                        tr("Choose a parent from the hierarchy list."));
                m_parentSelector->setFocus();
                return;
        }

        const auto parentId = m_parentSelector->itemData(parentIndex).toLongLong();
        const auto utf8 = name.toUtf8();
        int64_t keywordId = -1;
        preserveTreeState([this, &keywordId, &utf8, parentId, assignToPhoto] {
                keywordId = m_model->createKeyword(
                        std::string_view{utf8.constData(),
                                         static_cast<std::size_t>(utf8.size())},
                        parentId,
                        assignToPhoto);
        });

        if (keywordId <= 0) {
                m_creationError->setText(tr("Could not create the keyword. A keyword with that "
                                            "name may already exist under this parent."));
                return;
        }

        m_creationForm->hide();
        m_searchInput->clear();
        refreshParentSelector();
        refreshSearchResults();
        refreshRecentKeywords();
        const auto parentString = parentId >= 0
                ? QString::number(parentId) : QString{};
        emit keywordCreated(QString::number(keywordId), parentString,
                            assignToPhoto);
        if (assignToPhoto)
                emit keywordAssigned(QString::number(keywordId), true);
}

void NfKeywordPicker::preserveTreeState(const std::function<void()>& operation)
{
        QList<int64_t> expandedIds;
        for (int row = 0; row < m_model->rowCount(); ++row) {
                const auto collect = [this, &expandedIds](const auto& self,
                                                         const QModelIndex& parent)
                        -> void {
                        if (m_tree->isExpanded(parent))
                                expandedIds.push_back(m_model->keywordId(parent));
                        for (int child = 0; child < m_model->rowCount(parent); ++child)
                                self(self, m_model->index(child, 0, parent));
                };
                collect(collect, m_model->index(row, 0));
        }

        operation();

        restoreExpanded(expandedIds);
}

void NfKeywordPicker::restoreExpanded(const QList<int64_t>& expandedIds)
{
        for (const auto keywordId : expandedIds) {
                const auto index = m_model->indexForKeyword(keywordId);
                if (index.isValid())
                        m_tree->setExpanded(index, true);
        }
}

} // namespace NfDesktop
