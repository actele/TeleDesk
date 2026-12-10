# TeleDesk 打包脚本使用说明

一键打包 TeleDesk 桌面客户端（mac / Linux / Windows）和服务端。
所有脚本都复刻官方 CI 的构建流程（`.github/workflows/build.yml`），环境与官方发布一致。

## 快速开始

### macOS 客户端（在 mac 上运行，原生 arm64 或 x64）

```bash
cd teledesk/package
chmod +x package-macos.sh
./package-macos.sh 1.7.2-20261210 arm64     # Apple Silicon
./package-macos.sh 1.7.2-20261210 x64       # Intel mac
```

- 前置：Xcode + Homebrew（脚本会自动安装 gettext/glib/xmake 等 brew 依赖）
- 产物（项目根目录）：
  - `teledesk-macos-<arch>-v<版本>.pkg`（macOS 安装器）
  - `teledesk-macos-<arch>-v<版本>.dmg`（磁盘镜像，拖拽安装）
- 首次运行需编译依赖，约 30–60 分钟；之后增量构建快很多
- 未配置苹果开发者证书时会打**未签名**包，分发给他人首次打开需右键 → 打开

### Linux 客户端（任何装有 Docker 的机器，amd64 / arm64）

```bash
cd teledesk/package
chmod +x package-linux.sh
./package-linux.sh 1.7.2-20261210 amd64
```

- 使用官方 CI 同款镜像 `crossdesk/ubuntu20.04:buildenv-...`（注意：上游改名后镜像仍在 crossdesk 命名空间）
- 产物：`teledesk-linux-<arch>-<版本>.deb`（Debian/Ubuntu 安装包，`apt install ./teledesk-linux-amd64-*.deb` 安装）
- Apple Silicon mac 上跑 amd64 版会走模拟，首次约 1 小时

### Windows 客户端（在 Windows 10/11 x64 机器上运行）

```powershell
# 前置：VS2022（含 C++ 桌面开发）、xmake（winget install xmake-io.xmake）
cd teledesk\package
.\package-windows.ps1 -Version 1.7.2-20261210 -Arch x64
```

- 产物：NSIS 安装包（`apps/desktop/scripts/windows/` 的官方脚本产出）
- 打包需要 NSIS；脚本会调用官方 `pkg.ps1`

### 服务端 teledesk-server（x86 Ubuntu 二进制）

```bash
cd teledesk/package
chmod +x package-server.sh
./package-server.sh 1.1.48
```

- 产物：`teledesk-server/dist/teledesk_server-linux-amd64`
- 配合 `teledesk-server/compose.yaml` + `docker/` 目录部署到 Ubuntu 服务器

## 版本号规则

与官方一致：`<语义版本>-<8位日期>`，如 `1.7.2-20261210`。
tag 触发 CI 时由 GitHub 自动生成；本地打包手动填即可。

## 常见问题

| 问题 | 处理 |
| --- | --- |
| mac 构建报 `tapi error: malformed file` | 已在脚本中处理：`DEVELOPER_DIR` 指向完整 Xcode。若仍出现，检查是否装了 Xcode |
| mac 报缺 `libintl` / `glib` | 脚本会自动 `brew install gettext glib` |
| Linux 镜像拉取被拒 | 镜像在 `crossdesk/` 命名空间，不要用 `teledesk/ubuntu20.04` |
| 国内拉镜像慢/失败 | `docker pull` 前配 registry-mirrors（如 `docker.1ms.run`） |
| xmake 依赖下载慢 | `export XMAKE_GLOBALDIR=...` 或使用镜像；CI 镜像内已内置大部分依赖 |
