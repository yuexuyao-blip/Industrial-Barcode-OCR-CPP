#ifndef IMAGE_IO_H
#define IMAGE_IO_H

#include <QString>
#include <opencv2/core.hpp>

// 用 Qt 解码图片为 OpenCV BGR Mat。
// 好处：不依赖 opencv_imgcodecs（避免 openexr/png 等额外依赖，利于打包），
// 且对中文/Unicode 路径更稳健。
class ImageIo {
public:
    static cv::Mat loadBgr(const QString& path);
};

#endif // IMAGE_IO_H
