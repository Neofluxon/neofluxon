/**
 * File name: NfKeywordChipsDelegate.cpp
 * Project: Neofluxon
 */

#include "NfKeywordChipsDelegate.h"

#include "NfDesktopStyleResources.h"
#include "NfPhotoMetadataModel.h"

#include <QMouseEvent>
#include <QPainter>

#include <algorithm>

namespace NfDesktop {

namespace {

struct ChipGeometry {
        NfKeywordChip chip;
        QRect frame;
        QRect removeButton;
        QRect textArea;
        QRect leafArea;
        QStringList ancestors;
        QString leaf;
        QVector<QRect> ancestorAreas;
        QVector<QRect> separatorAreas;
};

struct CellGeometry {
        QRect addButton;
        QVector<ChipGeometry> chips;
        int height{};
};

constexpr int chipMaxWidth = 280;
constexpr int flowGap = 5;
constexpr int addButtonWidth = 22;
constexpr int addButtonHeight = 20;
constexpr int removeButtonWidth = 20;
constexpr int removeButtonHeight = 32;

CellGeometry layoutKeywords(const QRect& cell, const QVariantList& chipValues,
                            const QFont& baseFont)
{
        CellGeometry result;
        const int right = cell.x() + cell.width() - 2;
        const int left = cell.x() + 8;
        result.addButton = QRect{right - addButtonWidth,
                                 cell.y() + 2,
                                 addButtonWidth,
                                 addButtonHeight};

        QFont breadcrumbFont{baseFont};
        breadcrumbFont.setPixelSize(9);
        QFont leafFont{baseFont};
        leafFont.setPixelSize(12);
        const QFontMetrics breadcrumbMetrics{breadcrumbFont};
        const QFontMetrics leafMetrics{leafFont};

        const int flowTop = cell.y() + 2 + addButtonHeight + 4;
        int x = left;
        int y = flowTop;
        int rowHeight = 0;
        const int availableWidth = std::max(0, right - left);

        for (const auto& chipValue : chipValues) {
                const auto chip = chipValue.value<NfKeywordChip>();
                const auto segments = chip.path.split(QStringLiteral(" > "));
                if (segments.isEmpty() || availableWidth <= 0)
                        continue;

                const auto leaf = segments.constLast();
                const int ancestorCount = segments.size() - 1;
                int ancestorsWidth = 0;
                for (int i = 0; i < ancestorCount; ++i) {
                        if (i > 0)
                                ancestorsWidth += 11;
                        ancestorsWidth += breadcrumbMetrics.horizontalAdvance(
                                segments.at(i));
                }
                const int textWidth = std::max(
                        ancestorsWidth,
                        leafMetrics.horizontalAdvance(leaf));
                const int naturalWidth = textWidth + 8 + 5
                        + removeButtonWidth + 6 + 2;
                const int width = std::min(
                        {chipMaxWidth, availableWidth, naturalWidth});
                const int textAreaWidth = std::max(0, width - 41);
                const int breadcrumbHeight = ancestorCount > 0
                        ? breadcrumbMetrics.height() : 0;
                const int textHeight = breadcrumbHeight > 0
                        ? breadcrumbHeight + 2 + leafMetrics.height()
                        : leafMetrics.height();
                const int height = std::max(removeButtonHeight, textHeight) + 12;

                if (rowHeight > 0 && x + width > right) {
                        x = left;
                        y += rowHeight + flowGap;
                        rowHeight = 0;
                }

                ChipGeometry geometry{
                        .chip = chip,
                        .frame = QRect{x, y, width, height},
                        .removeButton = QRect{
                                x + width - 1 - 6 - removeButtonWidth,
                                y + 6,
                                removeButtonWidth,
                                removeButtonHeight},
                        .textArea = QRect{x + 9, y + 6, textAreaWidth, height - 12},
                        .ancestors = segments.mid(0, ancestorCount),
                        .leaf = leaf};

                int textX = geometry.textArea.x();
                const int breadcrumbY = geometry.textArea.y();
                for (int i = 0; i < ancestorCount; ++i) {
                        const int remaining = std::max(
                                0, geometry.textArea.right() + 1 - textX);
                        const auto segment = breadcrumbMetrics.elidedText(
                                segments.at(i), Qt::ElideRight, remaining);
                        const int segmentWidth = breadcrumbMetrics.horizontalAdvance(
                                segment);
                        geometry.ancestorAreas.push_back(QRect{
                                textX, breadcrumbY, segmentWidth,
                                breadcrumbMetrics.height()});
                        textX += segmentWidth;
                        if (i + 1 < ancestorCount) {
                                textX += 3;
                                geometry.separatorAreas.push_back(QRect{
                                        textX, breadcrumbY, 8,
                                        breadcrumbMetrics.height()});
                                textX += 11;
                        }
                }

                const int leafY = breadcrumbHeight > 0
                        ? breadcrumbY + breadcrumbHeight + 2
                        : breadcrumbY;
                const int leafAvailable = std::max(
                        0, geometry.textArea.right() + 1
                                - geometry.textArea.x());
                const auto elidedLeaf = leafMetrics.elidedText(
                        leaf, Qt::ElideRight, leafAvailable);
                geometry.leafArea = QRect{
                        geometry.textArea.x(), leafY,
                        leafMetrics.horizontalAdvance(elidedLeaf),
                        leafMetrics.height()};

                result.chips.push_back(std::move(geometry));
                x += width + flowGap;
                rowHeight = std::max(rowHeight, height);
        }

        result.height = chipValues.isEmpty()
                ? 28
                : y + rowHeight - cell.y() + 6;
        return result;
}

QVariantList keywordChipValues(const QModelIndex& index)
{
        return index.data(NfPhotoMetadataModel::KeywordChipsRole).toList();
}

bool isKeywordValue(const QModelIndex& index)
{
        return index.column() == 1
                && index.data(NfPhotoMetadataModel::IsKeywordRowRole).toBool();
}

} // namespace

NfKeywordChipsDelegate::NfKeywordChipsDelegate(QObject* parent)
        : QStyledItemDelegate{parent}
{
}

bool NfKeywordChipsDelegate::editorEvent(
        QEvent* event,
        QAbstractItemModel* model,
        const QStyleOptionViewItem& option,
        const QModelIndex& index)
{
        Q_UNUSED(model);
        if (!isKeywordValue(index)
            || event->type() != QEvent::MouseButtonRelease)
                return QStyledItemDelegate::editorEvent(
                        event, model, option, index);

        const auto* mouseEvent = static_cast<QMouseEvent*>(event);
        if (mouseEvent->button() != Qt::LeftButton)
                return false;

        const auto geometry = layoutKeywords(
                option.rect, keywordChipValues(index), option.font);
        const auto position = mouseEvent->position().toPoint();
        if (geometry.addButton.contains(position)) {
                emit addKeywordRequested(index);
                return true;
        }
        for (const auto& chip : geometry.chips) {
                if (chip.removeButton.contains(position)) {
                        emit removeKeywordRequested(chip.chip.id);
                        return true;
                }
        }
        return false;
}

void NfKeywordChipsDelegate::paint(
        QPainter* painter,
        const QStyleOptionViewItem& option,
        const QModelIndex& index) const
{
        QStyledItemDelegate::paint(painter, option, index);
        if (!isKeywordValue(index))
                return;

        const auto geometry = layoutKeywords(
                option.rect, keywordChipValues(index), option.font);
        painter->save();
        painter->setClipRect(option.rect);
        painter->setRenderHint(QPainter::Antialiasing);

        painter->setPen(QPen{QColor{QStringLiteral("#38bdf8")}, 1});
        painter->setBrush(QColor{QStringLiteral("#287ea0")});
        painter->drawRoundedRect(geometry.addButton, 4, 4);
        painter->setPen(QColor{QStringLiteral("#ffffff")});
        painter->setFont(option.font);
        painter->drawText(geometry.addButton, Qt::AlignCenter, QStringLiteral("+"));

        QFont breadcrumbFont{option.font};
        breadcrumbFont.setPixelSize(9);
        QFont leafFont{option.font};
        leafFont.setPixelSize(12);
        painter->setPen(QColor{QStringLiteral("#404452")});
        painter->setBrush(QColor{QStringLiteral("#20222e")});
        for (const auto& chip : geometry.chips) {
                painter->drawRoundedRect(chip.frame, 3, 3);

                painter->setFont(breadcrumbFont);
                painter->setPen(QColor{QStringLiteral("#8e95a8")});
                const auto chevron = QIcon{NfDesktop::icon(
                        "breadcrumb-chevron.svg")};
                for (int i = 0; i < chip.ancestorAreas.size(); ++i) {
                        painter->drawText(chip.ancestorAreas.at(i),
                                          Qt::AlignLeft | Qt::AlignVCenter,
                                          chip.ancestors.at(i));
                        if (i < chip.separatorAreas.size())
                                chevron.paint(painter,
                                              chip.separatorAreas.at(i));
                }

                painter->setFont(leafFont);
                painter->setPen(QColor{QStringLiteral("#aeb5c0")});
                painter->drawText(chip.leafArea,
                                  Qt::AlignLeft | Qt::AlignVCenter,
                                  chip.leaf);

                const auto closeIcon = QIcon{
                        NfDesktop::icon("keyword-close.svg")};
                closeIcon.paint(
                        painter,
                        QRect{chip.removeButton.center().x() - 6,
                              chip.removeButton.y() + 3,
                              12,
                              12});
        }
        painter->restore();
}

QSize NfKeywordChipsDelegate::sizeHint(
        const QStyleOptionViewItem& option,
        const QModelIndex& index) const
{
        if (!isKeywordValue(index))
                return QStyledItemDelegate::sizeHint(option, index);

        const int width = option.rect.width() > 0
                ? option.rect.width() : 240;
        const auto geometry = layoutKeywords(
                QRect{0, 0, width, 0}, keywordChipValues(index), option.font);
        return {width, geometry.height};
}

} // namespace NfDesktop
