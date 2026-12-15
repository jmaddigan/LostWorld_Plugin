#!/usr/bin/env bash
#
# Build the LostWorld JUCE plugin.
#
# Usage:
#   scripts/build.sh [options]
#
# Options:
#   -c, --config <Debug|Release>   Build configuration (default: Release)
#   -j, --jobs <N>                 Parallel build jobs (default: CPU count)
#   -g, --generator <name>         CMake generator (default: auto - the installed
#                                  Visual Studio on Windows, CMake's choice elsewhere)
#       --clean                    Delete the build directory first
#   -h, --help                     Show this help
#
# Environment:
#   BUILD_DIR     Build directory (default: <repo>/build)
#   CMAKE         CMake executable to use (default: newest 3.22+ found - see below)
#
# Works from any Windows bash (Git Bash, MSYS, MSYS2) as well as macOS/Linux.
# Windows: JUCE does NOT support MinGW/GCC - it needs MSVC, i.e. Visual Studio
# 2022 or its Build Tools.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-${ROOT_DIR}/build}"
CMAKE_MIN="3.22"

CONFIG="Release"
JOBS=""
GENERATOR=""
PLATFORM=""
CLEAN=0

usage() {
    sed -n '2,22p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
}

die() { echo "ERROR: $*" >&2; exit 1; }

while [[ $# -gt 0 ]]; do
    case "$1" in
        -c|--config)    CONFIG="$2"; shift 2 ;;
        -j|--jobs)      JOBS="$2"; shift 2 ;;
        -g|--generator) GENERATOR="$2"; shift 2 ;;
        --clean)        CLEAN=1; shift ;;
        -h|--help)      usage; exit 0 ;;
        *) echo "Unknown option: $1" >&2; usage; exit 1 ;;
    esac
done

case "${CONFIG}" in
    Debug|Release|RelWithDebInfo|MinSizeRel) ;;
    *) die "Invalid config '${CONFIG}'" ;;
esac

case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*|UCRT64*|CLANG64*|CLANG32*) IS_WINDOWS=1 ;;
    *)                                              IS_WINDOWS=0 ;;
esac

# "C:\foo\bar" -> "/c/foo/bar" (works without cygpath, e.g. legacy MSYS)
to_unix_path() {
    if command -v cygpath >/dev/null 2>&1; then
        cygpath -u "$1"
    else
        echo "$1" | sed -e 's|\\|/|g' -e 's|^\([A-Za-z]\):|/\L\1|'
    fi
}

# version_ge A B  ->  true if A >= B (major.minor[.patch])
version_ge() {
    local IFS=.
    local -a a=($1) b=($2)
    local i
    for i in 0 1 2; do
        local x="${a[i]:-0}" y="${b[i]:-0}"
        x="${x%%[!0-9]*}"; y="${y%%[!0-9]*}"
        (( ${x:-0} > ${y:-0} )) && return 0
        (( ${x:-0} < ${y:-0} )) && return 1
    done
    return 0
}

cmake_version() {
    "$1" --version 2>/dev/null | head -n 1 | awk '{print $3}'
}

# ------------------------------------------------------------------------------
# Windows: locate Visual Studio (MSVC) via vswhere
# ------------------------------------------------------------------------------
VS_PATH=""
if [[ ${IS_WINDOWS} -eq 1 ]]; then
    VSWHERE="/c/Program Files (x86)/Microsoft Visual Studio/Installer/vswhere.exe"
    VS_VERSION=""
    if [[ -f "${VSWHERE}" ]]; then
        VS_VERSION="$("${VSWHERE}" -latest -products '*' \
            -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 \
            -property installationVersion | tr -d '\r')"
        VS_PATH="$("${VSWHERE}" -latest -products '*' \
            -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 \
            -property installationPath | tr -d '\r')"
    fi

    if [[ -z "${VS_VERSION}" ]]; then
        cat >&2 <<'EOF'
ERROR: No Visual Studio C++ compiler (MSVC) found.

JUCE can't be built with MinGW/GCC, so this project needs MSVC. Install the free Build Tools
(from PowerShell, ~5 GB), then re-run this script:
(from PowerShell, ~5 GB), then re-run this script:

  winget install Microsoft.VisualStudio.2022.BuildTools --override "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
EOF
        exit 1
    fi

    VS_PATH="$(to_unix_path "${VS_PATH}")"
    if [[ -z "${GENERATOR}" ]]; then
        case "${VS_VERSION%%.*}" in
            16) GENERATOR="Visual Studio 16 2019" ;;
            17) GENERATOR="Visual Studio 17 2022" ;;
            18) GENERATOR="Visual Studio 18 2026"; CMAKE_MIN="4.2" ;;
            *)  die "Unsupported Visual Studio version ${VS_VERSION}" ;;
        esac
    fi
    [[ "${GENERATOR}" == Visual\ Studio* ]] && PLATFORM="x64"
    echo "==> Found Visual Studio ${VS_VERSION}"
fi

# ------------------------------------------------------------------------------
# Pick a CMake >= CMAKE_MIN: $CMAKE if set, otherwise the first suitable one of
# PATH / Kitware install / Visual Studio's bundled CMake / Qt's CMake.
# ------------------------------------------------------------------------------
if [[ -n "${CMAKE:-}" ]]; then
    CANDIDATES=("${CMAKE}")
else
    CANDIDATES=()
    PATH_CMAKES="$(type -ap cmake 2>/dev/null || true)"
    while IFS= read -r c; do
        if [[ -n "$c" ]]; then CANDIDATES+=("$c"); fi
    done <<< "${PATH_CMAKES}"
    if [[ ${IS_WINDOWS} -eq 1 ]]; then
        CANDIDATES+=("/c/Program Files/CMake/bin/cmake.exe")
        [[ -n "${VS_PATH}" ]] && CANDIDATES+=("${VS_PATH}/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe")
        CANDIDATES+=("/c/Qt/Tools/CMake_64/bin/cmake.exe")
    fi
fi

CMAKE_BIN=""
for c in "${CANDIDATES[@]}"; do
    [[ -x "$c" || -f "$c" ]] || command -v "$c" >/dev/null 2>&1 || continue
    v="$(cmake_version "$c")"
    [[ -n "$v" ]] || continue
    if version_ge "$v" "${CMAKE_MIN}"; then
        CMAKE_BIN="$c"; break
    fi
    echo "==> Skipping CMake ${v} (need ${CMAKE_MIN}+): $c"
done

[[ -n "${CMAKE_BIN}" ]] || die "No CMake ${CMAKE_MIN}+ found. Install one (winget install Kitware.CMake) or set CMAKE=/path/to/cmake"
echo "==> Using CMake $(cmake_version "${CMAKE_BIN}"): ${CMAKE_BIN}"

# ------------------------------------------------------------------------------
# Submodules (JUCE, modules/melatonin_blur)
# ------------------------------------------------------------------------------
if [[ ! -f "${ROOT_DIR}/JUCE/CMakeLists.txt" || ! -f "${ROOT_DIR}/modules/melatonin_blur/CMakeLists.txt" ]]; then
    echo "==> Initialising submodules"
    git -C "${ROOT_DIR}" submodule update --init --recursive
fi

if [[ -z "${JOBS}" ]]; then
    if command -v nproc >/dev/null 2>&1; then
        JOBS="$(nproc)"
    elif [[ "$(uname -s)" == "Darwin" ]]; then
        JOBS="$(sysctl -n hw.ncpu)"
    else
        JOBS="${NUMBER_OF_PROCESSORS:-4}"
    fi
fi

# CMake can't switch generators in an existing build dir - wipe it if needed.
if [[ -f "${BUILD_DIR}/CMakeCache.txt" ]]; then
    CACHED_GENERATOR="$(grep -E '^CMAKE_GENERATOR:INTERNAL=' "${BUILD_DIR}/CMakeCache.txt" | cut -d= -f2 || true)"
    if [[ -n "${GENERATOR}" && "${CACHED_GENERATOR}" != "${GENERATOR}" ]]; then
        echo "==> Generator changed ('${CACHED_GENERATOR}' -> '${GENERATOR}')"
        CLEAN=1
    fi
fi

if [[ ${CLEAN} -eq 1 && -d "${BUILD_DIR}" ]]; then
    echo "==> Cleaning ${BUILD_DIR}"
    rm -rf "${BUILD_DIR}"
fi

CONFIGURE_ARGS=(-S "${ROOT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE="${CONFIG}")
[[ -n "${GENERATOR}" ]] && CONFIGURE_ARGS+=(-G "${GENERATOR}")
[[ -n "${PLATFORM}" ]]  && CONFIGURE_ARGS+=(-A "${PLATFORM}")
echo "==> Configuring (${CONFIG}${GENERATOR:+, ${GENERATOR}})"
"${CMAKE_BIN}" "${CONFIGURE_ARGS[@]}"

echo "==> Building with ${JOBS} jobs"
"${CMAKE_BIN}" --build "${BUILD_DIR}" --config "${CONFIG}" --parallel "${JOBS}"

ARTEFACTS_DIR="${BUILD_DIR}/LostWorld_artefacts/${CONFIG}"
echo "==> Done. Artefacts:"
if [[ -d "${ARTEFACTS_DIR}" ]]; then
    ls -1 "${ARTEFACTS_DIR}"
    echo "    (${ARTEFACTS_DIR})"
else
    echo "    ${BUILD_DIR}/LostWorld_artefacts"
fi
