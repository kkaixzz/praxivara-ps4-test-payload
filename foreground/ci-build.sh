#!/usr/bin/env bash
set -euo pipefail
if [[ ${1:-} != --build ]]; then
  exec python3 - "$0" <<'PY'
import re,subprocess,sys
p=subprocess.run(['bash',sys.argv[1],'--build'],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,errors='replace')
print(p.stdout,flush=True)
if p.returncode:
    rows=p.stdout.splitlines(); errors=[l for l in rows if re.search(r'error:|fatal|cannot |not found|No rule|No such|FAILED|unhandled|exception|framework|undefined symbol',l,re.I)]
    msg='\n'.join((errors[:20] or rows[-16:])); msg=msg[:3800].replace('%','%25').replace('\r','%0D').replace('\n','%0A'); print('::error title=Foreground package diagnostics::'+msg)
sys.exit(p.returncode)
PY
fi
here=$(cd "$(dirname "$0")" && pwd); tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror "$here/test-menu.cpp" -o "$tmp/test-menu"; "$tmp/test-menu"; echo 'Menu tests passed'
asset=https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz
curl -fsSL --retry 3 "$asset" -o "$tmp/sdk.tgz"
(cd "$tmp" && echo '3c7cd5bb593ca74fa1c13fd59f3938dc0fc07985167f7275063019e63abe4526  sdk.tgz' | sha256sum -c -)
mkdir "$tmp/sdk"; tar -xzf "$tmp/sdk.tgz" -C "$tmp/sdk"
link=$(find "$tmp/sdk" -name link.x -type f -print -quit); test -n "$link" || { echo 'SDK link.x not found';exit 1; }; export OO_PS4_TOOLCHAIN=$(dirname "$link")
if [[ ! -f "$OO_PS4_TOOLCHAIN/samples/hello_world/Makefile" || ! -f "$OO_PS4_TOOLCHAIN/samples/SDL2/sce_sys/about/right.sprx" ]]; then
  curl -fsSL --retry 3 https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/archive/refs/tags/v0.5.4.tar.gz -o "$tmp/samples.tgz"; mkdir "$tmp/source";tar -xzf "$tmp/samples.tgz" --strip-components=1 -C "$tmp/source"; export OO_SAMPLES="$tmp/source/samples"
fi
export CC=clang-18 CXX=clang++-18 LD=ld.lld-18 LLVM_NM=llvm-nm-18 DOTNET_ROLL_FORWARD=Major DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
bash "$here/build.sh"
