#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror "$here/test-menu.cpp" -o "$tmp/test-menu"; "$tmp/test-menu"
asset=https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz
curl --fail --location --retry 3 "$asset" -o "$tmp/sdk.tgz"
(cd "$tmp" && echo '3c7cd5bb593ca74fa1c13fd59f3938dc0fc07985167f7275063019e63abe4526  sdk.tgz' | sha256sum -c -)
mkdir "$tmp/sdk"; tar -xzf "$tmp/sdk.tgz" -C "$tmp/sdk"
link=$(find "$tmp/sdk" -name link.x -type f -print -quit); test -n "$link"; export OO_PS4_TOOLCHAIN=$(dirname "$link")
if [[ ! -f "$OO_PS4_TOOLCHAIN/samples/hello_world/Makefile" || ! -f "$OO_PS4_TOOLCHAIN/samples/SDL2/sce_sys/about/right.sprx" ]];then
    curl --fail --location --retry 3 https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/archive/refs/tags/v0.5.4.tar.gz -o "$tmp/samples.tgz"; mkdir "$tmp/source";tar -xzf "$tmp/samples.tgz" --strip-components=1 -C "$tmp/source"; export OO_SAMPLES="$tmp/source/samples"
fi
export CC=clang-18 CXX=clang++-18 LD=ld.lld-18 LLVM_NM=llvm-nm-18
export DOTNET_ROLL_FORWARD=Major DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
bash "$here/build.sh"
