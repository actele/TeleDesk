#!/usr/bin/env bash
# TeleDesk Server (x86 Ubuntu) Docker 一键打包脚本
# 用法: ./package-server.sh <版本号>
# 示例: ./package-server.sh 1.1.48
set -euo pipefail

VERSION="${1:?用法: $0 <版本号>，例如 $0 1.1.48}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SERVER_ROOT="$(cd "$SCRIPT_DIR/../teledesk-server" 2>/dev/null && pwd)" \
  || SERVER_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
CONTAINER_NAME="teledesk-server-pkg"

echo "==> 服务端源码目录: $SERVER_ROOT"
echo "==> 版本: v${VERSION}"

docker rm -f "$CONTAINER_NAME" >/dev/null 2>&1 || true

# 用 CI 同款 ubuntu:22.04 环境构建 x86-64 二进制
docker run -d --name "$CONTAINER_NAME" --platform linux/amd64 ubuntu:22.04 sleep infinity

echo "==> 安装构建依赖"
docker exec "$CONTAINER_NAME" bash -euxo pipefail -c '
    export DEBIAN_FRONTEND=noninteractive
    apt-get update -qq
    apt-get install -y -qq --no-install-recommends \
        ca-certificates gnupg software-properties-common git curl unzip build-essential python3
    add-apt-repository -y ppa:xmake-io/xmake >/dev/null 2>&1
    apt-get update -qq
    apt-get install -y -qq --no-install-recommends xmake
'

echo "==> 复制源码"
tar -C "$SERVER_ROOT" --exclude build --exclude .git --exclude .xmake --exclude dist -cf - . \
  | docker exec -i "$CONTAINER_NAME" bash -c "mkdir -p /src && tar -C /src -xf -"

echo "==> 构建（与官方 CI 一致）"
docker exec "$CONTAINER_NAME" bash -euxo pipefail -c '
    cd /src
    XMAKE_ROOT=y xmake f -m release --root -y
    XMAKE_ROOT=y xmake b --root -vy teledesk_server
    BINARY=$(find /src/build -type f -path "*/release/teledesk_server" | head -n1)
    test -n "$BINARY"
    mkdir -p /src/dist
    cp "$BINARY" /src/dist/teledesk_server-linux-amd64
    echo BUILD_OK
'

mkdir -p "$SERVER_ROOT/dist"
docker cp "$CONTAINER_NAME:/src/dist/teledesk_server-linux-amd64" \
  "$SERVER_ROOT/dist/teledesk_server-linux-amd64"
docker rm -f "$CONTAINER_NAME" >/dev/null

echo "==> 完成: $SERVER_ROOT/dist/teledesk_server-linux-amd64"
