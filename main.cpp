#include <QApplication>
#include <QTimer>
#include <QPixmap>
#include <QString>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QDateTime>
#include <QMutex>
#include <QElapsedTimer>
#include <QDebug>
#include <opencv2/opencv.hpp>
#include "src/ui/MainWindow.h"
#include "src/core/Detector.h"
#include "src/core/OcrEngine.h"
#include "src/utils/Config.h"
#include "src/utils/AppConfig.h"
#include "src/utils/ImageIo.h"

// 日志消息处理：同时输出到 stderr 和按天滚动的日志文件
static void messageHandler(QtMsgType type, const QMessageLogContext&, const QString& msg) {
    static QMutex mutex;
    const char* level = "INFO";
    switch (type) {
        case QtDebugMsg:    level = "DEBUG"; break;
        case QtInfoMsg:     level = "INFO";  break;
        case QtWarningMsg:  level = "WARN";  break;
        case QtCriticalMsg: level = "ERROR"; break;
        case QtFatalMsg:    level = "FATAL"; break;
    }
    const QString line = QString("%1 [%2] %3")
            .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz"),
                 QString(level), msg);

    QMutexLocker lock(&mutex);
    fprintf(stderr, "%s\n", line.toLocal8Bit().constData());

    const QString logDir = QDir(AppConfig::instance().outputDir).filePath("log");
    QDir().mkpath(logDir);
    QFile f(QDir(logDir).filePath(
        "app_" + QDateTime::currentDateTime().toString("yyyyMMdd") + ".log"));
    if (f.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream(&f) << line << "\n";
    }
}

// 命令行批量基准：处理目录内所有图片，打印每张及总体耗时（无 GUI）
static int runBench(const QString& dirPath, bool useOcr) {
    QDir dir(dirPath);
    const auto files = dir.entryList({"*.png", "*.jpg", "*.jpeg", "*.bmp"}, QDir::Files);
    if (files.isEmpty()) {
        qInfo().noquote() << "目录中没有图片:" << dirPath;
        return 1;
    }

    QElapsedTimer initTimer; initTimer.start();
    OcrEngine engine;                       // Tesseract 仅初始化一次（与 GUI 批量一致）
    const qint64 initMs = initTimer.elapsed();
    if (useOcr && !engine.isReady()) {
        qInfo().noquote() << "警告: OCR 初始化失败，将仅做条码检测。";
        useOcr = false;
    }

    qInfo().noquote() << QString("OCR=%1  Tesseract 初始化: %2ms")
                             .arg(useOcr ? "on" : "off").arg(initMs);
    qInfo().noquote() << "-------------------------------------------";

    QElapsedTimer total; total.start();
    qint64 sumImread = 0, sumDetect = 0;
    int okCount = 0;
    for (const auto& f : files) {
        const QString p = dir.filePath(f);

        QElapsedTimer tRead; tRead.start();
        cv::Mat img = ImageIo::loadBgr(p);
        const qint64 readMs = tRead.elapsed();
        if (img.empty()) { qWarning().noquote() << "读取失败:" << f; continue; }
        sumImread += readMs;

        QElapsedTimer tDet; tDet.start();
        int idx = 1;
        auto results = BarcodeDetector::detect(img, idx);
        if (useOcr) {
            auto ocr = engine.detect(img, results, idx);
            results.append(ocr);
        }
        const qint64 detMs = tDet.elapsed();
        sumDetect += detMs;
        if (!results.isEmpty()) okCount++;

        qInfo().noquote() << QString("%1 | %2x%3 | 读图 %4ms | 检测 %5ms | %6 项")
                                 .arg(f, -22).arg(img.cols, 5).arg(img.rows, -5)
                                 .arg(readMs, 3).arg(detMs, 4).arg(results.size());
    }
    const qint64 allMs = total.elapsed();

    qInfo().noquote() << "-------------------------------------------";
    qInfo().noquote() << QString("共 %1 张，成功 %2 张").arg(files.size()).arg(okCount);
    qInfo().noquote() << QString("总耗时 %1ms  (读图 %2ms + 检测 %3ms)")
                             .arg(allMs).arg(sumImread).arg(sumDetect);
    qInfo().noquote() << QString("平均 %1ms/张  吞吐 %2 张/秒")
                             .arg(allMs * 1.0 / files.size(), 0, 'f', 1)
                             .arg(files.size() * 1000.0 / std::max<qint64>(1, allMs), 0, 'f', 1);
    return 0;
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    AppConfig::instance().load();   // 加载 config.ini（不存在则生成模板）
    qInstallMessageHandler(messageHandler);   // 日志落盘
    qInfo() << "应用启动" << APP_NAME << APP_VERSION;

    // 解析参数
    bool screenshot = false;
    bool useOcr = true;
    QString imgPath;
    QString benchDir;
    for (int i = 1; i < argc; i++) {
        QString a(argv[i]);
        if (a == "--screenshot") {
            screenshot = true;
        } else if (a == "--no-ocr") {
            useOcr = false;
        } else if (a == "--bench") {
            if (i + 1 < argc) benchDir = argv[++i];
        } else if (!a.startsWith("-")) {
            imgPath = a;
        }
    }

    // 基准模式：不启动界面
    if (!benchDir.isEmpty()) {
        return runBench(benchDir, useOcr);
    }

    MainWindow w;
    w.show();

    if (!imgPath.isEmpty()) {
        QTimer::singleShot(1000, [&w, &imgPath]() {
            w.loadAndProcess(imgPath);
        });
    }

    if (screenshot) {
        QTimer::singleShot(5000, [&w, &app]() {
            QPixmap pix = w.grab();
            QString out = QString(SCREENSHOT_DIR) + "/" + SCREENSHOT_NAME;
            pix.save(out);
            app.quit();
        });
    }

    return app.exec();
}
