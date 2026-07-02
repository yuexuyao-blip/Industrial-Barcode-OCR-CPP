#ifndef TITLEBAR_H
#define TITLEBAR_H

#include <QObject>
#include <QLabel>

class TitleBar : public QLabel {
    Q_OBJECT
public:
    explicit TitleBar(QWidget* parent = nullptr);
};

#endif // TITLEBAR_H
