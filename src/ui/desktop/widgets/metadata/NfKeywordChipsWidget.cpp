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

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QStringList>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

namespace NfDesktop {

namespace {

class NfKeywordFlowLayout final : public QLayout {
public:
        explicit NfKeywordFlowLayout(QWidget* parent)
                : QLayout{parent}
        {
                setSpacing(5);
        }

        ~NfKeywordFlowLayout() override
        {
                while (auto* item = takeAt(0))
                        delete item;
        }

        void addItem(QLayoutItem* item) override
        {
                m_items.push_back(item);
        }

        int count() const override
        {
                return static_cast<int>(m_items.size());
        }

        QLayoutItem* itemAt(int index) const override
        {
                return index >= 0 && index < count()
                        ? m_items[static_cast<std::size_t>(index)] : nullptr;
        }

        QLayoutItem* takeAt(int index) override
        {
                if (index < 0 || index >= count())
                        return nullptr;
                return m_items.takeAt(index);
        }

        Qt::Orientations expandingDirections() const override
        {
                return {};
        }

        bool hasHeightForWidth() const override
        {
                return true;
        }

        int heightForWidth(int width) const override
        {
                return doLayout(QRect{0, 0, width, 0}, true);
        }

        QSize sizeHint() const override
        {
                return minimumSize();
        }

        QSize minimumSize() const override
        {
                QSize size;
                for (const auto* item : m_items)
                        size = size.expandedTo(item->minimumSize());

                const auto margins = contentsMargins();
                return size + QSize{margins.left() + margins.right(),
                                    margins.top() + margins.bottom()};
        }

        void setGeometry(const QRect& rect) override
        {
                QLayout::setGeometry(rect);
                doLayout(rect, false);
        }

private:
        int doLayout(const QRect& rect, bool testOnly) const
        {
                const auto margins = contentsMargins();
                const auto area = rect.adjusted(margins.left(),
                                                margins.top(),
                                                -margins.right(),
                                                -margins.bottom());
                const int right = area.x() + area.width();
                int x = area.x();
                int y = area.y();
                int lineHeight = 0;

                for (auto* item : m_items) {
                        const auto hint = item->sizeHint();
                        const int width = std::min(hint.width(), area.width());
                        if (lineHeight > 0 && x + width > right) {
                                x = area.x();
                                y += lineHeight + verticalSpacing();
                                lineHeight = 0;
                        }

                        const int height = item->hasHeightForWidth()
                                ? item->heightForWidth(width) : hint.height();
                        if (!testOnly)
                                item->setGeometry(QRect{x, y, width, height});
                        x += width + horizontalSpacing();
                        lineHeight = std::max(lineHeight, height);
                }

                return y + lineHeight - rect.y() + margins.bottom();
        }

        int horizontalSpacing() const
        {
                return spacing();
        }

        int verticalSpacing() const
        {
                return spacing();
        }

        QList<QLayoutItem*> m_items;
};

} // namespace

NfKeywordChipsWidget::NfKeywordChipsWidget(QWidget* parent)
        : QWidget{parent}
{
        setObjectName(QStringLiteral("KeywordChipsWidget"));

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(2, 2, 2, 2);
        layout->setSpacing(4);

        auto* headerLayout = new QHBoxLayout;
        headerLayout->setContentsMargins(0, 0, 0, 0);
        headerLayout->addStretch();
        m_addButton = new QToolButton(this);
        m_addButton->setObjectName(QStringLiteral("KeywordChipAddButton"));
        m_addButton->setText(QStringLiteral("+"));
        m_addButton->setToolTip(tr("Add keyword"));
        headerLayout->addWidget(m_addButton);
        layout->addLayout(headerLayout);

        m_flowContainer = new QWidget(this);
        m_flowContainer->setObjectName(QStringLiteral("KeywordChipFlow"));
        m_flowLayout = new NfKeywordFlowLayout(m_flowContainer);
        m_flowLayout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(m_flowContainer);

        connect(m_addButton, &QToolButton::clicked,
                this, &NfKeywordChipsWidget::addKeywordRequested);
}

void NfKeywordChipsWidget::setKeywords(const QVector<NfKeywordChip>& keywords)
{
        while (auto* item = m_flowLayout->takeAt(0)) {
                if (auto* widget = item->widget())
                        delete widget;
                delete item;
        }

        for (const auto& keyword : keywords) {
                auto* chip = new QFrame(m_flowContainer);
                chip->setObjectName(QStringLiteral("KeywordChip"));
                chip->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
                chip->setMaximumWidth(280);

                auto* chipLayout = new QHBoxLayout(chip);
                chipLayout->setContentsMargins(8, 5, 6, 5);
                chipLayout->setSpacing(5);

                const auto segments = keyword.path.split(QStringLiteral(" > "));
                const auto leaf = segments.isEmpty()
                        ? QString{} : segments.constLast();
                QString breadcrumbMarkup;
                for (qsizetype i = 0; i + 1 < segments.size(); ++i) {
                        if (i > 0)
                                breadcrumbMarkup += QStringLiteral(
                                        " <span style=\"color:#69757e\">&gt;</span> ");
                        breadcrumbMarkup += QStringLiteral(
                                "<span style=\"color:#89949c\">%1</span>")
                                .arg(segments.at(i).toHtmlEscaped());
                }

                auto* textLayout = new QVBoxLayout;
                textLayout->setContentsMargins(0, 0, 0, 0);
                textLayout->setSpacing(2);
                auto* breadcrumb = new QLabel(chip);
                breadcrumb->setObjectName(
                        QStringLiteral("KeywordChipBreadcrumb"));
                breadcrumb->setTextFormat(Qt::RichText);
                breadcrumb->setText(breadcrumbMarkup);
                breadcrumb->setWordWrap(true);
                breadcrumb->setSizePolicy(QSizePolicy::Preferred,
                                          QSizePolicy::Preferred);
                breadcrumb->setMinimumWidth(0);
                breadcrumb->setVisible(!breadcrumbMarkup.isEmpty());
                textLayout->addWidget(breadcrumb);

                auto* label = new QLabel(leaf, chip);
                label->setObjectName(QStringLiteral("KeywordChipLabel"));
                label->setWordWrap(false);
                label->setSizePolicy(QSizePolicy::Preferred,
                                     QSizePolicy::Preferred);
                label->setMinimumWidth(0);
                textLayout->addWidget(label);
                chip->setToolTip(keyword.path);
                chipLayout->addLayout(textLayout, 1);

                auto* removeButton = new QToolButton(chip);
                removeButton->setObjectName(
                        QStringLiteral("KeywordChipRemoveButton"));
                removeButton->setText(QStringLiteral("x"));
                removeButton->setToolTip(tr("Remove keyword"));
                removeButton->setAutoRaise(true);
                chipLayout->addWidget(removeButton, 0, Qt::AlignTop);
                connect(removeButton, &QToolButton::clicked,
                        this, [this, id = keyword.id] {
                                emit removeKeywordRequested(id);
                        });

                m_flowLayout->addWidget(chip);
        }

        updateGeometry();
}

bool NfKeywordChipsWidget::hasHeightForWidth() const
{
        return true;
}

int NfKeywordChipsWidget::heightForWidth(int width) const
{
        const auto margins = layout()->contentsMargins();
        const int contentWidth = std::max(
                0, width - margins.left() - margins.right());
        const auto* verticalLayout = qobject_cast<const QVBoxLayout*>(layout());
        const int headerHeight = m_addButton->sizeHint().height();
        const int flowHeight = m_flowLayout->heightForWidth(contentWidth);
        const int spacing = flowHeight > 0 && verticalLayout
                ? verticalLayout->spacing() : 0;
        return margins.top() + headerHeight + spacing + flowHeight
                + margins.bottom();
}

QSize NfKeywordChipsWidget::sizeHint() const
{
        constexpr int preferredWidth = 240;
        return {preferredWidth, heightForWidth(preferredWidth)};
}

} // namespace NfDesktop
