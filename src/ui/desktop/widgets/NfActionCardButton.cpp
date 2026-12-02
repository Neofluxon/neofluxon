/**
 * File name: NfActionCardButton.h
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

#include "NfActionCardButton.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QString>
#include <QFont>

namespace NfDesktop {

NfActionCardButton::NfActionCardButton(const QIcon& icon,
                                       const QString& title,
                                       const QString& subtitle,
                                       QWidget* parent)
        : QPushButton(parent)
{
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setMinimumHeight(68);
        setObjectName(QStringLiteral("ActionCardButton"));

        auto* iconLabel = new QLabel(this);
        iconLabel->setPixmap(icon.pixmap(32, 32));
        iconLabel->setFixedSize(36, 36);
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setObjectName(QStringLiteral("CardIcon"));

        auto *titleLabel = new QLabel(title, this);
        auto titleFont = titleLabel->font();
        titleFont.setBold(true);
        titleFont.setPointSizeF(titleFont.pointSizeF() * 1.05);
        titleLabel->setFont(titleFont);
        titleLabel->setObjectName(QStringLiteral("CardTitle"));

        auto *subtitleLabel = new QLabel(subtitle, this);
        auto subFont = subtitleLabel->font();
        subFont.setPointSizeF(subFont.pointSizeF() * 0.9);
        subtitleLabel->setFont(subFont);
        subtitleLabel->setObjectName(QStringLiteral("CardSubtitle"));

        auto* chevronLabel = new QLabel(QStringLiteral("›"), this);
        chevronLabel->setObjectName(QStringLiteral("CardChevron"));
        chevronLabel->setAlignment(Qt::AlignVCenter | Qt::AlignRight);

        for (auto* w : {static_cast<QWidget*>(iconLabel),
                        static_cast<QWidget*>(titleLabel),
                        static_cast<QWidget*>(subtitleLabel),
                        static_cast<QWidget*>(chevronLabel)}) {
                w->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        }

        auto* textLayout = new QVBoxLayout;
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(2);
        textLayout->addWidget(titleLabel);
        textLayout->addWidget(subtitleLabel);

        auto* mainLayout = new QHBoxLayout(this);
        mainLayout->setContentsMargins(16, 12, 16, 12);
        mainLayout->setSpacing(14);
        mainLayout->addWidget(iconLabel);
        mainLayout->addLayout(textLayout, 1);
        mainLayout->addWidget(chevronLabel);
}

} // namespace NfDesktop
