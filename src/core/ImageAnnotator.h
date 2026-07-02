#ifndef IMAGE_ANNOTATOR_H
#define IMAGE_ANNOTATOR_H

#include <QList>
#include <QPixmap>
#include "DetectionResult.h"

class ImageAnnotator {
public:
    // 在 QPixmap 上绘制所有检测框与标签（基于 QPainter，支持中文）。
    // highlightIdx >= 0 时，将该项以红色加粗高亮。
    static void draw(QPixmap& pm, const QList<DetectionResult>& results, int highlightIdx = -1);
};

#endif // IMAGE_ANNOTATOR_H
