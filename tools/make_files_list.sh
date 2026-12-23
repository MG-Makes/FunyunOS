#!/bin/sh
# Writes files.txt into a finished FunyunOS folder: the version, then every
# file with its SHA-256. The updater replaces only what's on this list.
# Usage: sh tools/make_files_list.sh <folder> <version>
set -e
cd "$1"
list=$(find . -type f ! -name '.*' ! -name files.txt | sed 's|^\./||' | LC_ALL=C sort)
bad=$(echo "$list" | grep -vE '^[A-Za-z0-9_][A-Za-z0-9_+-]*([./][A-Za-z0-9_+-]+)*$' || true)
[ -z "$bad" ] || { echo "The updater can't handle these file names: $bad"; exit 1; }
sums=$(openssl dgst -sha256 -r $list 2> /dev/null || sha256sum -b $list)
{ echo "FunyunOS $2"; echo "$sums"; } > files.txt
