/**
 * File name: NfChoiceGroup.cpp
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

#include "NfChoiceGroup.h"

#include "NfClickableFrame.h"

#include <QButtonGroup>
#include <QLabel>
#include <QRadioButton>
#include <QStyle>
#include <QVBoxLayout>

namespace NfDesktop {

NfChoiceGroup::NfChoiceGroup(QWidget* parent)
        : QWidget(parent)
        , m_buttonGroup{new QButtonGroup(this)}
        , m_layout{new QVBoxLayout(this)}
{
        m_buttonGroup->setExclusive(true);
        m_layout->setContentsMargins(12, 10, 12, 10);
        m_layout->setSpacing(8);
}

int NfChoiceGroup::addChoice(const QString& title, const QString& description)
{
        const int index = static_cast<int>(m_buttons.size());
        auto* option = new NfClickableFrame(this);
        option->setObjectName(QStringLiteral("NfChoiceOption"));
        option->setCursor(Qt::PointingHandCursor);
        auto* optionLayout = new QVBoxLayout(option);
        optionLayout->setContentsMargins(8, 6, 8, 6);
        optionLayout->setSpacing(4);

        auto* radio = new QRadioButton(title, option);
        radio->setObjectName(QStringLiteral("NfChoiceOptionRadio"));
        m_buttonGroup->addButton(radio, index);
        m_buttons.append(radio);

        QObject::connect(option, &NfClickableFrame::clicked,
                         radio, [radio] {
                                 radio->setChecked(true);
                                 radio->setFocus(Qt::MouseFocusReason);
                         });
        QObject::connect(radio, &QRadioButton::toggled,
                         this, [this, index, option](bool checked) {
                                 option->setProperty("selected", checked);
                                 option->style()->unpolish(option);
                                 option->style()->polish(option);
                                 if (checked)
                                         emit currentIndexChanged(index);
                         });

        auto* detail = new QLabel(description, option);
        detail->setObjectName(QStringLiteral("NfChoiceOptionDescription"));
        detail->setWordWrap(true);
        detail->setContentsMargins(32, 0, 0, 0);
        detail->setAttribute(Qt::WA_TransparentForMouseEvents);
        optionLayout->addWidget(radio);
        optionLayout->addWidget(detail);
        m_layout->addWidget(option);

        return index;
}

int NfChoiceGroup::currentIndex() const
{
        return m_buttonGroup->checkedId();
}

bool NfChoiceGroup::setCurrentIndex(int index)
{
        if (index < 0 || index >= static_cast<int>(m_buttons.size()))
                return false;
        m_buttons.at(index)->setChecked(true);
        return true;
}

} // namespace NfDesktop
