#!/bin/bash
#
# Cross-compile the Windows package with MinGW.
# Run inside a fedora:45 container from the repository root.
#
# Usage: scripts/build-windows.sh <version>
# Output: dist/dxfrw-<version>-windows-x86_64.zip and dist/wintests/test_*.exe

set -euo pipefail

VERSION=${1:?usage: $0 <version>}
CXX=x86_64-w64-mingw32-g++
CXXFLAGS=(-O2 -std=c++11 -DWINICONV_CONST= -Isrc)

dnf install -y -q mingw64-gcc-c++ mingw64-win-iconv mingw64-win-iconv-static \
    mingw64-winpthreads-static zip

WORK=$(mktemp -d)
trap 'rm -rf "${WORK}"' EXIT
STAGE="${WORK}/dxfrw"
ZIP="${PWD}/dist/dxfrw-${VERSION}-windows-x86_64.zip"
mkdir -p "${STAGE}/bin" "${STAGE}/include" "${STAGE}/lib" dist/wintests

# Static library
for src in src/*.cpp src/intern/*.cpp; do
    "${CXX}" "${CXXFLAGS[@]}" -c "${src}" -o "${WORK}/$(basename "${src}" .cpp).o"
done
x86_64-w64-mingw32-ar rcs "${STAGE}/lib/libdxfrw.a" "${WORK}"/*.o

# Link a program against the library without any MinGW DLL
link() {
    local out=$1
    shift
    "${CXX}" "${CXXFLAGS[@]}" -static -s "$@" "${STAGE}/lib/libdxfrw.a" -liconv -o "${out}"
}

for tool in dwg2dxf dwg2text; do
    link "${STAGE}/bin/${tool}.exe" "${tool}/dx_iface.cpp" "${tool}/main.cpp"
done
for src in tests/test_*.cpp; do
    link "dist/wintests/$(basename "${src}" .cpp).exe" -Itests "${src}"
done

cp bin/dwg2txt.bat bin/dxf2txt.bat bin/dxf2txt.py "${STAGE}/bin/"
cp src/drw_base.h src/drw_entities.h src/drw_interface.h src/drw_objects.h \
    src/drw_header.h src/drw_classes.h src/libdxfrw.h src/libdwgr.h "${STAGE}/include/"
cp COPYING README.md AUTHORS "${STAGE}/"
# Notices of the runtime libraries linked into the executables
for pkg in mingw64-crt mingw64-winpthreads; do
    mkdir -p "${STAGE}/licenses/${pkg}"
    cp "/usr/share/licenses/${pkg}"/* "${STAGE}/licenses/${pkg}/"
done

rm -f "${ZIP}"
(cd "${WORK}" && zip -qr "${ZIP}" dxfrw)
echo "Created ${ZIP}"
