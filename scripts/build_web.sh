#!/usr/bin/env bash
set -euo pipefail

# Run from project root: /workspace or ~/projects/gamedev/allegro/proto
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PROJECT_ROOT="${SCRIPT_DIR}"
cd "${SCRIPT_DIR}"

# 0. Auto-install missing apt dependencies on Debian/Ubuntu Linux (containers/CI)
if command -v apt-get &> /dev/null; then
    MISSING_PKGS=()
    command -v emcmake &> /dev/null || MISSING_PKGS+=(emscripten)
    command -v cmake   &> /dev/null || MISSING_PKGS+=(cmake)
    command -v make    &> /dev/null || MISSING_PKGS+=(build-essential)
    command -v git     &> /dev/null || MISSING_PKGS+=(git)

    if [[ ${#MISSING_PKGS[@]} -gt 0 ]]; then
        echo "=== Installing missing apt dependencies: ${MISSING_PKGS[*]} ==="
        SUDO=""
        if [[ "${EUID:-$(id -u)}" -ne 0 ]] && command -v sudo &> /dev/null; then
            SUDO="sudo"
        fi
        ${SUDO} apt-get update
        ${SUDO} apt-get install -y --no-install-recommends "${MISSING_PKGS[@]}"
    fi
fi

# Auto-source emsdk if installed in standard locations and not yet in PATH
if ! command -v emcmake &> /dev/null; then
    for EMSDK_CANDIDATE in "$HOME/emsdk/emsdk_env.sh" "/usr/share/emscripten/emsdk_env.sh" "/opt/homebrew/opt/emscripten/libexec/emsdk_env.sh"; do
        if [[ -f "${EMSDK_CANDIDATE}" ]]; then
            # shellcheck disable=SC1090
            source "${EMSDK_CANDIDATE}"
            break
        fi
    done
fi

if ! command -v emcmake &> /dev/null; then
    echo "Error: 'emcmake' not found. Install via 'apt install emscripten' (Linux) or 'brew install emscripten' (macOS)."
    exit 1
fi

# 1. Ensure Emscripten's built-in SDL2, FreeType, Ogg & Vorbis ports are compiled into sysroot
echo "=== Building Emscripten Sysroot Ports (SDL2, FreeType, Ogg, Vorbis) ==="
embuilder build sdl2 freetype ogg vorbis

BUILD_DIR="build_web"
DIST_DIR="dist_web"

# Dynamically query em-config CACHE to resolve SDL2 & FreeType sysroot paths
EM_CACHE_DIR="$(em-config CACHE)"

SDL2_INC="${EM_CACHE_DIR}/sysroot/include/SDL2"
SDL2_LIB="${EM_CACHE_DIR}/sysroot/lib/wasm32-emscripten/libSDL2.a"
[[ ! -f "${SDL2_LIB}" ]] && SDL2_LIB="${EM_CACHE_DIR}/sysroot/lib/libSDL2.a"

FT_INC="${EM_CACHE_DIR}/sysroot/include/freetype2/freetype"
FT_LIB="${EM_CACHE_DIR}/sysroot/lib/wasm32-emscripten/libfreetype.a"
[[ ! -f "${FT_LIB}" ]] && FT_LIB="${EM_CACHE_DIR}/sysroot/lib/libfreetype.a"

# Reuse already-fetched EnTT sources from build_native/_deps if available
EXTRA_ARGS=()
if [[ -d "build_native/_deps/entt-src" ]]; then
    EXTRA_ARGS+=("-DFETCHCONTENT_SOURCE_DIR_ENTT=${PROJECT_ROOT}/build_native/_deps/entt-src")
fi

echo "=== Configuring WebAssembly Build (${BUILD_DIR}) ==="
emcmake cmake -B "${BUILD_DIR}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DALLEGRO_SDL=ON \
    -DSDL2_INCLUDE_DIR="${SDL2_INC}" \
    -DSDL2_LIBRARY="${SDL2_LIB}" \
    -DWANT_TTF=OFF \
    -DFREETYPE_FOUND=TRUE \
    -DFREETYPE_INCLUDE_DIRS="${FT_INC}" \
    -DFREETYPE_LIBRARIES="${FT_LIB}" \
    -DFREETYPE_INCLUDE_DIR_ft2build="${FT_INC}" \
    -DFREETYPE_INCLUDE_DIR_freetype2="${FT_INC}" \
    -DFREETYPE_LIBRARY="${FT_LIB}" \
    -DWANT_ALLOW_SSE=OFF \
    -DWANT_X11=OFF \
    -DWANT_NATIVE_DIALOG=OFF \
    -DWANT_FLAC=OFF \
    -DWANT_OPUS=OFF \
    -DWANT_DUMB=OFF \
    "${EXTRA_ARGS[@]}"

echo "=== Compiling WASM Targets ==="
NPROC=$(sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4)
cmake --build "${BUILD_DIR}" -j"${NPROC}"

echo "=== Packaging Web Bundles into ${DIST_DIR}/ ==="
rm -rf "${DIST_DIR}"
mkdir -p "${DIST_DIR}"
cp "${BUILD_DIR}"/*.html "${BUILD_DIR}"/*.js "${BUILD_DIR}"/*.wasm "${BUILD_DIR}"/*.data "${DIST_DIR}/" 2>/dev/null || true
cp "${SCRIPT_DIR}/web/index.html" "${DIST_DIR}/index.html" 2>/dev/null || true

echo "Done! Launch local server on host:"
echo "  python3 -m http.server -d ${DIST_DIR} 8080"
