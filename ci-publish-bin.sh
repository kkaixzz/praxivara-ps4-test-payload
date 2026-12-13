#!/usr/bin/env bash
# Attach payload.bin to GitHub Release v1.0 from inside the CI build.
# Called by `make` only when running in GitHub Actions on the main branch.
# It uses the job's own short-lived GITHUB_TOKEN (which actions/checkout keeps
# in the git config) and the workflow's `contents: write` permission.
set -euo pipefail

FILE="${1:-payload.bin}"
NAME="$(basename "$FILE")"
TAG="v1.0"
REPO="${GITHUB_REPOSITORY:?not running in GitHub Actions}"
API="https://api.github.com/repos/${REPO}"

HDR="$(git config --get http.https://github.com/.extraheader || true)"
if [ -z "$HDR" ]; then
  echo "ci-publish-bin: no workflow token found in git config" >&2
  exit 1
fi
TOKEN="$(printf '%s' "${HDR##* }" | base64 -d | cut -d: -f2-)"
AUTH=(-H "Authorization: Bearer ${TOKEN}" -H "Accept: application/vnd.github+json")

# Find release v1.0, or create it if it does not exist yet.
REL_JSON="$(curl -fsS "${AUTH[@]}" "${API}/releases/tags/${TAG}" || true)"
if [ -z "$REL_JSON" ]; then
  REL_JSON="$(curl -fsS "${AUTH[@]}" -X POST "${API}/releases" \
    -d "{\"tag_name\":\"${TAG}\",\"target_commitish\":\"${GITHUB_SHA}\",\"name\":\"${TAG} - Test from praxivara\"}")"
fi
REL_ID="$(jq -r .id <<<"$REL_JSON")"

# Replace an older payload.bin, if any.
for ID in $(jq -r --arg n "$NAME" '.assets[] | select(.name==$n) | .id' <<<"$REL_JSON"); do
  curl -fsS "${AUTH[@]}" -X DELETE "${API}/releases/assets/${ID}"
done

# Upload the new file.
curl -fsS "${AUTH[@]}" -H "Content-Type: application/octet-stream" \
  --data-binary @"$FILE" \
  "https://uploads.github.com/repos/${REPO}/releases/${REL_ID}/assets?name=${NAME}" \
  | jq -r '"ci-publish-bin: uploaded " + .browser_download_url'
