# Industrial Barcode & OCR System — C++ Qt6

工业产品级读码识别系统，支持QR码/一维码/DataMatrix/OCR文字识别。

## 功能

### 条码检测
- QR Code（二维码）
- Code128 / Code39 / EAN13（一维条码）
- DataMatrix（DM码）

### OCR文字识别
- Tesseract OCR引擎
- 产品序列号/日期/批次号提取
- 置信度颜色编码（>90%绿色 / 80-90%黄色 / <80%红色）

### 界面特性
- 蓝色渐变标题栏
- 工具栏主次按钮分级
- 表格色条Badge（QR蓝 / 条码橙 / OCR绿）
- Tab标签页（结果 / 日志）
- 操作缓存（缩略图历史回溯）
- 坐标追踪（鼠标XY + BGR值）
- 拖拽文件打开
- CSV导出

## 截图

![多码识别](screenshots/multi_codes.png)
![OCR识别](screenshots/ocr_text.png)

## 编译运行

```bash
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qt/lib/cmake"
make -j4
./IndustrialBarcodeOCR
```

### 依赖
- Qt6 (Widgets)
- OpenCV 4.x
- ZXing-cpp
- Tesseract OCR
- libdmtx (DataMatrix)

### macOS安装依赖
```bash
brew install qt opencv zxing-cpp tesseract libdmtx
```

## 项目结构

```
├── CMakeLists.txt
├── src/
│   ├── ui/          # MainWindow, TitleBar, ImageViewer, FuncPanel, ParamPanel, HistoryPanel
│   ├── core/        # Algorithms, Emphasize, ImageProcessor
│   └── utils/       # Config, CsvExporter
└── test_images/     # 测试图片
```

## 测试覆盖（12项全通过）

| 测试项 | 结果 |
|--------|------|
| QR码（正面/旋转30°/高斯模糊） | ✅ |
| Code128 / Code39 / EAN13 | ✅ |
| DataMatrix | ✅ |
| OCR（3行文字 / 低对比度） | ✅ |
| 多码同图（QR + 条码 + 3行文字） | ✅ |
| 空白图边界测试 | ✅ |

## 技术栈
C++ Qt6 + OpenCV + ZXing + Tesseract + libdmtx

## License
MIT
