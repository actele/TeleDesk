# TeleDesk Windows 客户端打包脚本（在 Windows 10/11 x64 机器上运行）
# 用法: .\package-windows.ps1 -Version <版本号> [-Arch x64|x86]
# 示例: .\package-windows.ps1 -Version 1.7.2-20261210 -Arch x64
param(
  [Parameter(Mandatory = $true)]
  [string]$Version,
  [ValidateSet("x64", "x86")]
  [string]$Arch = "x64"
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Resolve-Path (Join-Path $ScriptDir "..")
$LegalVersion = "v$($Version -replace '^v', '')"

Write-Host "==> 项目目录: $ProjectRoot"
Write-Host "==> 版本: $LegalVersion  架构: $Arch"

# ---------- 1. 检查前置工具 ----------
foreach ($tool in @("git", "xmake")) {
  if (!(Get-Command $tool -ErrorAction SilentlyContinue)) {
    Write-Error "未找到 $tool。请安装: xmake 用 'winget install xmake-io.xmake'，并用 VS2022 生成工具 (含 C++ 桌面开发负载)"
  }
}

# ---------- 2. 构建（与官方 CI build-windows job 一致） ----------
Push-Location $ProjectRoot
try {
  xmake repo -u
  $cudaFlag = if ($Arch -eq "x64") { "true" } else { "false" }
  xmake f -v --TELEDESK_VERSION=$LegalVersion --USE_CUDA=$cudaFlag --root -y
  xmake b -vy --root teledesk
  if ($LASTEXITCODE -ne 0) { Write-Error "构建失败" }

  # ---------- 3. 调用官方打包脚本（NSIS 安装包） ----------
  & (Join-Path $ScriptDir "..\apps\desktop\scripts\windows\pkg.ps1") -Version $LegalVersion -Arch $Arch
  exit $LASTEXITCODE
} finally {
  Pop-Location
}
