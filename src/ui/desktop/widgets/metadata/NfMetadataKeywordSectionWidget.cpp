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
#include "NfKeywordPicker.h"
#include "NfKeywordChipsWidget.h"
#include "NfKeywordHierarchyAdapter.h"
#include "core/metadata/NfPhotoMetadata.h"
#include "NfDesktopStyleResources.h"
#include "core/NfLogger.h"


#include <QLabel>
#include <QIcon>
#include <QVBoxLayout>
#include <QTableView>
#include <QHeaderView>
#include <QToolButton>
#include <QDesktopServices>
#include <QFileInfo>
#include <QUrl>
#include <QDebug>
#include <QTimer>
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
{
        setObjectName("MetadataKeywordSectionWidget");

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
}

void NfMetadataKeywordSectionWidget::closeKeywordInput()
{
        m_keywordInput->clear();
        m_keywordInput->hide();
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
        m_keywordInput->setPlaceholderText(tr("Type keyword or path..."));
        m_keywordInput->hide();
        m_keywordInput->installEventFilter(this);
        headerLayout->addWidget(m_keywordInput, 1);
        headerLayout->addStretch();
        layout->addLayout(headerLayout);

        m_errorLabel = new QLabel(this);
        m_errorLabel->setObjectName(QStringLiteral("KeywordChipError"));
        m_errorLabel->setWordWrap(true);
        m_errorLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        m_errorLabel->hide();
        layout->addWidget(m_errorLabel);

        QObject::connect(m_keywordInput,
                         &QLineEdit::returnPressed,
                         this,
                         &NfMetadataKeywordSectionWidget::onAddKeyword);
        QObject::connect(m_keywordInput,
                         &QLineEdit::textChanged,
                         this,
                         [this] {
                                 m_errorLabel->setText("");
                                 m_errorLabel->hide();
                         });

        m_keywordChipsWidget = new NfKeywordChipsWidget(this);
        layout->addWidget(m_keywordChipsWidget);
}

void NfMetadataKeywordSectionWidget::updateKeywordChips()
{
        NF_LOG_DEBUG("called");

        if (!m_model)
                return;

        const auto& index = m_model->indexByProperty(tr("Keywords"), 1);
        if (!index.isValid())
                return;

        auto chipData = index.data(NfPhotoMetadataModel::KeywordChipsRole);
        if (!chipData.isValid())
                return;

        auto keywords = chipData.value<std::vector<NfKeywordPath>>();
        m_keywordChipsWidget->setKeywords(std::move(keywords));
}

void NfMetadataKeywordSectionWidget::showKeywordPicker(const QModelIndex& index)
{
        /*if (!m_model)
                return;

        if (m_keywordPicker)
                m_keywordPicker->close();

        m_keywordPicker = new NfKeywordPicker(m_keywordAdapter,
                                              m_model->photoId(),
                                              this);
        m_keywordPicker->setAttribute(Qt::WA_DeleteOnClose);

        auto* const picker = m_keywordPicker;
        QObject::connect(m_keywordPicker,
                         &QObject::destroyed,
                         this, [this, picker] {
                                 if (m_keywordPicker == picker)
                                         m_keywordPicker = nullptr;
                         });
        auto anchorRect = m_tableView->visualRect(index);
        anchorRect.moveTopLeft(m_tableView->viewport()
        ->mapToGlobal(anchorRect.topLeft()));
        m_keywordPicker->showBelow(anchorRect, m_tableView->screen());*/
}

void NfMetadataKeywordSectionWidget::onAddKeyword()
{
        if (!m_model)
                return;

        if (auto result = m_model->addKeyword(m_keywordInput->text()); !result) {
                m_errorLabel->setText(result.error());
                m_errorLabel->show();
        }
}

} // namespace NfDesktop
