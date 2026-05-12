#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
交叉编译 QuickSmartCluster，并把生成文件拷到工程根目录下的 IMX6ULL/。

本脚本放在 scripts/ 里，工程根目录 = 本脚本所在目录的上一级（与 QuickSmartCluster.pro 同级）。

步骤：
  1. source NXP SDK 环境脚本
  2. 在工程根目录：有 Makefile 就 make clean，然后 qmake，再 make -j
  3. 把生成物复制到 IMX6ULL/ 后，删除工程根目录里残留的编译产物（不碰源码与 IMX6ULL/）

注意：子进程里不能用 bash 的 set -u（nounset），否则 source SDK 时会报 CCACHE_PATH 等未定义错误。

用法：
  ./cross_build_imx6ull.py
  或：python3 cross_build_imx6ull.py
"""

from __future__ import annotations

import os
import shutil
import subprocess
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
ROOT = SCRIPT_DIR.parent
PRO_FILE = ROOT / "QuickSmartCluster.pro"
OUT_DIR = ROOT / "IMX6ULL"
SDK_ENV = (
    "/opt/fsl-imx-x11/4.1.15-2.1.0/"
    "environment-setup-cortexa7hf-neon-poky-linux-gnueabi"
)
TARGET_EXE = PRO_FILE.stem  # 与 .pro 同名，无 TARGET 时即为可执行文件名


def die(msg: str) -> None:
    print(msg, file=sys.stderr)
    sys.exit(1)


def prepare_out_dir() -> None:
    if OUT_DIR.exists():
        shutil.rmtree(OUT_DIR)
    OUT_DIR.mkdir(parents=True)
    print(f"输出目录: {OUT_DIR}")


def copy_into_out(src: Path) -> None:
    rel = src.relative_to(ROOT)
    dst = OUT_DIR / rel
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src, dst)
    print(f"  {rel}")


def collect_build_outputs() -> None:
    """把 qmake/make 常见产物拷进 IMX6ULL（不拷源码目录）。"""
    exe = ROOT / TARGET_EXE
    if exe.is_file():
        copy_into_out(exe)
    else:
        for sub in ("release", "debug"):
            p = ROOT / sub / TARGET_EXE
            if p.is_file():
                copy_into_out(p)
                break

    for pattern in (
        "Makefile",
        "Makefile.*",
        ".qmake.stash",
        "*.o",
        "moc_*.cpp",
        "qrc_*.cpp",
        "ui_*.h",
    ):
        for p in ROOT.glob(pattern):
            if p.is_file():
                copy_into_out(p)

    for sub in ("release", "debug"):
        d = ROOT / sub
        if not d.is_dir():
            continue
        for p in d.rglob("*"):
            if p.is_file():
                copy_into_out(p)


def _is_under_imx6ull(path: Path) -> bool:
    """路径是否在 IMX6ULL 输出目录内（清理时跳过，避免删掉已收集的产物）。"""
    path = path.resolve()
    base = OUT_DIR.resolve()
    try:
        path.relative_to(base)
        return True
    except ValueError:
        return False


def clean_build_artifacts_from_root() -> None:
    """删除与 .pro 同目录及子目录中的 qmake/make 产物，保留源码与 IMX6ULL/。"""
    print("清理工程根目录下的编译产物…")

    def may_delete(p: Path) -> bool:
        if not p.exists():
            return False
        if _is_under_imx6ull(p):
            return False
        return True

    # 工程根目录一层常见文件
    for pattern in (
        "Makefile",
        "Makefile.*",
        ".qmake.stash",
        ".qmake.cache",
        "*.o",
        "moc_*.cpp",
        "qrc_*.cpp",
        "ui_*.h",
        "moc_predefs.h",
    ):
        for p in list(ROOT.glob(pattern)):
            if p.is_file() and may_delete(p):
                p.unlink()
                print(f"  删 {p.relative_to(ROOT)}")

    # 子目录里可能出现的 .o / moc / qrc（不进入 IMX6ULL）
    for pattern in ("*.o", "moc_*.cpp", "qrc_*.cpp", "ui_*.h"):
        for p in list(ROOT.rglob(pattern)):
            if p.is_file() and may_delete(p):
                p.unlink()
                print(f"  删 {p.relative_to(ROOT)}")

    for sub in ("release", "debug"):
        d = ROOT / sub
        if d.is_dir() and may_delete(d):
            shutil.rmtree(d)
            print(f"  删 {sub}/")

    exe = ROOT / TARGET_EXE
    if exe.is_file() and may_delete(exe):
        exe.unlink()
        print(f"  删 {TARGET_EXE}")


def main() -> None:
    if not PRO_FILE.is_file():
        die(f"找不到工程文件: {PRO_FILE}")
    if not Path(SDK_ENV).is_file():
        die(f"找不到 SDK 脚本: {SDK_ENV}")

    jobs = os.cpu_count() or 1
    # 只用 set -e：遇错退出；不要 set -u，否则 source SDK 会失败
    shell = f"""set -e
source "{SDK_ENV}"
cd "{ROOT}"
if [ -f Makefile ]; then
  make clean
fi
qmake "{PRO_FILE.name}"
make -j{jobs}
"""
    print(f"工程根目录: {ROOT}")
    print("开始编译（source → make clean → qmake → make）…")
    subprocess.run(["bash", "-c", shell], check=True)

    prepare_out_dir()
    print("复制生成文件到 IMX6ULL/ …")
    collect_build_outputs()
    clean_build_artifacts_from_root()
    print("完成。产物仅在 IMX6ULL/，工程根目录已清理。")


if __name__ == "__main__":
    main()
