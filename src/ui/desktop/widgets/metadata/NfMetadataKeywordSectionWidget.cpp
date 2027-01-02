/**
 * File name: NfMetadataKeywordSectionWidget.cpp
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

#include "NfMetadataKeywordSectionWidget.h"
#include "NfDesktopFileManagerUtils.h"
#include "NfMetadataItemDelegate.h"
#include "NfPhotoMetadataModel.h"
#include "NfMetadataFilterProxy.h"
#include "NfKeywordChipsWidget.h"
#include "NfKeywordHierarchyAdapter.h"
#include "NfKeywordHierarchyModel.h"
#include "core/metadata/NfPhotoMetadata.h"
#include "NfDesktopStyleResources.h"
#include "core/NfLogger.h"


#include <QLabel>
#include <QIcon>
#include <QListWidget>
#include <QListWidgetItem>
#include <QScrollBar>
#include <QVBoxLayout>
#include <QTableView>
#include <QHeaderView>
#include <QToolButton>
#include <QDesktopServices>
#include <QFileInfo>
#include <QUrl>
#include <QDebug>
#include <QStringList>
#include <QLineEdit>
#include <QKeyEvent>

#include <algorithm>
#include <vector>
#include <expected>

using namespace NfCore;

namespace NfDesktop {

NfMetadataKeywordSectionWidget::NfMetadataKeywordSectionWidget(NfPhotoMetadataModel* model,
                                                               NfUi::NfKeywordHierarchyAdapter* keywordAdapter,
                                                               QWidget* parent)
        : QWidget(parent)
        , m_keywordAdapter{keywordAdapter}
{
        setObjectName("MetadataKeywordSectionWidget");

        m_keywordHierarchyModel = new NfKeywordHierarchyModel(m_keywordAdapter, this);
        QObject::connect(m_keywordAdapter,
                         &NfUi::NfKeywordHierarchyAdapter::hierarchyChanged,
                         this,
                         [this] {
                                 if (!m_keywordHierarchyModel->reload())
                                         NF_LOG_ERROR("could not reload the keyword hierarchy");
                                 refreshKeywordMatches();
                         });

        setupUi();
        setModel(model);
}

void NfMetadataKeywordSectionWidget::setModel(NfPhotoMetadataModel* model)
{
        m_model = model;
        if (!m_model)
                return;

        QObject::connect(m_model,
                         &NfPhotoMetadataModel::modelReset,
                         this,
                         &NfMetadataKeywordSectionWidget::updateKeywordChips);
        QObject::connect(m_model,
                         &NfPhotoMetadataModel::keywordUpdateFailed,
                         this,
                         [this](const QString& errorMessage) {
                                 m_errorLabel->setText(errorMessage);
                                 m_errorLabel->show();
                         });
        QObject::connect(m_keywordHierarchyModel,
                         &NfKeywordHierarchyModel::modelReset,
                         this,
                         &NfMetadataKeywordSectionWidget::refreshKeywordMatches);
        QObject::connect(m_keywordChipsWidget,
                         &NfKeywordChipsWidget::removeKeywordRequested,
                         m_model,
                         &NfPhotoMetadataModel::removeKeyword);

        updateKeywordChips();
}

void NfMetadataKeywordSectionWidget::showKeywordInput()
{
        if (m_keywordInput->isVisible()) {
                closeKeywordInput();
                return;
        }

        m_keywordInput->clear();
        m_keywordInput->show();
        m_keywordInput->setFocus(Qt::ShortcutFocusReason);
        m_addButton->hide();
        refreshKeywordMatches();
}

void NfMetadataKeywordSectionWidget::closeKeywordInput()
{
        m_keywordInput->clear();
        m_keywordInput->hide();
        m_keywordMatches->hide();
        m_addButton->show();
        m_errorLabel->setText("");
        m_errorLabel->hide();
}

bool NfMetadataKeywordSectionWidget::eventFilter(QObject* watched, QEvent* event)
{
        if (watched != m_keywordInput)
                return QWidget::eventFilter(watched, event);

        if (event->type() == QEvent::KeyPress) {
                auto* keyEvent = static_cast<QKeyEvent*>(event);
                if (keyEvent->key() == Qt::Key_Escape) {
                        closeKeywordInput();
                        return true;
                }
        } else if (event->type() == QEvent::FocusOut) {
                closeKeywordInput();
        }

        return QWidget::eventFilter(watched, event);
}

void NfMetadataKeywordSectionWidget::setupUi()
{
        auto* layout = new QVBoxLayout(this);

        auto* headerLayout = new QHBoxLayout;
        headerLayout->setContentsMargins(8, 0, 0, 0);

        m_addButton = new QToolButton(this);
        m_addButton->setObjectName(QStringLiteral("KeywordChipAddButton"));
        m_addButton->setIcon(QIcon(NfDesktop::icon("plus.svg")));
        m_addButton->setIconSize(QSize{12, 12});
        m_addButton->setToolTip(tr("Add keyword"));
        m_addButton->setCursor(Qt::PointingHandCursor);
        headerLayout->addWidget(m_addButton);
        QObject::connect(m_addButton,
                         &QToolButton::clicked,
                         this,
                         &NfMetadataKeywordSectionWidget::showKeywordInput);
        m_keywordInput = new QLineEdit(this);
        m_keywordInput->setObjectName(QStringLiteral("KeywordChipInput"));
        m_keywordInput->setPlaceholderText(tr("Search keywords..."));
        m_keywordInput->hide();
        m_keywordInput->installEventFilter(this);
        headerLayout->addWidget(m_keywordInput, 1);
        headerLayout->addStretch();
        layout->addLayout(headerLayout);

        m_keywordMatches = new QListWidget(this);
        m_keywordMatches->setObjectName(QStringLiteral("KeywordSuggestions"));
        m_keywordMatches->setSelectionMode(QAbstractItemView::SingleSelection);
        m_keywordMatches->setFocusPolicy(Qt::NoFocus);
        m_keywordMatches->verticalScrollBar()->setFocusPolicy(Qt::NoFocus);
        m_keywordMatches->horizontalScrollBar()->setFocusPolicy(Qt::NoFocus);
        m_keywordMatches->setMaximumHeight(160);
        m_keywordMatches->hide();
        layout->addWidget(m_keywordMatches);
        QObject::connect(m_keywordMatches,
                         &QListWidget::itemClicked,
                         this,
                         &NfMetadataKeywordSectionWidget::onKeywordSuggestionClicked);

        m_errorLabel = new QLabel(this);
        m_errorLabel->setObjectName(QStringLiteral("KeywordChipError"));
        m_errorLabel->setWordWrap(true);
        m_errorLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        m_errorLabel->hide();
        layout->addWidget(m_errorLabel);

        QObject::connect(m_keywordInput,
                         &QLineEdit::textChanged,
                         this,
                         [this] {
                                 m_errorLabel->setText("");
                                 m_errorLabel->hide();
                                 refreshKeywordMatches();
                         });

        m_keywordChipsWidget = new NfKeywordChipsWidget(this);
        layout->addWidget(m_keywordChipsWidget);
}

void NfMetadataKeywordSectionWidget::updateKeywordChips()
{
        NF_LOG_DEBUG("called");

        if (!m_model)
                return;

        m_keywordHierarchyModel->setPhotoId(m_model->photoId());

        const auto& index = m_model->indexByProperty(tr("Keywords"), 1);
        if (!index.isValid())
                return;

        auto chipData = index.data(NfPhotoMetadataModel::KeywordChipsRole);
        if (!chipData.isValid())
                return;

        auto keywords = chipData.value<std::vector<NfKeywordPath>>();
        m_keywordChipsWidget->setKeywords(std::move(keywords));
}

void NfMetadataKeywordSectionWidget::refreshKeywordMatches()
{
        m_keywordMatches->clear();
        const auto query = m_keywordInput->text().trimmed();
        if (query.isEmpty() || !m_keywordHierarchyModel) {
                m_keywordMatches->hide();
                return;
        }

        const auto matches = m_keywordHierarchyModel->searchMatches(query);
        for (const auto& index : matches) {
                auto* item = new QListWidgetItem(m_keywordHierarchyModel->keywordPath(index),
                                                 m_keywordMatches);
                item->setData(Qt::UserRole,
                              QVariant::fromValue<qlonglong>(
                                      m_keywordHierarchyModel->keywordId(index)));
                if (index.data(NfKeywordHierarchyModel::KeywordAssignedRole).toBool()) {
                        item->setText(tr("%1 (already assigned)").arg(item->text()));
                        item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
                }
        }

        m_keywordMatches->setVisible(!matches.isEmpty());
}

void NfMetadataKeywordSectionWidget::onKeywordSuggestionClicked(QListWidgetItem* item)
{
        if (!m_keywordHierarchyModel || !item)
                return;

        const auto keywordId = item->data(Qt::UserRole).toLongLong();
        if (!m_keywordHierarchyModel->assignKeyword(keywordId, true)) {
                m_errorLabel->setText(tr("Could not assign the keyword."));
                m_errorLabel->show();
                return;
        }

        m_keywordInput->clear();
        m_keywordInput->setFocus(Qt::ShortcutFocusReason);
}

} // namespace NfDesktop
