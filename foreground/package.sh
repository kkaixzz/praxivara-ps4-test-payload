#!/usr/bin/env bash
# Build app code using the official sample's package rules. No release credentials needed.
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd); out="$src/dist"; mkdir -p "$out"
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
sdk=${OO_PS4_TOOLCHAIN:?Set OO_PS4_TOOLCHAIN to the OpenOrbis SDK directory}; export OO_PS4_TOOLCHAIN="$sdk"
samples=${OO_SAMPLES:-$sdk/samples}; stage="$work/launcher"; mkdir -p "$stage/launcher" "$stage/sce_sys/about"
cp "$samples/hello_world/Makefile" "$stage/Makefile"
cp "$samples/SDL2/sce_sys/about/right.sprx" "$stage/sce_sys/about/right.sprx"
if [[ -d "$samples/SDL2/sce_module" ]]; then cp -R "$samples/SDL2/sce_module" "$stage/"; fi
# Preserve the SDK port's own SDL linker order and spelling rather than guessing it.
printf 'include %s/samples/SDL2/Makefile\n.PHONY: printlibs\nprintlibs:\n\t@printf "%%s\\n" "$(LIBS)"\n' "${samples%/samples}" > "$work/libs.mk"
libs=$(make --no-print-directory -s -C "$stage" -f "$work/libs.mk" printlibs | tail -n 1); [[ "$libs" == *SDL* ]]
cp "$src/main.cpp" "$src/menu.hpp" "$src/display.hpp" "$stage/launcher/"
python3 "$src/icon.py" "$stage/sce_sys/icon0.png"
flags="-std=c++17 -I$sdk/include/SDL2"; nm=${LLVM_NM:-llvm-nm}; if [[ -f "$sdk/lib/libc.a" ]] && command -v "$nm" >/dev/null && "$nm" -g --defined-only "$sdk/lib/libc.a" > "$work/symbols" 2>/dev/null && grep -Eq '[[:space:]][TW][[:space:]]statvfs$' "$work/symbols";then flags+=' -DPX_STATVFS=1';fi
cid=IV0000-PRXV00012_00-PRAXIVARALAUNCHR
make -C "$stage" all CC="${CC:-clang}" CCX="${CXX:-clang++}" LD="${LD:-ld.lld}" LIBS="$libs" EXTRAFLAGS="$flags" TITLE='Praxivara Launcher' VERSION=01.20 TITLE_ID=PRXV00012 CONTENT_ID="$cid"
cp "$stage/$cid.pkg" "$out/praxivara-launcher-v1.2.pkg"
python3 - "$out/praxivara-launcher-v1.2.pkg" "$stage/sce_sys/param.sfo" <<'PY'
import sys
from pathlib import Path
with open(sys.argv[1],'rb') as f:
    if f.read(4)!=b'\x7fCNT': raise SystemExit('Package magic check failed')
s=Path(sys.argv[2]).read_bytes()
for token in (b'Praxivara Launcher',b'PRXV00012',b'01.20'):
    if token not in s: raise SystemExit('Missing SFO value: '+repr(token))
PY
(cd "$out" && sha256sum praxivara-launcher-v1.2.pkg > SHA256SUMS && sha256sum -c SHA256SUMS)
