#!/bin/sh
# Check a Linux package in a clean image of its distribution.
# Run as root in a throwaway container: it writes to /opt and installs packages.
# Usage: scripts/test-linux.sh <package.tar.gz>
set -eu
if [ $# -ne 1 ]; then
    echo "Usage: $0 <package.tar.gz>" >&2
    exit 1
fi
package=$1
root=$(cd "$(dirname "$0")/.." && pwd)

# Only what README.md tells users to install, and tar to unpack the package
if [ -f /etc/alpine-release ]; then
    apk add -q bash libstdc++ gnu-libiconv-libs
fi
command -v tar >/dev/null || dnf install -y -q tar gzip

# The broken copy in /opt must not be picked up
mkdir -p /opt /tmp/x
tar xzf "$package" -C /opt
echo broken > /opt/dxfrw/lib/libdxfrw.so.0
tar xzf "$package" -C /tmp/x
/tmp/x/dxfrw/bin/dwg2txt "$root/tests/data/smoke.dxf" /tmp/out.txt
grep 'hello dxf' /tmp/out.txt
