#include "Detector.h"
#include "../utils/AppConfig.h"
#include <ZXing/ReadBarcode.h>
#include <ZXing/ImageView.h>
#include <ZXing/BarcodeFormat.h>
#include <ZXing/ReaderOptions.h>
#include <algorithm>
#include <QDebug>

QList<DetectionResult> BarcodeDetector::detect(const cv::Mat& img, int& idxStart) {
    QList<DetectionResult> results;
    try {
        ZXing::ReaderOptions opts;
        const QString fmt = AppConfig::instance().barcodeFormats.trimmed();
        if (fmt.isEmpty() || fmt.compare("All", Qt::CaseInsensitive) == 0) {
            opts.setFormats(ZXing::BarcodeFormat::All);
        } else {
            opts.setFormats(ZXing::BarcodeFormatsFromString(fmt.toStdString()));
        }
        opts.setTryHarder(true);
        opts.setTryRotate(true);
        ZXing::ImageView v(img.data, img.cols, img.rows,
                           ZXing::ImageFormat::BGR, (int)img.step);
        auto bcs = ZXing::ReadBarcodes(v, opts);
        for (const auto& bc : bcs) {
            DetectionResult r;
            r.idx = idxStart++;
            r.type = (bc.format() == ZXing::BarcodeFormat::QRCode) ? DetType::QR : DetType::BARCODE;
            r.content = QString::fromStdString(bc.text());
            auto pos = bc.position();
            int x0 = 99999, y0 = 99999, x1 = 0, y1 = 0;
            for (int k = 0; k < 4; k++) {
                x0 = std::min(x0, (int)pos[k].x);
                y0 = std::min(y0, (int)pos[k].y);
                x1 = std::max(x1, (int)pos[k].x);
                y1 = std::max(y1, (int)pos[k].y);
            }
            r.x = x0; r.y = y0; r.w = x1 - x0; r.h = y1 - y0;
            r.conf = 0.95f;
            results.append(r);
        }
    } catch (const std::exception& e) {
        qWarning() << "[BarcodeDetector] 检测异常:" << e.what();
    } catch (...) {
        qWarning() << "[BarcodeDetector] 未知检测异常";
    }
    return results;
}
