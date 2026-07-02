#ifndef DETECTOR_H
#define DETECTOR_H

#include <QList>
#include <opencv2/opencv.hpp>
#include "DetectionResult.h"

// ─── 条码/QR检测接口（支持扩展）───
// 未来添加新检测器（如YOLO）只需新增子类

class BarcodeDetector {
public:
    // 检测图片中的条码/QR码
    // 返回检测结果列表，标注坐标存在result的x/y/w/h中
    static QList<DetectionResult> detect(const cv::Mat& img, int& idxStart);
};

#endif // DETECTOR_H
