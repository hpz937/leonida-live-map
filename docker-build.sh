#!/bin/sh
# Build lmap-trainer.elf in a throwaway Alpine container with LLVM 22 (same version the
# upstream bc-trainer.elf was built with; clang 22.1.8 reproduces it byte for byte). Works from Linux, macOS or Git Bash on Windows.
cd "$(dirname "$0")" || exit 1
HERE=$(pwd)
command -v cygpath >/dev/null && HERE=$(cygpath -w "$HERE")
MSYS_NO_PATHCONV=1 docker run --rm -v "$HERE:/w" -w /w alpine:edge sh -c '
  apk add -q clang22 lld22 python3 >/dev/null || exit 1
  mkdir -p /t && ln -sf /usr/lib/llvm22/bin/clang /t/clang && ln -sf "$(command -v ld.lld)" /t/ld.lld
  LLVM_BIN=/t python3 build.py'
