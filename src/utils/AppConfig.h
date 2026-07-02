#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <QString>

// 运行时配置（config.ini，位于可执行文件同目录）。
// 现场可直接编辑 ini 调整参数，无需重新编译。
class AppConfig {
public:
    static AppConfig& instance();

    void load();                       // 读取 ini（缺省则写出模板）
    QString configFilePath() const;

    // OCR
    bool ocrEnabled = true;
    QString ocrLang = "eng";           // Tesseract 语言，如 eng / chi_sim
    int ocrConf = 50;                  // 置信度阈值（0-100）

    // 条码
    QString barcodeFormats = "All";    // ZXing 格式名(逗号分隔)，或 All

    // 归档与输出
    bool archiveEnabled = false;       // 处理后自动归档标注图/结果/失败样本
    QString outputDir;                 // 归档与日志根目录（默认 可执行目录/output）

private:
    AppConfig() = default;
};

#endif // APP_CONFIG_H
