#include "MainWindow.h"
#include "TitleBar.h"
#include "TypeDelegate.h"
#include "../core/DetectionResult.h"
#include "../core/Detector.h"
#include "../core/OcrEngine.h"
#include "../core/ImageAnnotator.h"
#include "../utils/Config.h"
#include "../utils/AppConfig.h"
#include "../utils/CsvExporter.h"
#include "../utils/ImageIo.h"

#include <QApplication>
#include <QToolBar>
#include <QAction>
#include <QShortcut>
#include <QTableWidget>
#include <QAbstractItemView>
#include <QListWidget>
#include <QIcon>
#include <QTextEdit>
#include <QSplitter>
#include <QStatusBar>
#include <QProgressBar>
#include <QLabel>
#include <QFileDialog>
#include <QHeaderView>
#include <QFileInfo>
#include <QDateTime>
#include <QPixmap>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QDir>
#include <QFile>
#include <QPair>
#include <QDateTime>
#include <QImage>
#include <QPainter>
#include <QMimeData>
#include <QUrl>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QResizeEvent>
#include <algorithm>

#include <opencv2/opencv.hpp>

// 表格列定义集中一处，避免列索引散落耦合
namespace {
enum Col { ColIdx = 0, ColType, ColContent, ColConf, ColPos, ColCount };
const char* const kHeaders[] = {"序号", "类型", "内容", "置信度", "位置"};
const QStringList kImageFilters = {"*.png", "*.jpg", "*.jpeg", "*.bmp"};
}

static const char* QSS = R"(
/* ── Base ── */
QMainWindow{background:#EEF1F5;}
QWidget#rightPanel{background:#EEF1F5;}
QWidget#leftPanel{background:#EEF1F5;}
QWidget#listPanel{background:#EEF1F5;}

/* ── Thumbnail list ── */
QListWidget#thumbList{background:#FFFFFF;border:1px solid #E4E7EC;border-radius:8px;outline:none;padding:4px;}
QListWidget#thumbList::item{padding:6px;border-radius:6px;margin:2px;color:#33384A;font-size:12px;}
QListWidget#thumbList::item:hover{background:#EEF4FF;}
QListWidget#thumbList::item:selected{background:#E0F0FF;color:#0B5BB5;}

/* ── Image preview ── */
QScrollArea#imageScroll{background:transparent;border:none;}
QLabel#imageView{background:#FFFFFF;border:1px solid #E4E7EC;border-radius:8px;color:#9AA1AD;font-size:15px;}

/* ── Toolbar ── */
QToolBar{background:#FFFFFF;border:none;border-bottom:1px solid #E4E7EC;padding:6px 8px;spacing:6px;}
QToolBar QToolButton{padding:6px 14px;color:#33384A;font-size:13px;font-weight:500;background:transparent;border:1px solid transparent;border-radius:6px;}
QToolBar QToolButton:hover{background:#EEF4FF;color:#0066CC;}
QToolBar QToolButton:pressed{background:#DCE9FF;}
QToolBar QToolButton:checked{background:#E0F0FF;color:#0066CC;border:1px solid #B6D5FF;}
QToolBar QToolButton:disabled{color:#B7BCC7;}
QToolBar::separator{background:#E4E7EC;width:1px;margin:4px 4px;}

/* ── Section title labels ── */
QLabel#sectionTitle{color:#1A1A2E;font-size:13px;font-weight:bold;padding:1px 0 1px 9px;margin:0;border-left:3px solid #0066CC;}

/* ── Result table ── */
QTableWidget{background:#FFFFFF;border:1px solid #E4E7EC;border-radius:8px;gridline-color:#EFF1F4;
             alternate-background-color:#FAFBFD;
             selection-background-color:#E0F0FF;selection-color:#1A1A2E;outline:none;}
QHeaderView::section{background:#F7F9FC;color:#5A6172;padding:8px 6px;border:none;
             border-bottom:1px solid #E4E7EC;font-weight:bold;font-size:12px;}
QHeaderView::section:first{border-top-left-radius:8px;}
QHeaderView::section:last{border-top-right-radius:8px;}
QTableWidget::item{padding:6px 8px;border:none;}
QTableWidget::item:selected{background:#E0F0FF;}
QTableCornerButton::section{background:#F7F9FC;border:none;}

/* ── Log panel ── */
QTextEdit{background:#FFFFFF;border:1px solid #E4E7EC;border-radius:8px;padding:6px;
          font-family:"Menlo","Monaco";font-size:12px;color:#33384A;}

/* ── Status bar ── */
QStatusBar{background:#FFFFFF;border-top:1px solid #E4E7EC;color:#5A6172;}
QStatusBar::item{border:none;}
QStatusBar QLabel{padding:3px 12px;color:#5A6172;font-size:12px;}
QProgressBar{border:1px solid #E4E7EC;border-radius:5px;background:#F2F4F7;height:14px;text-align:center;font-size:10px;color:#5A6172;}
QProgressBar::chunk{background:#0066CC;border-radius:4px;}

/* ── Splitter ── */
QSplitter::handle{background:#EEF1F5;}
QSplitter::handle:horizontal{width:8px;}
QSplitter::handle:hover{background:#D5DCE6;}

/* ── Scrollbars ── */
QScrollBar:vertical{background:transparent;width:12px;margin:2px;}
QScrollBar::handle:vertical{background:#C7CDD6;min-height:36px;border-radius:5px;}
QScrollBar::handle:vertical:hover{background:#0066CC;}
QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}
QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:transparent;}
QScrollBar:horizontal{background:transparent;height:12px;margin:2px;}
QScrollBar::handle:horizontal{background:#C7CDD6;min-width:36px;border-radius:5px;}
QScrollBar::handle:horizontal:hover{background:#0066CC;}
QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0;}
QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal{background:transparent;}
)";

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QString(APP_NAME) + " (C++ Qt6) " + APP_VERSION);
    resize(1360, 820);
    setStyleSheet(QSS);
    setAcceptDrops(true);  // 支持拖拽图片/文件夹

    // ── Title Bar ──
    m_titleLabel = new TitleBar(this);

    // ── Toolbar ── (直接构造，不停靠到 QMainWindow 原生 dock，由布局管理)
    m_toolbar = new QToolBar("main", this);
    m_toolbar->setMovable(false);
    auto* aOpen = m_toolbar->addAction("打开图片");
    auto* aFolder = m_toolbar->addAction("批量文件夹");
    m_toolbar->addSeparator();
    m_ocrEnabled = AppConfig::instance().ocrEnabled;
    m_aOcr = m_toolbar->addAction("OCR开关");
    m_aOcr->setCheckable(true);
    m_aOcr->setChecked(m_ocrEnabled);
    m_toolbar->addSeparator();
    auto* aExport = m_toolbar->addAction("导出CSV");
    auto* aClear = m_toolbar->addAction("清空");
    m_toolbar->addSeparator();
    auto* aZoomIn = m_toolbar->addAction("放大");
    auto* aZoomOut = m_toolbar->addAction("缩小");
    auto* aZoomFit = m_toolbar->addAction("适应");
    m_toolbar->addSeparator();
    m_aCancel = m_toolbar->addAction("取消");
    m_aCancel->setEnabled(false);

    aOpen->setShortcut(QKeySequence::Open);
    aExport->setShortcut(QKeySequence::Save);
    aZoomIn->setShortcut(QKeySequence::ZoomIn);
    aZoomOut->setShortcut(QKeySequence::ZoomOut);
    aZoomFit->setShortcut(QKeySequence("Ctrl+0"));

    connect(aOpen, &QAction::triggered, this, &MainWindow::onOpenImage);
    connect(aFolder, &QAction::triggered, this, &MainWindow::onOpenFolder);
    connect(m_aOcr, &QAction::triggered, this, &MainWindow::onToggleOcr);
    connect(aExport, &QAction::triggered, this, &MainWindow::onExportCsv);
    connect(aClear, &QAction::triggered, this, &MainWindow::onClearAll);
    connect(aZoomIn, &QAction::triggered, this, [this] { setZoom(1.25); });
    connect(aZoomOut, &QAction::triggered, this, [this] { setZoom(0.8); });
    connect(aZoomFit, &QAction::triggered, this, [this] { setZoom(0.0); });
    connect(m_aCancel, &QAction::triggered, this, &MainWindow::onCancel);

    // 处理中需禁用的动作（取消除外）
    m_runActions = {aOpen, aFolder, m_aOcr, aExport, aClear, aZoomIn, aZoomOut, aZoomFit};

    auto* split = new QSplitter;

    // ── 最左：缩略图列表 ──
    auto* listPanel = new QWidget;
    listPanel->setObjectName("listPanel");
    auto* lpl = new QVBoxLayout(listPanel);
    lpl->setContentsMargins(12, 12, 6, 12);
    lpl->setSpacing(8);
    auto* lblList = new QLabel("图片列表");
    lblList->setObjectName("sectionTitle");
    m_thumbList = new QListWidget;
    m_thumbList->setObjectName("thumbList");
    m_thumbList->setIconSize(QSize(96, 64));
    m_thumbList->setWordWrap(true);
    m_thumbList->setUniformItemSizes(false);
    m_thumbList->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(m_thumbList, &QListWidget::currentRowChanged, this, &MainWindow::showPage);
    lpl->addWidget(lblList);
    lpl->addWidget(m_thumbList, 1);

    // ── 中：图像预览 ──
    m_imageLabel = new QLabel;
    m_imageLabel->setObjectName("imageView");
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setMinimumSize(360, 300);
    m_imageLabel->setText("📂  请打开图片或批量文件夹\n（也可直接拖拽文件到此）");

    m_scroll = new QScrollArea;
    m_scroll->setObjectName("imageScroll");
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidget(m_imageLabel);
    m_scroll->setWidgetResizable(false);
    m_scroll->setAlignment(Qt::AlignCenter);
    m_scroll->viewport()->setStyleSheet("background:transparent;");

    auto* center = new QWidget;
    center->setObjectName("leftPanel");
    auto* cl = new QVBoxLayout(center);
    cl->setContentsMargins(6, 12, 6, 12);
    cl->setSpacing(8);
    auto* lblImage = new QLabel("图像预览");
    lblImage->setObjectName("sectionTitle");
    cl->addWidget(lblImage);
    cl->addWidget(m_scroll, 1);

    // ── 右：检测结果 + 日志 ──
    auto* right = new QWidget;
    right->setObjectName("rightPanel");
    auto* rl = new QVBoxLayout(right);
    rl->setContentsMargins(6, 12, 12, 12);
    rl->setSpacing(8);

    m_table = new QTableWidget;
    m_table->setColumnCount(ColCount);
    {
        QStringList headers;
        for (int i = 0; i < ColCount; i++) headers << kHeaders[i];
        m_table->setHorizontalHeaderLabels(headers);
    }
    m_table->horizontalHeader()->setSectionResizeMode(ColContent, QHeaderView::Stretch);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(30);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setItemDelegateForColumn(ColType, new TypeDelegate(m_table));
    connect(m_table, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::onRowSelectionChanged);

    m_log = new QTextEdit;
    m_log->setMaximumHeight(160);
    m_log->setReadOnly(true);

    auto* lblResult = new QLabel("检测结果");
    lblResult->setObjectName("sectionTitle");
    auto* lblLog = new QLabel("运行日志");
    lblLog->setObjectName("sectionTitle");

    rl->addWidget(lblResult);
    rl->addWidget(m_table, 3);
    rl->addWidget(lblLog);
    rl->addWidget(m_log, 1);

    split->addWidget(listPanel);
    split->addWidget(center);
    split->addWidget(right);
    split->setStretchFactor(0, 0);
    split->setStretchFactor(1, 4);
    split->setStretchFactor(2, 3);
    split->setSizes({190, 660, 500});

    auto* central = new QWidget;
    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(m_titleLabel);
    mainLayout->addWidget(m_toolbar);
    mainLayout->addWidget(split, 1);

    setCentralWidget(central);

    m_lFile = new QLabel("无文件");
    m_lStat = new QLabel("就绪");
    m_lInfo = new QLabel("");
    m_progress = new QProgressBar;
    m_progress->setFixedWidth(160);
    m_progress->setFormat("%v/%m");
    m_progress->setVisible(false);
    statusBar()->addWidget(m_lFile);
    statusBar()->addWidget(m_lStat);
    statusBar()->addPermanentWidget(m_progress);
    statusBar()->addPermanentWidget(m_lInfo);

    log("系统就绪。");
}

// ── 事件 ──
void MainWindow::resizeEvent(QResizeEvent* e) {
    QMainWindow::resizeEvent(e);
    updateImageDisplay();
}

void MainWindow::dragEnterEvent(QDragEnterEvent* e) {
    if (e->mimeData()->hasUrls()) e->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* e) {
    QStringList paths;
    const QStringList exts = {"png", "jpg", "jpeg", "bmp"};
    for (const QUrl& u : e->mimeData()->urls()) {
        const QString lp = u.toLocalFile();
        if (lp.isEmpty()) continue;
        QFileInfo fi(lp);
        if (fi.isDir()) {
            QDir dir(lp);
            for (const auto& f : dir.entryList(kImageFilters, QDir::Files))
                paths << dir.filePath(f);
        } else if (exts.contains(fi.suffix().toLower())) {
            paths << lp;
        }
    }
    if (!paths.isEmpty()) process(paths);
}

// ── 槽 ──
void MainWindow::onOpenImage() {
    QString p = QFileDialog::getOpenFileName(this, "选择图片", "",
                                             "图片 (*.png *.jpg *.bmp);;全部 (*)");
    if (!p.isEmpty()) process(QStringList() << p);
}

void MainWindow::onOpenFolder() {
    QString d = QFileDialog::getExistingDirectory(this, "选择文件夹");
    if (d.isEmpty()) return;
    QDir dir(d);
    auto files = dir.entryList(kImageFilters, QDir::Files);
    QStringList ps;
    for (const auto& f : files) ps << dir.filePath(f);
    if (!ps.isEmpty()) process(ps);
}

void MainWindow::onToggleOcr(bool checked) {
    m_ocrEnabled = checked;
    if (!m_loadedFiles.isEmpty()) {
        QStringList again = m_loadedFiles;   // 复制，process 内会清空成员
        process(again);
    }
}

void MainWindow::onExportCsv() {
    exportCsv();
}

void MainWindow::onClearAll() {
    clearAll();
}

void MainWindow::onCancel() {
    if (m_busy) {
        m_cancel = true;
        log("正在取消...");
    }
}

void MainWindow::onRowSelectionChanged() {
    m_highlightIdx = m_table->currentRow();
    updateImageDisplay();
}

// 切换当前查看的图片（由缩略图列表触发）
void MainWindow::showPage(int index) {
    if (index < 0 || index >= m_pages.size()) return;
    m_curPage = index;
    const PageResult& pg = m_pages[index];
    m_currentFile = pg.filePath;
    m_lFile->setText(pg.fileName);
    m_curRaw = QPixmap(pg.filePath);          // 按需重读原图（只驻留当前页）
    if (m_curRaw.isNull()) log("无法加载图片预览: " + pg.fileName);
    m_highlightIdx = -1;
    m_scale = 0.0;
    fillTable(pg.results);
    updateImageDisplay();
}

void MainWindow::log(const QString& msg) {
    m_log->append(QString("[%1] %2")
                      .arg(QDateTime::currentDateTime().toString("HH:mm:ss"), msg));
    qInfo().noquote() << msg;   // 同步落盘到日志文件
}

// 重新渲染左侧预览：按当前缩放显示，并叠加选中框
void MainWindow::updateImageDisplay() {
    if (!m_scroll) return;
    const QSize vp = m_scroll->viewport()->size();

    if (m_curRaw.isNull()) {
        m_imageLabel->resize(vp);
        return;
    }

    QPixmap pm = m_curRaw.copy();
    if (m_curPage >= 0 && m_curPage < m_pages.size()) {
        ImageAnnotator::draw(pm, m_pages[m_curPage].results, m_highlightIdx);
    }

    QSize target;
    if (m_scale > 0.0) {
        target = QSize(int(pm.width() * m_scale), int(pm.height() * m_scale));
    } else {
        target = vp;
    }
    QPixmap shown = pm.scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_imageLabel->setPixmap(shown);
    m_imageLabel->resize(shown.size().expandedTo(vp));
}

void MainWindow::setZoom(double factor) {
    if (m_curRaw.isNull()) return;
    if (factor <= 0.0) {
        m_scale = 0.0;
        updateImageDisplay();
        return;
    }
    double cur = m_scale;
    if (cur <= 0.0) {
        const QSize vp = m_scroll->viewport()->size();
        const double fw = (double)vp.width() / m_curRaw.width();
        const double fh = (double)vp.height() / m_curRaw.height();
        cur = std::min(fw, fh);
    }
    m_scale = std::clamp(cur * factor, 0.1, 8.0);
    updateImageDisplay();
}

void MainWindow::process(const QStringList& filesIn) {
    if (m_busy) return;
    const QStringList files = filesIn;   // 复制，避免 clearAll 清空别名
    m_busy = true;
    m_cancel = false;
    for (auto* a : m_runActions) a->setEnabled(false);
    m_aCancel->setEnabled(true);

    clearAll();
    m_loadedFiles = files;
    m_total = files.size();
    m_success = 0;
    m_timer.start();
    m_progress->setRange(0, files.size());
    m_progress->setValue(0);
    m_progress->setVisible(true);

    m_imageLabel->setText("⏳ 正在批量处理...");
    m_imageLabel->resize(m_scroll->viewport()->size());

    // 归档目录（按配置开启）
    QString archiveDir;
    const bool doArchive = AppConfig::instance().archiveEnabled;
    if (doArchive) {
        archiveDir = QDir(AppConfig::instance().outputDir).filePath(
            "archive/" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
        QDir().mkpath(archiveDir + "/annotated");
        QDir().mkpath(archiveDir + "/failed");
        log("归档目录: " + archiveDir);
    }

    OcrEngine ocrEngine;
    if (m_ocrEnabled && !ocrEngine.isReady()) {
        log("警告: OCR 引擎初始化失败，本次仅做条码检测（详见控制台日志）。");
    }

    for (int i = 0; i < files.size(); i++) {
        if (m_cancel) { log(QString("已取消，已处理 %1/%2").arg(i).arg(files.size())); break; }
        m_lStat->setText(QString("处理中 %1/%2").arg(i + 1).arg(files.size()));
        m_progress->setValue(i + 1);

        cv::Mat img = ImageIo::loadBgr(files[i]);
        if (img.empty()) {
            log("无法读取: " + files[i]);
            continue;
        }

        QList<DetectionResult> results;
        int idx = 1;

        results = BarcodeDetector::detect(img, idx);
        if (m_ocrEnabled) {
            auto ocrResults = ocrEngine.detect(img, results, idx);
            results.append(ocrResults);
        }

        // 生成缩略图（原图 + Qt 标注后缩小）。大图不驻留，仅保留小缩略图。
        cv::Mat rgb;
        cv::cvtColor(img, rgb, cv::COLOR_BGR2RGB);
        QImage qimg(rgb.data, rgb.cols, rgb.rows, (int)rgb.step, QImage::Format_RGB888);
        QPixmap full = QPixmap::fromImage(qimg.copy());
        ImageAnnotator::draw(full, results);
        QPixmap thumb = full.scaled(m_thumbList->iconSize(),
                                    Qt::KeepAspectRatio, Qt::SmoothTransformation);

        PageResult pg;
        pg.filePath = files[i];
        pg.fileName = QFileInfo(files[i]).fileName();
        pg.thumb = thumb;
        pg.results = results;
        m_pages.append(pg);

        // 归档：标注大图 + 失败样本原图
        if (doArchive) {
            full.save(QDir(archiveDir).filePath("annotated/" + pg.fileName));
            if (results.isEmpty())
                QFile::copy(files[i], QDir(archiveDir).filePath("failed/" + pg.fileName));
        }

        auto* item = new QListWidgetItem(
            QIcon(thumb), QString("%1\n%2 项").arg(pg.fileName).arg(results.size()));
        item->setToolTip(pg.fileName);
        m_thumbList->addItem(item);

        if (!results.isEmpty()) m_success++;
        log(QString("[%1] -> %2 项").arg(pg.fileName).arg(results.size()));

        QApplication::processEvents();
    }

    double elapsed = m_timer.elapsed() / 1000.0;
    m_lStat->setText(m_cancel ? "已取消" : "完成");
    double rate = m_total > 0 ? (double)m_success / m_total * 100 : 0;
    m_lInfo->setText(QString("总计:%1 成功:%2 识别率:%3% 耗时:%4s")
                         .arg(m_total).arg(m_success)
                         .arg(rate, 0, 'f', 1).arg(elapsed, 0, 'f', 2));
    log(QString("完成: %1 张, 成功 %2, 识别率 %3%, 耗时 %4s")
            .arg(m_total).arg(m_success)
            .arg(rate, 0, 'f', 1).arg(elapsed, 0, 'f', 2));

    if (doArchive && !m_pages.isEmpty()) {
        QList<QPair<QString, QList<DetectionResult>>> pages;
        for (const auto& p : m_pages) pages.append({p.fileName, p.results});
        const QString csv = QDir(archiveDir).filePath("results.csv");
        if (CsvExporter::exportPages(pages, csv)) log("已归档结果: " + csv);
    }

    m_progress->setVisible(false);
    for (auto* a : m_runActions) a->setEnabled(true);
    m_aCancel->setEnabled(false);
    m_busy = false;

    // 默认显示第一张
    if (!m_pages.isEmpty()) {
        m_thumbList->setCurrentRow(0);   // 触发 showPage(0)
    } else {
        m_imageLabel->setText("📂  没有可识别的图片");
    }
}

void MainWindow::fillTable(const QList<DetectionResult>& results) {
    m_table->setRowCount(0);
    for (const auto& r : results) addRow(r);
    m_table->scrollToTop();
}

void MainWindow::addRow(const DetectionResult& r) {
    int row = m_table->rowCount();
    m_table->insertRow(row);
    m_table->setItem(row, ColIdx, new QTableWidgetItem(QString::number(r.idx)));
    m_table->setItem(row, ColType, new QTableWidgetItem(r.type));
    m_table->setItem(row, ColContent, new QTableWidgetItem(r.content));
    m_table->setItem(row, ColConf, new QTableWidgetItem(QString::number(r.conf, 'f', 2)));
    m_table->setItem(row, ColPos, new QTableWidgetItem(
        QString("(%1,%2) %3x%4").arg(r.x).arg(r.y).arg(r.w).arg(r.h)));

    QColor c;
    if (r.type == DetType::QR || r.type == DetType::BARCODE) {
        c = QColor(0, 100, 204);
    } else if (r.type == DetType::OCR) {
        c = QColor(0, 150, 0);
    }
    for (int i = 0; i < ColCount; i++) {
        if (i != ColType) m_table->item(row, i)->setForeground(c);
    }
}

void MainWindow::exportCsv() {
    QList<DetectionResult> all;
    for (const auto& pg : m_pages) all += pg.results;
    if (all.isEmpty()) {
        log("无数据可导出。");
        return;
    }
    QString p = QFileDialog::getSaveFileName(this, "导出CSV", "", "CSV (*.csv)");
    if (p.isEmpty()) return;
    if (CsvExporter::exportToFile(all, p)) {
        log(QString("已导出 %1 条: %2").arg(all.size()).arg(p));
        m_lStat->setText("已导出 " + QFileInfo(p).fileName());
    } else {
        log("导出失败: " + p);
    }
}

void MainWindow::clearAll() {
    m_pages.clear();
    m_curPage = -1;
    m_loadedFiles.clear();
    m_thumbList->clear();          // 触发 showPage(-1)，已做空判断
    m_table->setRowCount(0);
    m_curRaw = QPixmap();
    m_highlightIdx = -1;
    m_scale = 0.0;
    m_imageLabel->clear();
    m_imageLabel->setText("📂  请打开图片或批量文件夹\n（也可直接拖拽文件到此）");
    m_imageLabel->resize(m_scroll->viewport()->size());
    m_lFile->setText("无文件");
    m_lStat->setText("就绪");
    m_lInfo->setText("");
    log("已清空。");
}

void MainWindow::loadAndProcess(const QString& path) {
    QFileInfo fi(path);
    if (fi.isDir()) {
        QDir dir(path);
        QStringList ps;
        for (const auto& f : dir.entryList(kImageFilters, QDir::Files))
            ps << dir.filePath(f);
        if (!ps.isEmpty()) process(ps);
    } else {
        process(QStringList() << path);
    }
}
