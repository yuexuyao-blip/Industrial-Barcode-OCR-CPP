cmake_minimum_required(VERSION 3.16)
project(BarcodeOCRSystemV2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# ─── Qt6 ───
find_package(Qt6 REQUIRED COMPONENTS Widgets)

# ─── OpenCV ───
find_package(OpenCV REQUIRED)

# ─── ZXing ───
find_package(ZXing REQUIRED)

# ─── Tesseract ───
find_package(PkgConfig REQUIRED)
pkg_check_modules(TESSERAP REQUIRED tesseract IMPORTED_TARGET)

# ─── Sources ───
set(SOURCES
    main.cpp
    src/ui/MainWindow.cpp
    src/ui/TitleBar.cpp
    src/ui/TypeDelegate.cpp
    src/core/Detector.cpp
    src/core/OcrEngine.cpp
    src/core/ImageAnnotator.cpp
    src/utils/CsvExporter.cpp
    src/utils/AppConfig.cpp
    src/utils/ImageIo.cpp
)

set(HEADERS
    src/ui/MainWindow.h
    src/ui/TitleBar.h
    src/ui/TypeDelegate.h
    src/core/DetectionResult.h
    src/core/Detector.h
    src/core/OcrEngine.h
    src/core/ImageAnnotator.h
    src/utils/Config.h
    src/utils/CsvExporter.h
    src/utils/AppConfig.h
    src/utils/ImageIo.h
)

add_executable(barcode_ocr_v2 ${SOURCES} ${HEADERS})

# ─── macOS .app 打包（仅打包时开启，不影响日常裸可执行构建）───
option(MAC_BUNDLE "Build as macOS .app bundle" OFF)
if(MAC_BUNDLE AND APPLE)
    set_target_properties(barcode_ocr_v2 PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "BarcodeOCR"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.bigc.barcodeocr"
        MACOSX_BUNDLE_BUNDLE_VERSION "2.0"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "2.0"
    )
endif()

target_include_directories(barcode_ocr_v2 PRIVATE
    ${CMAKE_SOURCE_DIR}
    src
    src/ui
    src/core
    src/utils
    ${OpenCV_INCLUDE_DIRS}
)

# 只链接实际用到的 OpenCV 模块（imread/cvtColor/rectangle），
# 避免引入 dnn/videoio/gapi 等模块及其庞大依赖(protobuf/ffmpeg/openvino)，
# 既精简体积，也让 macOS 打包能干净自包含。
target_link_libraries(barcode_ocr_v2 PRIVATE
    Qt6::Widgets
    opencv_core opencv_imgproc
    ZXing::ZXing
    PkgConfig::TESSERAP
)

# ─── Install ───
install(TARGETS barcode_ocr_v2 DESTINATION bin)
