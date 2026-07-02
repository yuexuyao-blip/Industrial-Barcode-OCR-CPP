#ifndef CSV_EXPORTER_H
#define CSV_EXPORTER_H

#include <QString>
#include <QList>
#include <QPair>
#include "../core/DetectionResult.h"

class CsvExporter {
public:
    static bool exportToFile(const QList<DetectionResult>& results, const QString& filepath);

    // 归档导出：每条带来源文件名，便于追溯（source,idx,type,content,conf,x,y,w,h）
    static bool exportPages(const QList<QPair<QString, QList<DetectionResult>>>& pages,
                            const QString& filepath);
};

#endif // CSV_EXPORTER_H
