/**
 * File name: NfKeywordHierarchyEditor.cpp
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

#include "NfKeywordHierarchyEditor.h"

#include "NfKeywordHierarchyModel.h"
#include "NfKeywordHierarchyAdapter.h"
#include "core/utils/NfFileUtils.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeView>
#include <QVBoxLayout>

namespace NfDesktop {

NfKeywordHierarchyEditor::NfKeywordHierarchyEditor(
        NfUi::NfKeywordHierarchyAdapter* adapter,
        QWidget* parent)
        : QWidget{parent}
        , m_model{new NfKeywordHierarchyModel(adapter, this)}
        , m_tree{new QTreeView(this)}
        , m_addRootButton{new QPushButton(tr("Add Root"), this)}
        , m_addChildButton{new QPushButton(tr("Add Child"), this)}
        , m_renameButton{new QPushButton(tr("Rename"), this)}
        , m_removeButton{new QPushButton(tr("Remove"), this)}
{
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);

        auto* description = new QLabel(
                tr("Manage the shared keyword hierarchy. Import merges keywords "
                   "with the existing hierarchy."),
                this);
        description->setWordWrap(true);
        layout->addWidget(description);

        m_tree->setModel(m_model);
        m_tree->setHeaderHidden(true);
        m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
        m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(m_tree, 1);

        auto* editLayout = new QHBoxLayout;
        editLayout->addWidget(m_addRootButton);
        editLayout->addWidget(m_addChildButton);
        editLayout->addWidget(m_renameButton);
        editLayout->addWidget(m_removeButton);
        editLayout->addStretch();
        layout->addLayout(editLayout);

        auto* fileLayout = new QHBoxLayout;
        auto* importButton = new QPushButton(tr("Import…"), this);
        auto* exportButton = new QPushButton(tr("Export…"), this);
        fileLayout->addWidget(importButton);
        fileLayout->addWidget(exportButton);
        fileLayout->addStretch();
        layout->addLayout(fileLayout);

        QObject::connect(m_addRootButton, &QPushButton::clicked,
                         this, [this] { addKeyword(false); });
        QObject::connect(m_addChildButton, &QPushButton::clicked,
                         this, [this] { addKeyword(true); });
        QObject::connect(m_renameButton, &QPushButton::clicked,
                         this, &NfKeywordHierarchyEditor::renameKeyword);
        QObject::connect(m_removeButton, &QPushButton::clicked,
                         this, &NfKeywordHierarchyEditor::removeKeyword);
        QObject::connect(importButton, &QPushButton::clicked,
                         this, &NfKeywordHierarchyEditor::importHierarchy);
        QObject::connect(exportButton, &QPushButton::clicked,
                         this, &NfKeywordHierarchyEditor::exportHierarchy);
        QObject::connect(m_tree->selectionModel(),
                         &QItemSelectionModel::selectionChanged,
                         this,
                         &NfKeywordHierarchyEditor::updateActions);
        updateActions();
}

int64_t NfKeywordHierarchyEditor::selectedKeywordId() const
{
        return m_model->keywordId(m_tree->currentIndex());
}

void NfKeywordHierarchyEditor::addKeyword(bool asChild)
{
        const auto parentId = asChild ? selectedKeywordId() : -1;
        if (asChild && parentId <= 0)
                return;

        bool accepted = false;
        const auto name = QInputDialog::getText(
                this,
                asChild ? tr("Add Child Keyword") : tr("Add Root Keyword"),
                tr("Keyword name:"),
                QLineEdit::Normal,
                {},
                &accepted).trimmed();
        if (!accepted || name.isEmpty())
                return;

        const auto utf8 = name.toUtf8();
        const auto keywordId = m_model->addKeyword(
                std::string_view{utf8.constData(),
                                 static_cast<std::size_t>(utf8.size())},
                parentId);
        if (keywordId <= 0) {
                QMessageBox::warning(this, tr("Keywords"),
                                     tr("Could not add the keyword. A keyword with "
                                        "that name may already exist under this parent."));
                return;
        }
        selectKeyword(keywordId);
}

void NfKeywordHierarchyEditor::renameKeyword()
{
        const auto keywordId = selectedKeywordId();
        if (keywordId <= 0)
                return;

        bool accepted = false;
        const auto name = QInputDialog::getText(
                this,
                tr("Rename Keyword"),
                tr("Keyword name:"),
                QLineEdit::Normal,
                m_tree->currentIndex().data(
                        NfKeywordHierarchyModel::KeywordNameRole).toString(),
                &accepted).trimmed();
        if (!accepted || name.isEmpty())
                return;

        const auto utf8 = name.toUtf8();
        if (!m_model->renameKeyword(
                    keywordId,
                    std::string_view{utf8.constData(),
                                     static_cast<std::size_t>(utf8.size())})) {
                QMessageBox::warning(this, tr("Keywords"),
                                     tr("Could not rename the keyword. A keyword with "
                                        "that name may already exist under this parent."));
        }
}

void NfKeywordHierarchyEditor::removeKeyword()
{
        const auto keywordId = selectedKeywordId();
        if (keywordId <= 0)
                return;

        const auto answer = QMessageBox::warning(
                this,
                tr("Remove Keyword"),
                tr("Remove this keyword? Its assignments to photos will also be "
                   "removed. Remove child keywords first."),
                QMessageBox::Yes | QMessageBox::Cancel,
                QMessageBox::Cancel);
        if (answer != QMessageBox::Yes)
                return;

        if (!m_model->removeKeyword(keywordId)) {
                QMessageBox::warning(this, tr("Keywords"),
                                     tr("Could not remove the keyword. Remove its "
                                        "child keywords first."));
        }
}

void NfKeywordHierarchyEditor::importHierarchy()
{
        const auto file = QFileDialog::getOpenFileName(
                this, tr("Import Keyword Hierarchy"), {},
                tr("Tab-indented keyword lists (*.txt)"));
        if (file.isEmpty())
                return;

        if (!m_model->importHierarchy(
                    NfCore::NfFileUtils::pathFromUtf8(file.toStdString()),
                    NfCore::NfKeywordFormat::TabIndentedText)) {
                QMessageBox::warning(this, tr("Keywords"),
                                     tr("Could not import the keyword hierarchy."));
        }
}

void NfKeywordHierarchyEditor::exportHierarchy()
{
        auto file = QFileDialog::getSaveFileName(
                this, tr("Export Keyword Hierarchy"), {},
                tr("Tab-indented keyword lists (*.txt)"));
        if (file.isEmpty())
                return;
        if (QFileInfo{file}.suffix().isEmpty())
                file += QStringLiteral(".txt");

        if (!m_model->exportHierarchy(
                    NfCore::NfFileUtils::pathFromUtf8(file.toStdString()),
                    NfCore::NfKeywordFormat::TabIndentedText)) {
                QMessageBox::warning(this, tr("Keywords"),
                                     tr("Could not export the keyword hierarchy."));
        }
}

void NfKeywordHierarchyEditor::updateActions()
{
        const bool hasSelection = selectedKeywordId() > 0;
        m_addChildButton->setEnabled(hasSelection);
        m_renameButton->setEnabled(hasSelection);
        m_removeButton->setEnabled(hasSelection);
}

void NfKeywordHierarchyEditor::selectKeyword(int64_t keywordId)
{
        const auto index = m_model->indexForKeyword(keywordId);
        if (!index.isValid())
                return;
        m_tree->setCurrentIndex(index);
        m_tree->scrollTo(index);
}

} // namespace NfDesktop
