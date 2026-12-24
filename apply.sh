#!/bin/sh
# apply.sh <rockbox source dir>: adds the iPair plugin to a Rockbox source tree
set -e
here=$(cd "$(dirname "$0")" && pwd)
cd "${1:?usage: apply.sh <rockbox source dir>}"
[ -f apps/plugins/SOURCES ] || { echo "not a Rockbox source tree: $1" >&2; exit 1; }
git apply --check "$here/rockbox.patch"
git apply "$here/rockbox.patch"
cp -R "$here/src/." .
echo "iPair plugin added"
