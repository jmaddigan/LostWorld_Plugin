#!/usr/bin/env bash
#
# Build the LostWorld plugin (Windows needs Visual Studio 2022 or its Build Tools).
#
# Usage: scripts/build.sh [options]
#   -c <Debug|Release>   Build configuration (default: Release)
#   -d                   Also copy the plugin into delivery/<platform>/<config>/
#   --clean              Delete the build folder first
#   -h                   Show this help
#
# Set CMAKE=/path/to/cmake to use a specific CMake (3.22 or later).

set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

CONFIG="Release"
DELIVERY=0

usage() { sed -n '3,11p' scripts/build.sh | sed 's/^# \{0,1\}//'; }

while [[ $# -gt 0 ]]; do
    case "$1" in
        -c)      CONFIG="${2:-}"; shift 2 || { usage; exit 1; } ;;
        -d)      DELIVERY=1; shift ;;
        --clean) rm -rf build; shift ;;
        -h)      usage; exit 0 ;;
        *)       echo "Unknown option: $1" >&2; usage; exit 1 ;;
    esac
done

case "${CONFIG}" in
    Debug|Release) ;;
    *) echo "ERROR: -c must be Debug or Release" >&2; exit 1 ;;
esac

case "$(uname -s)" in
    Darwin) PLATFORM="macos" ;;
    *)      PLATFORM="windows" ;;
esac

# On Windows, prefer the standard install: the first cmake on PATH can be an old one
if [[ -z "${CMAKE:-}" ]]; then
    CMAKE="cmake"
    if [[ -f "/c/Program Files/CMake/bin/cmake.exe" ]]; then
        CMAKE="/c/Program Files/CMake/bin/cmake.exe"
    fi
fi

if [[ ! -f JUCE/CMakeLists.txt || ! -f modules/melatonin_blur/CMakeLists.txt ]]; then
    git submodule update --init --recursive
fi

"${CMAKE}" -S . -B build -DCMAKE_BUILD_TYPE="${CONFIG}"
"${CMAKE}" --build build --config "${CONFIG}" --parallel

ARTEFACTS="build/LostWorld_artefacts/${CONFIG}"
echo "==> Built: ${ARTEFACTS}"

if [[ ${DELIVERY} -eq 1 ]]; then
    OUT="delivery/${PLATFORM}/${CONFIG}"
    rm -rf "${OUT}"

    if [[ "${PLATFORM}" == "macos" ]]; then
        PRODUCTS="VST3/LostWorld.vst3 AU/LostWorld.component Standalone/LostWorld.app"
    else
        PRODUCTS="VST3/LostWorld.vst3 Standalone/LostWorld.exe"
    fi

    for product in ${PRODUCTS}; do
        mkdir -p "${OUT}/$(dirname "${product}")"
        cp -R "${ARTEFACTS}/${product}" "${OUT}/${product}"
    done

    # What this delivery was built from. package.sh checks the version.
    VERSION="$(sed -n 's/^set(CURRENT_VERSION "\(.*\)").*/\1/p' CMakeLists.txt)"
    {
        echo "VERSION=${VERSION}"
        echo "PLATFORM=${PLATFORM}"
        echo "CONFIG=${CONFIG}"
        echo "COMMIT=$(git describe --tags --always --dirty)"
    } > "${OUT}/BUILD.info"

    echo "==> Delivery: ${OUT}"
fi
