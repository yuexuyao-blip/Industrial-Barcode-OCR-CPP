#ifndef DETECTION_RESULT_H
#define DETECTION_RESULT_H

#include <QString>

// 检测类型标识：集中定义，避免魔法字符串散落在各处
namespace DetType {
    inline constexpr const char* QR = "QR_CODE";
    inline constexpr const char* BARCODE = "BARCODE";
    inline constexpr const char* OCR = "OCR_TEXT";
}

struct DetectionResult {
    int idx;
    QString type;
    QString content;
    float conf;
    int x, y, w, h;
};

#endif // DETECTION_RESULT_H
