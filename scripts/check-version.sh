#!/bin/sh
# Fail unless every place that states the version says <version>.
# Usage: scripts/check-version.sh <version>
if [ $# -ne 1 ]; then
    echo "Usage: $0 <version>" >&2
    exit 1
fi
version=$1
cd "$(dirname "$0")/.." || exit 1
status=0

check() {
    if ! grep -qF -- "$2" "$1"; then
        echo "$1: version $version not found" >&2
        status=1
    fi
}

check configure.ac "AC_INIT([libdxfrw], [$version],"
check CMakeLists.txt "project(libdxfrw VERSION $version)"
check src/drw_base.h "#define DRW_VERSION \"$version\""
check makefile.mingw "VERSION       = $version"
check SPECIFICATIONS.md "**Version**: $version"
check SPECIFICATIONS.md "Library version: $version ("
check configure "PACKAGE_VERSION='$version'"
exit $status
