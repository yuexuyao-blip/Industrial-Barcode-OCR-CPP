#include "AppConfig.h"
#include "Config.h"
#include <QSettings>
#include <QCoreApplication>
#include <QDir>

AppConfig& AppConfig::instance() {
    static AppConfig cfg;
    return cfg;
}

QString AppConfig::configFilePath() const {
    return QDir(QCoreApplication::applicationDirPath()).filePath("config.ini");
}

void AppConfig::load() {
    // 默认值（继承 Config.h 的编译期默认）
    ocrLang = TESSERACT_LANG;
    ocrConf = TESSERACT_CONF_THRESHOLD;
    const QString defaultOut = QDir(QCoreApplication::applicationDirPath()).filePath("output");

    QSettings s(configFilePath(), QSettings::IniFormat);
    ocrEnabled     = s.value("ocr/enabled", ocrEnabled).toBool();
    ocrLang        = s.value("ocr/lang", ocrLang).toString();
    ocrConf        = s.value("ocr/conf", ocrConf).toInt();
    barcodeFormats = s.value("barcode/formats", barcodeFormats).toString();
    archiveEnabled = s.value("archive/enabled", archiveEnabled).toBool();
    outputDir      = s.value("output/dir", defaultOut).toString();

    // 回写：首次运行生成完整模板，后续补全缺省项
    s.setValue("ocr/enabled", ocrEnabled);
    s.setValue("ocr/lang", ocrLang);
    s.setValue("ocr/conf", ocrConf);
    s.setValue("barcode/formats", barcodeFormats);
    s.setValue("archive/enabled", archiveEnabled);
    s.setValue("output/dir", outputDir);
    s.sync();
}
