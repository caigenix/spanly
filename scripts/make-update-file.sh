#!/bin/bash
# The update file of a release, spanly-update.txt (src/core/security/update.hpp): its version, its page, and
# each download's name, size, SHA-256 and address, signed with the update signing key
# (scripts/make-update-key.sh). Spanly reads the latest release's to find out whether there is a
# newer version, and installs a download only if the file is signed by that key and the download
# matches it. The release workflow runs this; it writes the file to stdout.
#
# Usage: scripts/make-update-file.sh <tag> <releases URL> <private key.pem> <download>...
#   e.g. scripts/make-update-file.sh v1.3.0 https://github.com/caigenix/spanly/releases key.pem \
#          Spanly-mac.dmg spanly-linux-* spanly-windows-*
set -euo pipefail

if [[ $# -lt 3 ]]; then
    sed -n 's/^# \{0,1\}//; 2,/^$/p' "$0" | sed -n '/^Usage/,$p'
    exit 1
fi
tag="$1" releases="$2" key="$3"
shift 3

body=$(mktemp)
trap 'rm -f "$body" "$body.sig"' EXIT
{
    echo "Spanly update 1"
    echo "version ${tag#v}"
    echo "page $releases/tag/$tag"
    for f in "$@"; do
        name=$(basename "$f")
        size=$(wc -c <"$f" | tr -d ' ')
        if command -v sha256sum >/dev/null; then
            sha=$(sha256sum "$f")
        else
            sha=$(shasum -a 256 "$f") # macOS
        fi
        echo "file $name $size ${sha%% *} $releases/download/$tag/$name"
    done
} >"$body"
# ECDSA P-256 over the bytes above the signature line, in DER, as hex.
openssl dgst -sha256 -sign "$key" -out "$body.sig" "$body"
cat "$body"
echo "signature $(od -An -tx1 -v "$body.sig" | tr -d ' \n')"
