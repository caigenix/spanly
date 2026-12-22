#!/bin/bash
# Makes the key pair that signs Spanly's update files (src/core/security/update.hpp, make-update-file.sh):
# the private key, for the release workflow alone (the UPDATE_SIGNING_KEY secret), and its public
# half, packaging/update-key.pem, which every build of Spanly checks update files with. Run it once.
#
# Keep the private key out of the repository and safe: whoever has it can make every copy of
# Spanly install what they like. Losing it, or making a new pair, leaves copies built with the old
# public key without updates: their users then install the next version by hand once.
#
# Usage: scripts/make-update-key.sh <where to write the private key, outside the repository>
set -euo pipefail

private="${1:-}"
if [[ -z "$private" ]]; then
    echo "Usage: $0 <where to write the private key, outside the repository>" >&2
    exit 1
fi
public="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/packaging/update-key.pem"
for f in "$private" "$public"; do
    if [[ -e "$f" ]]; then
        echo "$f already exists: a new key pair would leave every copy built with it without updates" >&2
        exit 1
    fi
done

umask 077
openssl ecparam -name prime256v1 -genkey -noout -out "$private"
umask 022
openssl ec -in "$private" -pubout -out "$public" 2>/dev/null
echo "Private key: $private"
echo "Public key:  $public (commit it)"
echo "Give the release workflow the private key, then keep it somewhere safe (or delete it):"
echo "  gh secret set UPDATE_SIGNING_KEY < \"$private\""
