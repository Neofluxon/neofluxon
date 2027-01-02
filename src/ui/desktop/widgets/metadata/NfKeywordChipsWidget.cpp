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

#include <unordered_map>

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
        m_flowContainer->setSizePolicy(QSizePolicy::Expanding,
                                       QSizePolicy::Preferred);
        layout->addWidget(m_flowContainer);
}

void NfKeywordChipsWidget::setKeywords(const std::vector<NfKeywordPath>& keywords)
{
        m_flowContainer->clear();
        std::unordered_map<QString, int> leafCounts;
        for (const auto& keyword : keywords) {
                const auto segments = QString::fromStdString(keyword.path)
                        .split(QStringLiteral(" > "));
                if (!segments.isEmpty())
                        ++leafCounts[segments.constLast()];
        }

        for (const auto& keyword : keywords) {
                const auto segments = QString::fromStdString(keyword.path)
                        .split(QStringLiteral(" > "));
                const auto leaf = segments.isEmpty()
                        ? QString{}
                        : segments.constLast();
                const auto parent = !segments.isEmpty()
                        && leafCounts.at(leaf) > 1
                        && segments.size() > 1
                        ? segments.at(segments.size() - 2)
                        : QString{};
                m_flowContainer->addItem(createChip(keyword, leaf, parent));
        }

        updateGeometry();
}

QWidget* NfKeywordChipsWidget::createChip(const NfKeywordPath& keyword,
                                          const QString& leaf,
                                          const QString& parent)
{
        const auto path = QString::fromStdString(keyword.path);
        auto* chip = new QFrame(m_flowContainer);
        chip->setObjectName(QStringLiteral("KeywordChip"));
        chip->setToolTip(path);

        if (leaf.isEmpty())
                return nullptr;

        const auto labelText = parent.isEmpty()
                ? leaf
                : parent + QStringLiteral(" > ") + leaf;
        auto* label = new QLabel(labelText, chip);
        label->setObjectName(QStringLiteral("KeywordChipLabel"));
        label->setWordWrap(false);
        label->setMinimumWidth(0);

        auto* chipLayout = new QHBoxLayout(chip);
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

        chipLayout->addWidget(label, 1, Qt::AlignVCenter);
        chipLayout->addWidget(removeButton, 0, Qt::AlignVCenter);

        QObject::connect(removeButton,
                         &QToolButton::clicked,
                         this, [this, id = keyword.id] {
                                 emit removeKeywordRequested(id);
                         });

        return chip;
}

} // namespace NfDesktop
