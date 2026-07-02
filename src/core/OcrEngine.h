#ifndef OCR_ENGINE_H
#define OCR_ENGINE_H

#include <QList>
#include <QString>
#include <opencv2/opencv.hpp>
#include "DetectionResult.h"
#include "../utils/Config.h"

namespace tesseract { class TessBaseAPI; }

class OcrEngine {
public:
    OcrEngine();
    ~OcrEngine();

    bool isReady() const { return m_ready; }

    // 检测图片中的文字
    // img: 原始BGR图像
    // barcodeResults: 已检测到的条码区域（用白色填充遮盖，避免重复识别）
    // idxStart: 序号起始（会被修改）
    QList<DetectionResult> detect(const cv::Mat& img,
                                   const QList<DetectionResult>& barcodeResults,
                                   int& idxStart);

private:
    tesseract::TessBaseAPI* m_api = nullptr;  // 初始化一次，整个生命周期复用
    bool m_ready = false;
    int m_confThreshold = TESSERACT_CONF_THRESHOLD;
};

#endif // OCR_ENGINE_H
