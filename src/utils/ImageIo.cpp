#include "ImageIo.h"
#include <QImage>
#include <opencv2/imgproc.hpp>

cv::Mat ImageIo::loadBgr(const QString& path) {
    QImage img(path);
    if (img.isNull()) return cv::Mat();
    img = img.convertToFormat(QImage::Format_RGB888);

    // 包装 QImage 内存为临时 Mat，再 cvtColor 拷出独立的 BGR 数据
    cv::Mat rgb(img.height(), img.width(), CV_8UC3,
                const_cast<uchar*>(img.bits()), img.bytesPerLine());
    cv::Mat bgr;
    cv::cvtColor(rgb, bgr, cv::COLOR_RGB2BGR);
    return bgr;
}
