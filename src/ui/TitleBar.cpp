#include "TitleBar.h"
#include "../utils/Config.h"

TitleBar::TitleBar(QWidget* parent)
    : QLabel(parent)
{
    setText(QString("  ") + APP_NAME + " " + APP_VERSION);
    setFixedHeight(36);
    setStyleSheet(
        "background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
        "stop:0 #0c1e3e,stop:0.5 #1a3a6b,stop:1 #2563eb);"
        "color:white;font-weight:bold;font-size:15px;padding-left:10px;"
    );
}
