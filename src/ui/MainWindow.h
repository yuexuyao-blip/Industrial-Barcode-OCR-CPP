#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QObject>
#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <QList>
#include <QPixmap>
#include <QElapsedTimer>
#include "../core/DetectionResult.h"

// Forward declarations
class QLabel;
class QTableWidget;
class QTextEdit;
class QAction;
class QToolBar;
class QScrollArea;
class QProgressBar;
class QListWidget;
class QDragEnterEvent;
class QDropEvent;
class QResizeEvent;

// 单张图片的处理结果（用于批量后逐张切换查看）
// 注意：不保存原始分辨率大图，避免大批量时内存暴涨；大图按需重读。
struct PageResult {
    QString filePath;
    QString fileName;
    QPixmap thumb;                      // 仅缩略图常驻
    QList<DetectionResult> results;     // 该图的检测结果
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    void loadAndProcess(const QString& path);

protected:
    void resizeEvent(QResizeEvent* e) override;
    void dragEnterEvent(QDragEnterEvent* e) override;
    void dropEvent(QDropEvent* e) override;

private slots:
    void onOpenImage();
    void onOpenFolder();
    void onExportCsv();
    void onClearAll();
    void onToggleOcr(bool checked);
    void onRowSelectionChanged();
    void onCancel();                   // 取消正在进行的批量
    void showPage(int index);          // 切换当前查看的图片

private:
    // UI
    QListWidget* m_thumbList{};
    QLabel* m_imageLabel{};
    QScrollArea* m_scroll{};
    QTableWidget* m_table{};
    QTextEdit* m_log{};
    QToolBar* m_toolbar{};
    QProgressBar* m_progress{};
    QAction* m_aOcr{};
    QAction* m_aCancel{};
    QList<QAction*> m_runActions;       // 处理中需禁用的动作（不含取消）
    QLabel* m_titleLabel{};
    QLabel* m_lFile{}, * m_lStat{}, * m_lInfo{};

    // State
    bool m_ocrEnabled = true;
    bool m_busy = false;               // 处理中标志，防止重入
    bool m_cancel = false;             // 取消请求标志
    QList<PageResult> m_pages;         // 本次批量的逐张结果
    int m_curPage = -1;                // 当前查看的图片索引
    QStringList m_loadedFiles;         // 本次批量的文件列表（供 OCR 重处理）
    QString m_currentFile;
    QPixmap m_curRaw;                  // 当前页原图（未标注，仅当前页驻留，按需重读）
    double m_scale = 0.0;              // 0 = 适应窗口；>0 = 相对原图的缩放倍数
    int m_highlightIdx = -1;          // 表格选中行对应的结果索引（-1 = 无）
    int m_total = 0;
    int m_success = 0;
    QElapsedTimer m_timer;

    void process(const QStringList& files);
    void fillTable(const QList<DetectionResult>& results);
    void addRow(const DetectionResult& r);
    void exportCsv();
    void clearAll();
    void log(const QString& msg);
    void updateImageDisplay();
    void setZoom(double factor);
};

#endif // MAINWINDOW_H
