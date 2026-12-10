#!/usr/bin/env bash
# TeleDesk Linux 客户端 Docker 一键打包脚本（在装有 Docker 的任意 Linux/macOS 上运行）
# 使用官方 CI 同款构建镜像，保证环境一致
# 用法: ./package-linux.sh <版本号> [amd64|arm64]
# 示例: ./package-linux.sh 1.7.2-20261210 amd64
set -euo pipefail

VERSION="${1:?用法: $0 <版本号> [amd64|arm64]，例如 $0 1.7.2-20261210 amd64}"
ARCH="${2:-amd64}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

# CI 同款构建镜像（注意：上游改名后镜像仍在 crossdesk 命名空间下）
IMAGE="crossdesk/ubuntu20.04:buildenv-cuda12.6.3-gcc10-cmake3.31.6-pipewire0.3.48-xmake3.0.9-rust1.92.0"
DOCKER_PLATFORM="linux/${ARCH}"
CONTAINER_NAME="teledesk-pkg-${ARCH}"

echo "==> 项目目录: $PROJECT_ROOT"
echo "==> 版本: v${VERSION}  架构: ${ARCH}"
echo "==> 构建镜像: $IMAGE"

# ---------- 1. 拉取镜像 ----------
docker pull --platform "$DOCKER_PLATFORM" "$IMAGE"

# ---------- 2. 准备容器（源码用 tar 复制进容器，避免挂载大小写不敏感文件系统） ----------
docker rm -f "$CONTAINER_NAME" >/dev/null 2>&1 || true
docker run -d --name "$CONTAINER_NAME" --platform "$DOCKER_PLATFORM" \
    -e LEGAL_VERSION="v${VERSION}" \
    "$IMAGE" sleep infinity

echo "==> 复制源码进容器"
tar -C "$PROJECT_ROOT" --exclude build --exclude .git --exclude .xmake -cf - . \
    | docker exec -i "$CONTAINER_NAME" bash -c "mkdir -p /src && tar -C /src -xf -"

# ---------- 3. 容器内构建 + 打包（与官方 CI build-linux job 完全一致） ----------
echo "==> 开始构建（首次需下载依赖，约 20-60 分钟）"
docker exec "$CONTAINER_NAME" bash -euxo pipefail -c '
    cd /src
    export XMAKE_GLOBALDIR=/data
    xmake repo -u
    xmake f -v --TELEDESK_VERSION="${LEGAL_VERSION}" --USE_CUDA=true --USE_WAYLAND=true \
        --cc=gcc-10 --cxx=g++-10 --root -y
    xmake b -vy --root teledesk
    PKG="/src/apps/desktop/scripts/linux/pkg_'"${ARCH}"'.sh"
    chmod +x "$PKG"
    "$PKG" "${LEGAL_VERSION}"
    ls -la /src/*.tar.gz /src/*.deb 2>/dev/null || true
'

# ---------- 4. 拷出产物 ----------
mkdir -p "$PROJECT_ROOT/release"
for f in $(docker exec "$CONTAINER_NAME" bash -c 'ls /src/teledesk-* 2>/dev/null'); do
    echo "==> 拷出: $f"
    docker cp "$CONTAINER_NAME:$f" "$PROJECT_ROOT/release/"
done
docker rm -f "$CONTAINER_NAME" >/dev/null
echo "==> 完成。产物在 $PROJECT_ROOT/release/"
ls -lh "$PROJECT_ROOT/release/" || true
