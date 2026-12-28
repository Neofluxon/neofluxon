/**
 * File name: NfKeywordChipsDelegate.h
 * Project: Neofluxon
 */

#ifndef NF_KEYWORD_CHIPS_DELEGATE_H
#define NF_KEYWORD_CHIPS_DELEGATE_H

#include <QStyledItemDelegate>

namespace NfDesktop {

class NfKeywordChipsDelegate : public QStyledItemDelegate
{
        Q_OBJECT

public:
        explicit NfKeywordChipsDelegate(QObject* parent = nullptr);

        bool editorEvent(QEvent* event,
                         QAbstractItemModel* model,
                         const QStyleOptionViewItem& option,
                         const QModelIndex& index) override;
        void paint(QPainter* painter,
                   const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
        QSize sizeHint(const QStyleOptionViewItem& option,
                       const QModelIndex& index) const override;

signals:
        void addKeywordRequested(const QModelIndex& index);
        void removeKeywordRequested(qint64 keywordId);
};

} // namespace NfDesktop

#endif // NF_KEYWORD_CHIPS_DELEGATE_H
