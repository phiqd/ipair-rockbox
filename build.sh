#!/bin/sh
# build.sh <rockbox source dir> <target>: builds Rockbox with the iPair plugin
# Result: build-<target>/rockbox-full.zip in the Rockbox source tree
set -e
cd "${1:?usage: build.sh <rockbox source dir> <target>}"
target=${2:?usage: build.sh <rockbox source dir> <target>}
mkdir -p "build-$target"
cd "build-$target"
[ -f Makefile ] || ../tools/configure --target="$target" --type=n
make -j"$(nproc)"
make fullzip
ls -l "$PWD/rockbox-full.zip"
