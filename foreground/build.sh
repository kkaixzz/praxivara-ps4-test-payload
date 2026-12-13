#!/usr/bin/env bash
# The v0.5.4 Linux packager uses a .NET runtime that requires the OpenSSL 1.1 ABI.
# On Ubuntu 24.04, use Ubuntu's authenticated archive, without installing old
# libraries system-wide or shipping host shared libraries inside the PS4 package.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
if [[ $(uname -s) != Linux ]] || [[ -r /usr/lib/x86_64-linux-gnu/libssl.so.1.1 ]]; then exec bash "$here/package.sh" "$@"; fi
stage=$(mktemp -d); trap 'rm -rf "$stage"' EXIT
mkdir -p "$stage/lists/partial" "$stage/cache/archives/partial"
printf '%s\n' 'deb [arch=amd64 signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] https://security.ubuntu.com/ubuntu focal-security main' > "$stage/focal.list"
apt_local=(apt-get -o "Dir::Etc::sourcelist=$stage/focal.list" -o Dir::Etc::sourceparts=- -o "Dir::State::lists=$stage/lists" -o "Dir::Cache=$stage/cache" -o Acquire::Languages=none -o Acquire::Retries=3)
"${apt_local[@]}" -qq update
(cd "$stage" && "${apt_local[@]}" download 'libssl1.1:amd64=1.1.1f-1ubuntu2.24')
dpkg-deb -x "$stage"/libssl1.1_*_amd64.deb "$stage/runtime"
lib="$stage/runtime/usr/lib/x86_64-linux-gnu"; test -r "$lib/libssl.so.1.1" && test -r "$lib/libcrypto.so.1.1"
# Only the local build inherits this path. No runner or console configuration changes.
LD_LIBRARY_PATH="$lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" bash "$here/package.sh" "$@"
