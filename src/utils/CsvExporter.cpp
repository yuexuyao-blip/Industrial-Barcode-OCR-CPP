#include "CsvExporter.h"
#include <QFile>
#include <QTextStream>
#include <QStringConverter>

// 按 RFC 4180 转义 CSV 字段：含分隔符/引号/换行时用双引号包裹，内部引号翻倍。
// 同时防御 CSV 公式注入（=,+,-,@ 开头的内容在 Excel 中会被当公式执行）。
static QString csvField(QString s) {
    if (!s.isEmpty() && (s[0] == '=' || s[0] == '+' || s[0] == '-' || s[0] == '@')) {
        s.prepend('\'');
    }
    if (s.contains('"') || s.contains(',') || s.contains('\n') || s.contains('\r')) {
        s.replace('"', "\"\"");
        s = '"' + s + '"';
    }
    return s;
}

bool CsvExporter::exportToFile(const QList<DetectionResult>& results, const QString& filepath) {
    QFile f(filepath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    QTextStream ts(&f);
    ts.setEncoding(QStringConverter::Utf8);
    ts << "\xEF\xBB\xBF" << "idx,type,content,conf,x,y,w,h\n";
    for (const auto& r : results) {
        ts << r.idx << ","
           << csvField(r.type) << ","
           << csvField(r.content) << ","
           << QString::number(r.conf, 'f', 4) << ","
           << r.x << "," << r.y << "," << r.w << "," << r.h << "\n";
    }
    f.close();
    return true;
}

bool CsvExporter::exportPages(const QList<QPair<QString, QList<DetectionResult>>>& pages,
                              const QString& filepath) {
    QFile f(filepath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    QTextStream ts(&f);
    ts.setEncoding(QStringConverter::Utf8);
    ts << "\xEF\xBB\xBF" << "source,idx,type,content,conf,x,y,w,h\n";
    for (const auto& pg : pages) {
        for (const auto& r : pg.second) {
            ts << csvField(pg.first) << ","
               << r.idx << ","
               << csvField(r.type) << ","
               << csvField(r.content) << ","
               << QString::number(r.conf, 'f', 4) << ","
               << r.x << "," << r.y << "," << r.w << "," << r.h << "\n";
        }
    }
    f.close();
    return true;
}
