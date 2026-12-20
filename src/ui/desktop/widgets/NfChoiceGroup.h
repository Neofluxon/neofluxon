/**
 * File name: NfChoiceGroup.h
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

#ifndef NF_CHOICE_GROUP_H
#define NF_CHOICE_GROUP_H

#include <QList>
#include <QWidget>

class QButtonGroup;
class QRadioButton;
class QString;
class QVBoxLayout;

namespace NfDesktop {

class NfChoiceGroup : public QWidget
{
        Q_OBJECT

public:
        explicit NfChoiceGroup(QWidget* parent = nullptr);

        int addChoice(const QString& title, const QString& description);
        int currentIndex() const;
        bool setCurrentIndex(int index);

signals:
        void currentIndexChanged(int index);

private:
        QButtonGroup* m_buttonGroup;
        QList<QRadioButton*> m_buttons;
        QVBoxLayout* m_layout;
};

} // namespace NfDesktop

#endif // NF_CHOICE_GROUP_H
