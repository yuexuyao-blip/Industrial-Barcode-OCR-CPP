#ifndef CONFIG_H
#define CONFIG_H

#include <QString>

// ─── 版本信息 ───
inline constexpr const char* APP_VERSION = "V2.0";
inline constexpr const char* APP_NAME = "工业读码识别系统";

// ─── Tesseract 配置 ───
inline constexpr const char* TESSDATA_PATH = "/opt/homebrew/share/tessdata";
inline constexpr const char* TESSERACT_LANG = "eng";
inline constexpr int TESSERACT_CONF_THRESHOLD = 50;

// ─── 截图输出 ───
inline constexpr const char* SCREENSHOT_DIR = "/tmp";
inline constexpr const char* SCREENSHOT_NAME = "cpp_v2_screenshot.png";

// ─── 表格配置 ───
inline constexpr int TABLE_COL_COUNT = 5;

#endif // CONFIG_H
