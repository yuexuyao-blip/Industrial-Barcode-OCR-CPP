#include "OcrEngine.h"
#include "../utils/AppConfig.h"
#include <tesseract/baseapi.h>
#include <cstring>
#include <QFileInfo>
#include <QDir>
#include <QCoreApplication>
#include <QDebug>

// 解析 tessdata 路径：环境变量 → 配置默认 → 常见安装路径回退
static QString resolveTessdataPath() {
    QString env = qEnvironmentVariable("TESSDATA_PREFIX");
    if (!env.isEmpty() && QFileInfo::exists(env)) return env;

    // .app 内捆绑的 tessdata（打包发布后优先使用）
    const QString bundled = QDir(QCoreApplication::applicationDirPath())
                                .filePath("../Resources/tessdata");
    if (QFileInfo::exists(bundled)) return QDir(bundled).absolutePath();

    const QStringList candidates = {
        QString(TESSDATA_PATH),
        "/opt/homebrew/share/tessdata",      // macOS Apple Silicon (Homebrew)
        "/usr/local/share/tessdata",         // macOS Intel (Homebrew)
        "/usr/share/tessdata",               // Linux
        "/usr/share/tesseract-ocr/4.00/tessdata",
        "/usr/share/tesseract-ocr/5/tessdata",
    };
    for (const auto& p : candidates) {
        if (!p.isEmpty() && QFileInfo::exists(p)) return p;
    }
    return QString(TESSDATA_PATH);  // 兜底，让 Init 报错可见
}

OcrEngine::OcrEngine() {
    // 优先用配置文件，其次环境变量，最后编译期默认
    QString lang = AppConfig::instance().ocrLang;
    if (lang.isEmpty()) lang = TESSERACT_LANG;
    lang = qEnvironmentVariable("OCR_LANG", lang);

    m_confThreshold = AppConfig::instance().ocrConf;
    bool ok = false;
    const int envConf = qEnvironmentVariable("OCR_CONF").toInt(&ok);
    if (ok) m_confThreshold = envConf;

    const QString path = resolveTessdataPath();
    m_api = new tesseract::TessBaseAPI();
    if (m_api->Init(path.toStdString().c_str(), lang.toStdString().c_str()) == 0) {
        m_ready = true;
    } else {
        qWarning() << "[OcrEngine] Tesseract 初始化失败。tessdata=" << path
                   << " lang=" << lang
                   << "（可用环境变量 TESSDATA_PREFIX / OCR_LANG 覆盖）";
    }
}

OcrEngine::~OcrEngine() {
    if (m_api) {
        if (m_ready) m_api->End();
        delete m_api;
        m_api = nullptr;
    }
}

QList<DetectionResult> OcrEngine::detect(const cv::Mat& img,
                                          const QList<DetectionResult>& barcodeResults,
                                          int& idxStart) {
    QList<DetectionResult> results;
    if (!m_ready) return results;
    try {
        cv::Mat gray;
        cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
        for (const auto& r : barcodeResults) {
            if (r.type != DetType::OCR) {
                cv::rectangle(gray,
                              cv::Point(r.x - 5, r.y - 5),
                              cv::Point(r.x + r.w + 5, r.y + r.h + 5),
                              cv::Scalar(255), -1);
            }
        }
        m_api->SetImage(gray.data, gray.cols, gray.rows, 1, (int)gray.step);
        m_api->Recognize(0);
        auto* ri = m_api->GetIterator();
        if (ri) {
            do {
                char* txt = ri->GetUTF8Text(tesseract::RIL_TEXTLINE);
                float conf = ri->Confidence(tesseract::RIL_TEXTLINE);
                int x, y, w, h;
                ri->BoundingBox(tesseract::RIL_TEXTLINE, &x, &y, &w, &h);
                h = h - y;
                w = w - x;
                if (txt && std::strlen(txt) > 2 && conf > m_confThreshold) {
                    DetectionResult r;
                    r.idx = idxStart++;
                    r.type = DetType::OCR;
                    r.content = QString::fromUtf8(txt).trimmed();
                    r.conf = conf / 100.0f;
                    r.x = x; r.y = y; r.w = w; r.h = h;
                    results.append(r);
                }
                delete[] txt;  // GetUTF8Text 返回的内存必须由调用方释放
            } while (ri->Next(tesseract::RIL_TEXTLINE));
            delete ri;         // GetIterator 返回的迭代器必须释放
        }
        // 不再调用 End()：m_api 在整个生命周期复用
    } catch (const std::exception& e) {
        qWarning() << "[OcrEngine] OCR 异常:" << e.what();
    } catch (...) {
        qWarning() << "[OcrEngine] 未知 OCR 异常";
    }
    return results;
}
