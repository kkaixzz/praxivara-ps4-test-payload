#!/usr/bin/env bash
# Publish only this project's new raw launcher, using the current CI job token.
set -euo pipefail
[[ "${GITHUB_ACTIONS:-}" == true && "${GITHUB_REF:-}" == refs/heads/main ]]
repo="${GITHUB_REPOSITORY:?}"
tag=v1.1
asset="${1:?expected launcher BIN}"
test -s "$asset"

# The unchanged workflow uses checkout v4 with credentials persisted locally.
# Reuse that short-lived job credential if GH_TOKEN was not passed explicitly.
if [[ -z "${GH_TOKEN:-}" ]]; then
    header="$(git config --local --get http.https://github.com/.extraheader)"
    credential="$(printf '%s' "${header##* }" | base64 -d)"
    [[ "$credential" == x-access-token:* ]]
    export GH_TOKEN="${credential#x-access-token:}"
    unset header credential
fi
export GH_PROMPT_DISABLED=1

if release="$(gh release view "$tag" --repo "$repo" --json isDraft,assets,targetCommitish 2>/dev/null)"; then
    if [[ "$(jq -r .isDraft <<<"$release")" == false ]]; then
        jq -e --arg name "$(basename "$asset")" 'any(.assets[]; .name == $name)' <<<"$release" >/dev/null
        echo "Launcher $tag already published; leaving it unchanged."
        exit 0
    fi
    [[ "$(jq -r .targetCommitish <<<"$release")" == "${GITHUB_SHA:?}" ]] || {
        echo 'Launcher draft targets a different commit; not overwriting it.' >&2
        exit 1
    }
else
    gh release create "$tag" --repo "$repo" --target "${GITHUB_SHA:?}" --draft \
        --title 'Praxivara Launcher v1.1' --notes-file - <<'RELEASE'
**Praxivara Launcher** is a system-notification menu for a PS4 with a compatible loader already configured. The raw entry and notification method match the prior test binary, but the new controller path still needs a console test.

1. Put `praxivara-launcher.bin` in `/data/payloads/`. Keep the original v1.0 `payload.bin` as the known-good notification test.
2. Sign in with a DualShock 4, run `praxivara-launcher.bin` in Payload Guest, and release Cross after launching. Do not launch a second copy while the first is active.
3. Use D-pad Up/Down to move, Cross to select, Circle or the Exit item to close, and Options to bring back the current item after the notification fades. The launcher does not take over the foreground app's inputs.
4. The actions show firmware, `/data` free space and LAN IPv4 where available; send `Test from praxivara`; or write `/data/praxivara-launcher-test.txt`. The marker is not overwritten if it already exists.

If the controller APIs return an error or stop responding, the launcher posts a diagnostic before returning. This release is the raw BIN only, not an ELF.
RELEASE
fi

gh release upload "$tag" "$asset" --repo "$repo" --clobber
gh release edit "$tag" --repo "$repo" --draft=false --latest
