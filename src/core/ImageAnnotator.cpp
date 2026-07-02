#include "ImageAnnotator.h"
#include <QPainter>
#include <QFont>
#include <QFontMetrics>
#include <algorithm>

void ImageAnnotator::draw(QPixmap& pm, const QList<DetectionResult>& results, int highlightIdx) {
    if (pm.isNull()) return;

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    QFont f = p.font();
    f.setPixelSize(std::max(12, pm.width() / 80));
    f.setBold(true);
    p.setFont(f);
    const QFontMetrics fm(f);
    const int lw = std::max(2, pm.width() / 350);

    for (int i = 0; i < results.size(); i++) {
        const auto& r = results[i];
        const bool hi = (i == highlightIdx);

        QColor color;
        QString tag;
        if (r.type == DetType::OCR) {
            color = QColor(0, 160, 60);            // 绿
            tag = r.content.left(24);              // 中文可正常绘制
        } else if (r.type == DetType::QR) {
            color = QColor(214, 130, 0);           // 橙
            tag = "QR";
        } else {
            color = QColor(214, 130, 0);
            tag = "BARCODE";
        }
        if (hi) color = QColor("#FF3B30");          // 高亮红

        // 检测框
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(color, hi ? lw + 2 : lw));
        p.drawRect(r.x, r.y, r.w, r.h);

        // 标签（背景 + 白字），顶部越界则贴在框内顶部
        if (!tag.isEmpty()) {
            const int tw = fm.horizontalAdvance(tag) + 10;
            const int th = fm.height() + 4;
            int ly = r.y - th;
            if (ly < 0) ly = r.y;
            const QRect bg(r.x, ly, tw, th);
            p.fillRect(bg, color);
            p.setPen(Qt::white);
            p.drawText(bg.adjusted(5, 0, -2, 0), Qt::AlignVCenter | Qt::AlignLeft, tag);
        }
    }
}
