#!/usr/bin/env bash
# macOS 打包脚本：构建自包含 .app（捆绑 Qt/OpenCV/ZXing/Tesseract 与 tessdata 语言包）
#
# 用法:
#   scripts/package_mac.sh                 # 默认 eng 语言，输出 build_pkg/barcode_ocr_v2.app
#   OCR_LANGS="eng chi_sim" scripts/package_mac.sh   # 捆绑多语言
#   MAKE_DMG=1 scripts/package_mac.sh      # 额外生成 dmg
#
# 依赖: cmake、Qt6 的 macdeployqt、Homebrew 安装的 opencv/zxing/tesseract
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build_pkg"
APP="$BUILD/barcode_ocr_v2.app"
TESSDATA_SRC="${TESSDATA_SRC:-/opt/homebrew/share/tessdata}"
LANGS="${OCR_LANGS:-eng}"

# 强制所有依赖来自 Homebrew，避免 /usr/local 或 Anaconda 的旧库混入
# （否则 macdeployqt 无法解析 rpath，打出的 .app 不自包含）
HB="${HOMEBREW_PREFIX:-/opt/homebrew}"
QMAKE="$HB/opt/qt/bin/qmake6"
[ -x "$QMAKE" ] || QMAKE="$(command -v qmake6 || command -v qmake)"
QT_PREFIX="$("$QMAKE" -query QT_INSTALL_PREFIX)"
QT_BINS="$("$QMAKE" -query QT_INSTALL_BINS)"
echo "    使用 Qt: $QT_PREFIX"
echo "    使用 Homebrew 依赖: $HB"

export PKG_CONFIG_PATH="$HB/opt/tesseract/lib/pkgconfig:${PKG_CONFIG_PATH:-}"

echo "==> [1/4] 配置并构建 .app (Release)"
rm -rf "$BUILD"   # 干净配置，避免沿用旧的依赖缓存
cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DMAC_BUNDLE=ON \
      -DCMAKE_PREFIX_PATH="$QT_PREFIX;$HB" \
      -DOpenCV_DIR="$HB/opt/opencv/lib/cmake/opencv4" \
      -DZXing_DIR="$HB/opt/zxing-cpp/lib/cmake/ZXing" >/dev/null
cmake --build "$BUILD" --config Release -j

echo "==> [2/4] 捆绑 tessdata 语言包: $LANGS"
RES="$APP/Contents/Resources/tessdata"
mkdir -p "$RES"
for l in $LANGS; do
    if [ -f "$TESSDATA_SRC/$l.traineddata" ]; then
        cp "$TESSDATA_SRC/$l.traineddata" "$RES/"
        echo "    + $l.traineddata"
    else
        echo "    ! 缺少语言包: $TESSDATA_SRC/$l.traineddata"
    fi
done

echo "==> [3/4] macdeployqt 拷贝并修正依赖库"
MACDEPLOYQT="$QT_BINS/macdeployqt"
DMG_FLAG=""
[ "${MAKE_DMG:-0}" = "1" ] && DMG_FLAG="-dmg"
"$MACDEPLOYQT" "$APP" -verbose=1 $DMG_FLAG

echo "==> [4/4] 完成"
echo "产物: $APP"
[ "${MAKE_DMG:-0}" = "1" ] && echo "镜像: ${APP%.app}.dmg"
echo
echo "提示: 请在一台未安装 Homebrew 库的 Mac 上验证可独立运行。"
echo "      若 macOS 拦截未签名应用，需自行处理代码签名/公证。"
