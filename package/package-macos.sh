#!/usr/bin/env bash
# TeleDesk macOS 客户端一键打包脚本（在 macOS 上运行）
# 用法: ./package-macos.sh <版本号> [arm64|x64]
# 示例: ./package-macos.sh 1.7.2-20261210 arm64
set -euo pipefail

VERSION="${1:?用法: $0 <版本号> [arm64|x64]，例如 $0 1.7.2-20261210 arm64}"
ARCH="${2:-arm64}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

echo "==> 项目目录: $PROJECT_ROOT"
echo "==> 版本: v${VERSION}  架构: ${ARCH}"

# ---------- 1. 检查/安装 brew 依赖 ----------
if ! command -v brew >/dev/null 2>&1; then
    echo "错误: 未安装 Homebrew，请先安装" >&2
    exit 1
fi
for dep in gettext glib pkg-config xmake; do
    brew list "$dep" >/dev/null 2>&1 || {
        echo "==> 安装 brew 依赖: $dep"
        brew install "$dep"
    }
done

# ---------- 2. 工具链环境（使用完整 Xcode，避免 CommandLineTools 链接器不兼容新 SDK） ----------
if [[ -d /Applications/Xcode.app ]]; then
    export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
fi
export MACOSX_DEPLOYMENT_TARGET="${MACOSX_DEPLOYMENT_TARGET:-14.0}"
export PATH="/opt/homebrew/opt/gettext/bin:/opt/homebrew/opt/glib/bin:$PATH"
export PKG_CONFIG_PATH="/opt/homebrew/opt/gettext/lib/pkgconfig:/opt/homebrew/opt/glib/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"

# ---------- 3. 配置并构建 ----------
cd "$PROJECT_ROOT"
echo "==> xmake 配置 (minver=${MACOSX_DEPLOYMENT_TARGET})"
xmake f -c --target_minver="${MACOSX_DEPLOYMENT_TARGET}" \
    --TELEDESK_VERSION="v${VERSION}" \
    --USE_CUDA=false -vyD

echo "==> xmake 构建 teledesk (${ARCH})"
if [[ "$ARCH" == "x64" ]]; then
    xmake f -a x86_64 --root -y >/dev/null
fi
xmake b -vyj"$(sysctl -n hw.ncpu)" --root teledesk

# ---------- 4. 调用官方打包脚本（构建 TeleDesk.app + .pkg） ----------
PKG_SCRIPT="$PROJECT_ROOT/apps/desktop/scripts/macos/pkg_${ARCH}.sh"
[[ -f "$PKG_SCRIPT" ]] || { echo "错误: 找不到 $PKG_SCRIPT" >&2; exit 1; }
chmod +x "$PKG_SCRIPT"
echo "==> 打包 .pkg"
"$PKG_SCRIPT" "v${VERSION}"
PKG_FILE="$PROJECT_ROOT/teledesk-macos-${ARCH}-v${VERSION}.pkg"
[[ -f "$PKG_FILE" ]] || { echo "错误: 未生成 $PKG_FILE" >&2; exit 1; }
echo "==> 已产出: $PKG_FILE"

# ---------- 5. 制作 .dmg（从构建出的 TeleDesk.app） ----------
APP_PATH="$(find "$PROJECT_ROOT/build/macosx" -type d -name 'TeleDesk.app' -print -quit)"
if [[ -n "$APP_PATH" ]]; then
    DMG_FILE="$PROJECT_ROOT/teledesk-macos-${ARCH}-v${VERSION}.dmg"
    echo "==> 制作 .dmg: $APP_PATH"
    rm -f "$DMG_FILE"
    hdiutil create -volname "TeleDesk" \
        -srcfolder "$APP_PATH" \
        -ov -format UDZO "$DMG_FILE"
    echo "==> 已产出: $DMG_FILE"
else
    echo "警告: 未找到 TeleDesk.app，跳过 dmg" >&2
fi
