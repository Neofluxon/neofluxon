/**
 * File name: NfKeywordChipsWidget.cpp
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

#include "NfKeywordChipsWidget.h"
#include "NfFlowContainer.h"
#include "NfDesktopStyleResources.h"
#include "core/metadata/NfPhotoMetadata.h"
#include "core/NfLogger.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QStringList>
#include <QToolButton>
#include <QVBoxLayout>

using namespace NfCore;

namespace NfDesktop {

NfKeywordChipsWidget::NfKeywordChipsWidget(QWidget* parent)
        : QWidget{parent}
{
        setObjectName(QStringLiteral("KeywordChipsWidget"));

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(8, 2, 2, 2);
        layout->setSpacing(4);

        m_flowContainer = new NfFlowContainer(this);
        m_flowContainer->setObjectName(QStringLiteral("KeywordChipFlow"));
        m_flowContainer->setSizePolicy(QSizePolicy::Preferred,
                                       QSizePolicy::Preferred);
        layout->addWidget(m_flowContainer);
}

void NfKeywordChipsWidget::setKeywords(const std::vector<NfKeywordPath>& keywords)
{
        m_flowContainer->clear();
        for (const auto& keyword : keywords)
                m_flowContainer->addItem(createChip(keyword));

        updateGeometry();
}

QWidget* NfKeywordChipsWidget::createChip(const NfKeywordPath& keyword)
{
        const auto path = QString::fromStdString(keyword.path);
        auto* chip = new QFrame(m_flowContainer);
        chip->setObjectName(QStringLiteral("KeywordChip"));
        chip->setSizePolicy(QSizePolicy::Preferred,
                            QSizePolicy::Preferred);
        chip->setToolTip(path);

        const auto segments = path.split(QStringLiteral(" > "));
        const auto leaf = segments.isEmpty() ? QString{} : segments.constLast();

        if (leaf.isEmpty())
                return nullptr;

        auto* chipContainer = new NfFlowContainer(chip);
        chipContainer->setSizePolicy(QSizePolicy::Expanding,
                                     QSizePolicy::Preferred);
        const auto separatorIcon = QIcon(NfDesktop::icon("breadcrumb-chevron.svg"))
                .pixmap(QSize{8, 12});
        for (qsizetype i = 0; i < segments.size() - 1; i++) {
                auto* breadcrumb = new QLabel(segments.at(i), chipContainer);
                breadcrumb->setWordWrap(false);
                breadcrumb->setSizePolicy(QSizePolicy::Preferred,
                                          QSizePolicy::Preferred);
                breadcrumb->setObjectName("KeywordChipBreadcrumb");
                chipContainer->addItem(breadcrumb);

                auto* separator = new QLabel(chipContainer);
                separator->setObjectName("KeywordChipSeparator");
                separator->setPixmap(separatorIcon);
                chipContainer->addItem(separator);
        }

        auto* label = new QLabel(leaf, chipContainer);
        label->setObjectName(QStringLiteral("KeywordChipLabel"));
        label->setWordWrap(false);
        label->setSizePolicy(QSizePolicy::Preferred,
                             QSizePolicy::Preferred);
        label->setMinimumWidth(0);
        chipContainer->addItem(label);

        auto* chipLayout = new QHBoxLayout(chip);
        /*chipLayout->setContentsMargins(8, 5, 6, 5);*/
        chipLayout->setContentsMargins(4, 4, 4, 4);
        chipLayout->setSpacing(5);

        auto* removeButton = new QToolButton(chip);
        removeButton->setFixedSize({12, 12});
        removeButton->setObjectName(QStringLiteral("KeywordChipRemoveButton"));
        removeButton->setIcon(QIcon(NfDesktop::icon("keyword-close.svg")));
        removeButton->setIconSize(QSize{12, 12});
        removeButton->setToolTip(tr("Remove keyword"));
        removeButton->setAutoRaise(true);
        removeButton->setCursor(Qt::PointingHandCursor);

        chipLayout->addWidget(chipContainer, 1, Qt::AlignVCenter);
        chipLayout->addWidget(removeButton, 0, Qt::AlignVCenter);

        QObject::connect(removeButton,
                         &QToolButton::clicked,
                         this, [this, id = keyword.id] {
                                 emit removeKeywordRequested(id);
                         });

        return chip;
}

bool NfKeywordChipsWidget::hasHeightForWidth() const
{
        return true;
}

int NfKeywordChipsWidget::heightForWidth(int width) const
{
        const auto margins = layout()->contentsMargins();
        const int contentWidth = std::max(0,
                                          width - margins.left()
                                          - margins.right());
        const auto* verticalLayout = qobject_cast<const QVBoxLayout*>(layout());
        const int flowHeight = m_flowContainer->heightForWidth(contentWidth);
        const int spacing = flowHeight > 0 && verticalLayout
                ? verticalLayout->spacing() : 0;
        return margins.top() + spacing + flowHeight + margins.bottom();
}

QSize NfKeywordChipsWidget::sizeHint() const
{
        constexpr int preferredWidth = 240;
        return {preferredWidth, heightForWidth(preferredWidth)};
}

} // namespace NfDesktop
