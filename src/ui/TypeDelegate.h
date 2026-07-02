#ifndef TYPEDELEGATE_H
#define TYPEDELEGATE_H

#include <QObject>
#include <QStyledItemDelegate>

// 表格类型列色条 delegate
class TypeDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit TypeDelegate(QObject* parent = nullptr);
    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
};

#endif // TYPEDELEGATE_H
