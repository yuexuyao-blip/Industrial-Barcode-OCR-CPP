#include "TypeDelegate.h"
#include "../core/DetectionResult.h"
#include <QPainter>
#include <QBrush>
#include <QFontMetrics>

TypeDelegate::TypeDelegate(QObject* parent)
    : QStyledItemDelegate(parent) {}

void TypeDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                         const QModelIndex& index) const {
    QString type = index.data(Qt::DisplayRole).toString();
    QColor bgColor, fgColor;
    QString label;

    if (type == DetType::QR) {
        bgColor = QColor("#E0EEFF");
        fgColor = QColor("#0B5BB5");
        label = "QR Code";
    } else if (type == DetType::BARCODE) {
        bgColor = QColor("#FFF1DF");
        fgColor = QColor("#B86A00");
        label = "Barcode";
    } else {
        bgColor = QColor("#E3F4E6");
        fgColor = QColor("#1B7A35");
        label = "OCR Text";
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // 选中行高亮背景（与表格一致）
    if (option.state & QStyle::State_Selected) {
        painter->fillRect(option.rect, QColor("#E0F0FF"));
    }

    // 圆角徽章
    QFont f = option.font;
    f.setBold(true);
    f.setPixelSize(11);
    painter->setFont(f);
    QFontMetrics fm(f);
    int textW = fm.horizontalAdvance(label);
    int padH = 8, dot = 6, gap = 6, badgeH = 20;
    int badgeW = padH + dot + gap + textW + padH;

    QRect badge(option.rect.x() + 8,
                option.rect.y() + (option.rect.height() - badgeH) / 2,
                badgeW, badgeH);

    painter->setPen(Qt::NoPen);
    painter->setBrush(bgColor);
    painter->drawRoundedRect(badge, badgeH / 2.0, badgeH / 2.0);

    // 状态圆点
    painter->setBrush(fgColor);
    painter->drawEllipse(QPoint(badge.x() + padH + dot / 2,
                                badge.center().y()),
                         dot / 2, dot / 2);

    // 文字
    painter->setPen(fgColor);
    QRect textRect = badge.adjusted(padH + dot + gap, 0, -padH, 0);
    painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, label);

    painter->restore();
}
