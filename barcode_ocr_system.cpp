#include <QObject>
#include <QApplication>
#include <QMainWindow>
#include <QToolBar>
#include <QAction>
#include <QTableWidget>
#include <QTextEdit>
#include <QSplitter>
#include <QStatusBar>
#include <QLabel>
#include <QFileDialog>
#include <QHeaderView>
#include <QFileInfo>
#include <QDateTime>
#include <QElapsedTimer>
#include <QTimer>
#include <QPixmap>
#include <QScrollArea>
#include <QList>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QPushButton>
#include <QTabWidget>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <opencv2/opencv.hpp>
#include <ZXing/ReadBarcode.h>
#include <ZXing/ImageView.h>
#include <ZXing/BarcodeFormat.h>
#include <ZXing/ReaderOptions.h>
#include <tesseract/baseapi.h>
#include <algorithm>

using namespace ZXing;

// ── Type Delegate for colored badges in table ──
class TypeDelegate : public QStyledItemDelegate {
public:
    explicit TypeDelegate(QObject* p = nullptr) : QStyledItemDelegate(p) {}
    void paint(QPainter* painter, const QStyleOptionViewItem& opt, const QModelIndex& idx) const override {
        painter->save();
        // Draw background (selection or default)
        if (opt.state & QStyle::State_Selected) {
            painter->fillRect(opt.rect, QColor(224, 240, 255));
        } else if (opt.state & QStyle::State_MouseOver) {
            painter->fillRect(opt.rect, QColor(238, 242, 255));
        } else {
            painter->fillRect(opt.rect, opt.backgroundBrush);
        }
        QString text = idx.data(Qt::DisplayRole).toString();
        QColor barColor, bgColor, textColor;
        if (text == "QR_CODE") {
            barColor = QColor(0, 102, 204); bgColor = QColor(224, 240, 255); textColor = QColor(0, 102, 204);
        } else if (text == "BARCODE") {
            barColor = QColor(204, 102, 0); bgColor = QColor(255, 244, 230); textColor = QColor(204, 102, 0);
        } else if (text == "OCR_TEXT") {
            barColor = QColor(46, 125, 50); bgColor = QColor(232, 245, 233); textColor = QColor(46, 125, 50);
        } else {
            barColor = QColor(102, 112, 133); bgColor = QColor(244, 247, 252); textColor = QColor(102, 112, 133);
        }
        QRect r = opt.rect.adjusted(4, 4, -4, -4);
        // Left color bar (3px)
        painter->fillRect(r.x(), r.y(), 3, r.height(), barColor);
        // Background pill
        QRect pillR = r.adjusted(6, 0, -4, 0);
        painter->fillRect(pillR, bgColor);
        // Text
        painter->setPen(textColor);
        QFont f = opt.font;
        f.setPointSize(9);
        f.setBold(true);
        painter->setFont(f);
        painter->drawText(pillR.adjusted(8, 0, -8, 0), Qt::AlignCenter, text);
        painter->restore();
    }
    QSize sizeHint(const QStyleOptionViewItem& opt, const QModelIndex& idx) const override {
        QSize s = QStyledItemDelegate::sizeHint(opt, idx);
        s.setHeight(32);
        return s;
    }
};

static const char* QSS = R"(
QMainWindow{background:#F0F0F2;}
QTableWidget{background:#FFFFFF;border:1px solid #E4E7EC;gridline-color:#F0F0F2;selection-background-color:#E0F0FF;}
QTableWidget::item{padding:6px 8px;color:#1A1A2E;}
QTableWidget::item:hover{background:#EEF2FF;}
QHeaderView::section{background:#FAFBFC;color:#667085;padding:6px;border:none;border-bottom:1px solid #E4E7EC;font-weight:bold;font-size:12px;}
QTextEdit{background:#FFFFFF;border:1px solid #E4E7EC;font-family:Monaco,Consolas,Courier,monospace;font-size:12px;}
QStatusBar{background:#FFFFFF;border-top:1px solid #E4E7EC;color:#1A1A2E;}
QStatusBar QLabel{padding:2px 12px;color:#1A1A2E;}
QScrollBar:vertical{background:#FAFBFC;width:10px;}
QScrollBar::handle:vertical{background:#C0C5CC;min-height:30px;border-radius:4px;}
QScrollBar::handle:vertical:hover{background:#0066CC;}
QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}
QScrollBar:horizontal{background:#FAFBFC;height:10px;}
QScrollBar::handle:horizontal{background:#C0C5CC;min-width:30px;border-radius:4px;}
QScrollBar::handle:horizontal:hover{background:#0066CC;}
QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0;}
QTabWidget::pane{border:1px solid #E4E7EC;border-top:none;background:#FFFFFF;}
QTabBar::tab{background:#FAFBFC;color:#667085;padding:8px 24px;border:none;border-bottom:2px solid transparent;font-size:13px;}
QTabBar::tab:selected{color:#0066CC;border-bottom:2px solid #0066CC;background:#FFFFFF;}
QTabBar::tab:hover:!selected{color:#0066CC;}
)";

struct Result{int idx;QString type;QString content;float conf;int x,y,w,h;};

class MainWindow:public QMainWindow{
    Q_OBJECT
public:
    explicit MainWindow(QWidget*p=nullptr):QMainWindow(p){
        setWindowTitle("工业读码识别系统 (C++ Qt6)");
        resize(1280,800);
        setStyleSheet(QSS);
        setAcceptDrops(true);

        // ── Title Bar ──
        auto*titleLabel=new QLabel("  工业读码识别系统 V2.0");
        titleLabel->setFixedHeight(36);
        titleLabel->setStyleSheet("background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #0c1e3e,stop:0.5 #1a3a6b,stop:1 #2563eb);color:white;font-weight:bold;font-size:15px;padding-left:10px;");

        // ── Toolbar (QFrame + QPushButton, NOT QToolBar) ──
        auto*toolbarFrame = new QFrame;
        toolbarFrame->setFixedHeight(44);
        toolbarFrame->setStyleSheet("QFrame{background:#FFFFFF;border-bottom:1px solid #E4E7EC;}");
        auto*toolLayout = new QHBoxLayout(toolbarFrame);
        toolLayout->setContentsMargins(8, 4, 8, 4);
        toolLayout->setSpacing(6);

        // Primary button - 打开图片
        auto*btnOpen = new QPushButton("📷 打开图片");
        btnOpen->setCursor(Qt::PointingHandCursor);
        btnOpen->setStyleSheet("QPushButton{background:#0066CC;color:white;border:none;border-radius:4px;padding:6px 16px;font-size:13px;font-weight:bold;} QPushButton:hover{background:#0052B0;}");

        // Secondary buttons
        auto makeSecondary = [](const QString& text) {
            auto* btn = new QPushButton(text);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setStyleSheet("QPushButton{background:transparent;border:1px solid #D0D5DD;color:#1A1A2E;border-radius:4px;padding:6px 14px;font-size:13px;} QPushButton:hover{background:#F0F4FF;border-color:#0066CC;color:#0066CC;}");
            return btn;
        };
        auto*btnFolder = makeSecondary("📁 批量文件夹");
        auto*btnExport = makeSecondary("📄 导出CSV");
        auto*btnClear  = makeSecondary("🗑 清空");

        // OCR toggle
        m_btnOcr = new QPushButton("🔍 OCR开关");
        m_btnOcr->setCheckable(true);
        m_btnOcr->setChecked(true);
        m_btnOcr->setCursor(Qt::PointingHandCursor);
        m_btnOcr->setStyleSheet(
            "QPushButton{background:#E0F0FF;border:1px solid #0066CC;color:#0066CC;border-radius:4px;padding:6px 14px;font-size:13px;font-weight:bold;} "
            "QPushButton:checked{background:#0066CC;color:white;border:1px solid #0066CC;} "
            "QPushButton:hover:!checked{background:#F0F4FF;}");

        auto makeSeparator = []() {
            auto* s = new QFrame;
            s->setFixedWidth(1);
            s->setFixedHeight(24);
            s->setStyleSheet("background:#E4E7EC;");
            return s;
        };

        toolLayout->addWidget(btnOpen);
        toolLayout->addSpacing(4);
        toolLayout->addWidget(btnFolder);
        toolLayout->addWidget(makeSeparator());
        toolLayout->addWidget(m_btnOcr);
        toolLayout->addWidget(makeSeparator());
        toolLayout->addWidget(btnExport);
        toolLayout->addWidget(btnClear);
        toolLayout->addStretch();

        // Connect buttons
        connect(btnOpen, &QPushButton::clicked, this, [this]{
            QString p=QFileDialog::getOpenFileName(this,"选择图片","","图片 (*.png *.jpg *.bmp);;全部 (*)");
            if(!p.isEmpty())process(QStringList()<<p);});
        connect(btnFolder, &QPushButton::clicked, this, [this]{
            QString d=QFileDialog::getExistingDirectory(this,"选择文件夹");
            if(d.isEmpty())return;
            QDir dir(d);auto files=dir.entryList({"*.png","*.jpg","*.bmp"},QDir::Files);
            QStringList ps;for(const auto&f:files)ps<<dir.filePath(f);
            if(!ps.isEmpty())process(ps);});
        connect(m_btnOcr, &QPushButton::toggled, this, [this](bool c){m_ocr=c;});
        connect(btnExport, &QPushButton::clicked, this, [this]{exportCsv();});
        connect(btnClear, &QPushButton::clicked, this, [this]{clearAll();});

        // ── Image Area ──
        m_imageLabel=new QLabel;m_imageLabel->setAlignment(Qt::AlignCenter);
        m_imageLabel->setMinimumSize(400,300);
        m_imageLabel->setStyleSheet("color:#999;font-size:16px;background:#F0F0F2;border:2px dashed #D0D5DD;border-radius:8px;margin:8px;");
        m_imageLabel->setText("将图片拖拽到此处\n支持 PNG / JPG / BMP");
        m_imageLabel->setAcceptDrops(false);
        auto*scroll=new QScrollArea;scroll->setWidget(m_imageLabel);scroll->setWidgetResizable(true);
        scroll->setStyleSheet("QScrollArea{border:none;background:#F0F0F2;}");

        // Legend (item 7)
        m_legend = new QLabel(m_imageLabel);
        m_legend->setText("■ 条码/QR  ■ 文字OCR");
        m_legend->setStyleSheet("background:rgba(255,255,255,220);padding:4px 10px;border-radius:4px;font-size:11px;color:#333;");
        m_legend->hide();

        // ── Right Panel with Tabs (item 4) ──
        m_tabWidget = new QTabWidget;
        m_tabWidget->setStyleSheet("");

        // Tab 1: Results table
        auto*tabResults = new QWidget;
        auto*rl = new QVBoxLayout(tabResults);
        rl->setContentsMargins(0, 0, 0, 0);
        rl->setSpacing(0);
        m_table=new QTableWidget;m_table->setColumnCount(5);
        m_table->setHorizontalHeaderLabels({"序号","类型","内容","置信度","位置"});
        m_table->horizontalHeader()->setSectionResizeMode(2,QHeaderView::Stretch);
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
        m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
        m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
        m_table->setColumnWidth(0, 50);
        m_table->setColumnWidth(3, 70);
        m_table->setColumnWidth(4, 110);
        m_table->verticalHeader()->setDefaultSectionSize(36);
        m_table->verticalHeader()->setVisible(false);
        m_table->setShowGrid(false);
        m_table->setAlternatingRowColors(false);
        m_table->setItemDelegateForColumn(1, new TypeDelegate(this));
        rl->addWidget(m_table);
        m_tabWidget->addTab(tabResults, "检测结果");

        // Tab 2: Log
        m_log=new QTextEdit;m_log->setReadOnly(true);
        m_tabWidget->addTab(m_log, "日志");

        // ── Splitter ──
        auto*split=new QSplitter;
        split->addWidget(scroll);split->addWidget(m_tabWidget);
        split->setStretchFactor(0,3);split->setStretchFactor(1,2);

        // ── Central Widget ──
        auto*central=new QWidget;
        auto*mainLayout=new QVBoxLayout(central);
        mainLayout->setContentsMargins(0,0,0,0);
        mainLayout->setSpacing(0);
        mainLayout->addWidget(titleLabel);
        mainLayout->addWidget(toolbarFrame);
        mainLayout->addWidget(split,1);

        // Hide QMainWindow's native toolbar area
        QList<QToolBar*>tbs=findChildren<QToolBar*>();
        for(auto*t:tbs)t->hide();
        setCentralWidget(central);

        // ── Status Bar (item 6: monospace font) ──
        m_lFile=new QLabel("无文件");m_lStat=new QLabel("就绪");m_lInfo=new QLabel("");
        m_lInfo->setStyleSheet("font-family:Monaco,Consolas,Courier,monospace;font-size:12px;");
        statusBar()->addWidget(m_lFile);statusBar()->addWidget(m_lStat);
        statusBar()->addPermanentWidget(m_lInfo);

        log("系统就绪。");
    }

    void loadAndProcess(const QString&path){process(QStringList()<<path);}

protected:
    void dragEnterEvent(QDragEnterEvent* e) override {
        if (e->mimeData()->hasUrls()) e->acceptProposedAction();
    }
    void dropEvent(QDropEvent* e) override {
        QStringList files;
        for (const auto& url : e->mimeData()->urls()) {
            QString p = url.toLocalFile();
            if (p.endsWith(".png", Qt::CaseInsensitive) || p.endsWith(".jpg", Qt::CaseInsensitive) || p.endsWith(".bmp", Qt::CaseInsensitive))
                files << p;
        }
        if (!files.isEmpty()) process(files);
    }
    void resizeEvent(QResizeEvent* e) override {
        QMainWindow::resizeEvent(e);
        if (m_legend && m_legend->isVisible()) {
            m_legend->move(m_imageLabel->width() - m_legend->width() - 12, 12);
            m_legend->raise();
        }
    }

private:
    QLabel*m_imageLabel{};QTableWidget*m_table{};QTextEdit*m_log{};
    QPushButton*m_btnOcr{};
    QLabel*m_lFile{},*m_lStat{},*m_lInfo{};
    QLabel*m_legend{};
    QTabWidget*m_tabWidget{};
    bool m_ocr=true;QList<Result>m_all;
    QString m_currentFile;int m_total=0,m_success=0;QElapsedTimer m_timer;

    void log(const QString&msg){m_log->append(QString("[%1] %2").arg(QDateTime::currentDateTime().toString("HH:mm:ss"),msg));}

    void updateTabCount(){
        int n = m_table->rowCount();
        m_tabWidget->setTabText(0, QString("检测结果 (%1项)").arg(n));
    }

    // Draw dashed rectangle helper
    void drawDashedRect(cv::Mat& img, cv::Point p1, cv::Point p2, const cv::Scalar& color, int thickness) {
        int dashLen = 8;
        int gapLen = 4;
        // Top edge
        for (int x = p1.x; x < p2.x; x += dashLen + gapLen) {
            cv::line(img, cv::Point(x, p1.y), cv::Point(std::min(x + dashLen, p2.x), p1.y), color, thickness);
        }
        // Bottom edge
        for (int x = p1.x; x < p2.x; x += dashLen + gapLen) {
            cv::line(img, cv::Point(x, p2.y), cv::Point(std::min(x + dashLen, p2.x), p2.y), color, thickness);
        }
        // Left edge
        for (int y = p1.y; y < p2.y; y += dashLen + gapLen) {
            cv::line(img, cv::Point(p1.x, y), cv::Point(p1.x, std::min(y + dashLen, p2.y)), color, thickness);
        }
        // Right edge
        for (int y = p1.y; y < p2.y; y += dashLen + gapLen) {
            cv::line(img, cv::Point(p2.x, y), cv::Point(p2.x, std::min(y + dashLen, p2.y)), color, thickness);
        }
    }

    void process(const QStringList&files){
        clearAll();m_total=files.size();m_success=0;m_timer.start();
        for(int i=0;i<files.size();i++){
            m_lStat->setText(QString("处理中 %1/%2").arg(i+1).arg(files.size()));
            cv::Mat img=cv::imread(files[i].toStdString());
            if(img.empty()){log("无法读取: "+files[i]);continue;}
            cv::Mat ann=img.clone();QList<Result>results;int idx=1;
            try{ReaderOptions opts;opts.setFormats(BarcodeFormat::All);opts.setTryHarder(true);opts.setTryRotate(true);
                ImageView v(img.data,img.cols,img.rows,ImageFormat::BGR,(int)img.step);
                auto bcs=ReadBarcodes(v,opts);
                for(const auto&bc:bcs){Result r;r.idx=idx++;
                    r.type=(bc.format()==BarcodeFormat::QRCode)?"QR_CODE":"BARCODE";
                    r.content=QString::fromStdString(bc.text());
                    auto pos=bc.position();int x0=99999,y0=99999,x1=0,y1=0;
                    for(int k=0;k<4;k++){x0=std::min(x0,(int)pos[k].x);y0=std::min(y0,(int)pos[k].y);x1=std::max(x1,(int)pos[k].x);y1=std::max(y1,(int)pos[k].y);}
                    r.x=x0;r.y=y0;r.w=x1-x0;r.h=y1-y0;r.conf=0.95;results.append(r);
                    cv::Point pts[4];for(int k=0;k<4;k++)pts[k]=cv::Point(pos[k].x,pos[k].y);
                    cv::polylines(ann,std::vector<cv::Point>(pts,pts+4),true,cv::Scalar(0,130,204),3);
                    // Label background
                    cv::rectangle(ann,cv::Point(x0,y0-22),cv::Point(x0+r.type.length()*9,y0),cv::Scalar(0,130,204),-1);
                    cv::putText(ann,r.type.toStdString(),cv::Point(x0+3,y0-7),cv::FONT_HERSHEY_SIMPLEX,0.5,cv::Scalar(255,255,255),1);
                    // Item 9: confidence label
                    cv::putText(ann, QString::number(r.conf*100,'f',0).toStdString()+"%", cv::Point(x0+3, y0+r.h+14), cv::FONT_HERSHEY_SIMPLEX, 0.4, cv::Scalar(0,130,204), 1);
                }}catch(...){}
            if(m_ocr){try{tesseract::TessBaseAPI t;
                if(t.Init("/opt/homebrew/share/tessdata","eng")==0){
                    cv::Mat gray;cv::cvtColor(img,gray,cv::COLOR_BGR2GRAY);
                    for(const auto&r:results)if(r.type!="OCR_TEXT")cv::rectangle(gray,cv::Point(r.x-5,r.y-5),cv::Point(r.x+r.w+5,r.y+r.h+5),cv::Scalar(255),-1);
                    t.SetImage(gray.data,gray.cols,gray.rows,1,(int)gray.step);t.Recognize(0);
                    auto*ri=t.GetIterator();
                    if(ri){do{char*txt=ri->GetUTF8Text(tesseract::RIL_TEXTLINE);float conf=ri->Confidence(tesseract::RIL_TEXTLINE);
                        int x,y,w,h;ri->BoundingBox(tesseract::RIL_TEXTLINE,&x,&y,&w,&h);h=h-y;w=w-x;
                        if(txt&&strlen(txt)>2&&conf>50){Result r;r.idx=idx++;r.type="OCR_TEXT";r.content=QString::fromUtf8(txt);
                            r.conf=conf/100.0;r.x=x;r.y=y;r.w=w;r.h=h;results.append(r);
                            // Item 10: confidence color coding for OCR
                            cv::Scalar ocrColor;
                            int ocrThick;
                            if (r.conf > 0.9) { ocrColor = cv::Scalar(0,200,0); ocrThick = 3; }
                            else if (r.conf > 0.8) { ocrColor = cv::Scalar(0,200,0); ocrThick = 2; drawDashedRect(ann, cv::Point(x,y), cv::Point(x+w,y+h), ocrColor, 1); }
                            else { ocrColor = cv::Scalar(0,0,255); ocrThick = 2; drawDashedRect(ann, cv::Point(x,y), cv::Point(x+w,y+h), ocrColor, 1); }
                            if (r.conf > 0.8) {
                                cv::rectangle(ann,cv::Point(x,y),cv::Point(x+w,y+h),ocrColor,ocrThick);
                            }
                            cv::rectangle(ann,cv::Point(x,y-16),cv::Point(x+strlen(txt)*11,y),cv::Scalar(0,200,0),-1);
                            cv::putText(ann,txt,cv::Point(x+2,y-4),cv::FONT_HERSHEY_SIMPLEX,0.4,cv::Scalar(255,255,255),1);
                            // Item 9: confidence label for OCR
                            cv::putText(ann, QString::number(r.conf*100,'f',0).toStdString()+"%", cv::Point(x+3, y+h+14), cv::FONT_HERSHEY_SIMPLEX, 0.4, ocrColor, 1);
                            delete[]txt;}else if(txt){delete[]txt;}
                    }while(ri->Next(tesseract::RIL_TEXTLINE));delete ri;}t.End();}}catch(...){}}
            m_currentFile=files[i];m_lFile->setText(QFileInfo(files[i]).fileName());
            cv::Mat rgb;cv::cvtColor(ann,rgb,cv::COLOR_BGR2RGB);
            QImage qimg(rgb.data,rgb.cols,rgb.rows,(int)rgb.step,QImage::Format_RGB888);
            QPixmap pix=QPixmap::fromImage(qimg.copy());
            // Update image display
            if(m_total<=1||i==files.size()-1){
                if(!pix.isNull()){
                    m_imageLabel->setStyleSheet("background:#F0F0F2;margin:8px;");
                    m_imageLabel->setPixmap(QPixmap());
                    m_imageLabel->setPixmap(pix.scaled(m_imageLabel->size(),Qt::KeepAspectRatio,Qt::SmoothTransformation));
                    // Show legend
                    m_legend->show();
                    m_legend->move(m_imageLabel->width() - m_legend->width() - 12, 12);
                    m_legend->raise();
                }
            } else {
                m_imageLabel->setPixmap(QPixmap());
                m_imageLabel->setText(QString("处理中... %1/%2\n%3").arg(i+1).arg(files.size()).arg(QFileInfo(files[i]).fileName()));
            }
            for(const auto&r:results)addRow(r);
            if(!results.isEmpty())m_success++;
            log(QString("[%1] -> %2 items").arg(QFileInfo(files[i]).fileName()).arg(results.size()));
            QApplication::processEvents();
        }
        double elapsed=m_timer.elapsed()/1000.0;m_lStat->setText("完成");
        double rate=m_total>0?(double)m_success/m_total*100:0;
        m_lInfo->setText(QString("总计:%1 成功:%2 识别率:%3% 耗时:%4s").arg(m_total).arg(m_success).arg(rate,0,'f',1).arg(elapsed,0,'f',2));
        log(QString("Done: %1 files, %2 OK, rate %3%, %4s").arg(m_total).arg(m_success).arg(rate,0,'f',1).arg(elapsed,0,'f',2));
        updateTabCount();
    }
    void addRow(const Result&r){
        m_all.append(r);int row=m_table->rowCount();m_table->insertRow(row);
        m_table->setItem(row,0,new QTableWidgetItem(QString::number(r.idx)));
        m_table->setItem(row,1,new QTableWidgetItem(r.type));
        m_table->setItem(row,2,new QTableWidgetItem(r.content));
        m_table->setItem(row,3,new QTableWidgetItem(QString::number(r.conf,'f',2)));
        m_table->setItem(row,4,new QTableWidgetItem(QString("(%1,%2) %3x%4").arg(r.x).arg(r.y).arg(r.w).arg(r.h)));
        // Tooltip for content column
        m_table->item(row, 2)->setToolTip(r.content);
        // Alignment
        m_table->item(row,0)->setTextAlignment(Qt::AlignCenter);
        m_table->item(row,3)->setTextAlignment(Qt::AlignCenter);
        m_table->item(row,4)->setTextAlignment(Qt::AlignCenter);
        m_table->scrollToBottom();
        updateTabCount();
    }
    void exportCsv(){if(m_all.isEmpty())return;
        QString p=QFileDialog::getSaveFileName(this,"导出CSV","","CSV (*.csv)");if(p.isEmpty())return;
        QFile f(p);if(f.open(QIODevice::WriteOnly|QIODevice::Text)){QTextStream ts(&f);ts.setEncoding(QStringConverter::Utf8);
            ts<<"\xEF\xBB\xBF"<<"idx,type,content,conf,x,y,w,h\n";
            for(const auto&r:m_all)ts<<r.idx<<","<<r.type<<","<<r.content<<","<<QString::number(r.conf,'f',4)<<","<<r.x<<","<<r.y<<","<<r.w<<","<<r.h<<"\n";
            f.close();log("已导出: "+p);}}
    void clearAll(){
        m_table->setRowCount(0);m_all.clear();
        m_imageLabel->clear();
        m_imageLabel->setStyleSheet("color:#999;font-size:16px;background:#F0F0F2;border:2px dashed #D0D5DD;border-radius:8px;margin:8px;");
        m_imageLabel->setText("将图片拖拽到此处\n支持 PNG / JPG / BMP");
        m_legend->hide();
        m_lFile->setText("无文件");m_lStat->setText("就绪");m_lInfo->setText("");
        log("已清空。");
        updateTabCount();
    }
};

int main(int argc,char*argv[]){
    QApplication app(argc,argv);app.setStyleSheet(QSS);
    MainWindow w;w.show();
    bool screenshot=false;QString imgPath;
    for(int i=1;i<argc;i++){QString a(argv[i]);if(a=="--screenshot")screenshot=true;else if(!a.startsWith("-"))imgPath=a;}
    if(!imgPath.isEmpty())QTimer::singleShot(1000,[&w,&imgPath](){w.loadAndProcess(imgPath);});
    if(screenshot)QTimer::singleShot(6000,[&w,&app](){
        QPixmap pix=w.grab();
        pix.save("/tmp/cpp_screenshot.png");
        app.quit();
    });
    return app.exec();
}
#include "barcode_ocr_system.moc"
