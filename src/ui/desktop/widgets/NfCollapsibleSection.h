/**
 * File name: NfCollapsibleSection.h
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

#ifndef NF_COLLAPSIBLE_SECTION_H
#define NF_COLLAPSIBLE_SECTION_H

#include <QWidget>
#include <QString>

class QToolButton;
class QLabel;
class QFrame;
class QVBoxLayout;
class QHBoxLayout;
class QLayout;

namespace NfDesktop {

class NfCollapsibleSection : public QWidget {
        Q_OBJECT

public:
        explicit NfCollapsibleSection(const QString& title,
                                      bool collapsible = true,
                                      QWidget* parent = nullptr);
        void setContent(QWidget* widget);
        void setHeaderActions(QWidget* widget);
        bool isExpanded() const;
        void setExpanded(bool expanded);

public slots:
        void toggle(bool collapsed);

signals:
        void expandedChanged(bool expanded);

private:
        QToolButton* m_toggleButton{nullptr};
        QLabel* m_titleLabel{nullptr};
        QFrame* m_contentFrame;
        QVBoxLayout* m_mainLayout;
        QHBoxLayout* m_headerLayout;
        bool m_collapsible;
};

} // namespace NfDesktop

#endif // NF_COLLAPSIBLE_SECTION_H
