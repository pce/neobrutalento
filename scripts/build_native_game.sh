#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 ]]; then
    echo "Usage: $0 <game_name> [linux|macos|windows|ios|tvos]"
    echo "Example: $0 wuxia3 macos"
    exit 1
fi

GAME_NAME="$1"
PLATFORM="${2:-auto}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "${SCRIPT_DIR}"

if [[ "${PLATFORM}" == "auto" ]]; then
    case "$(uname -s)" in
        Darwin) PLATFORM="macos" ;;
        Linux)  PLATFORM="linux" ;;
        MINGW*|MSYS*|CYGWIN*) PLATFORM="windows" ;;
        *)      PLATFORM="linux" ;;
    esac
fi

# 1. Auto-scaffold games/<game_name>/main.cpp + per-game assets folder if missing
GAME_DIR="games/${GAME_NAME}"
if [[ ! -f "${GAME_DIR}/main.cpp" ]] && [[ ! -f "examples/${GAME_NAME}/main.cpp" ]]; then
    echo "=== Scaffolding ${GAME_DIR}/main.cpp & ${GAME_DIR}/assets/ ==="
    mkdir -p "${GAME_DIR}/assets"
    cat > "${GAME_DIR}/main.cpp" << 'EOF'
// @tag: GAME // C++23
// @title: NEW GAME
// @desc: Cross-platform Allegro 5 + EnTT native & WASM game.

#include "core/app.hpp"
#include "world/visuals.hpp"

int main() {
    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            ctx.ui.theme.load_font_pack(ctx.assets, FontPack::BrutalistPixel);
            ctx.ui.font = ctx.ui.theme.font(FontRole::Body);
        },
        .on_update = [&](EngineContext& ctx, float dt) {
            (void)ctx; (void)dt;
        },
        .on_draw_world = [&](EngineContext& ctx) {
            world_gfx::render_all(ctx.registry, ctx.ui.theme);
        },
        .on_draw_ui = [&](EngineContext& ctx) {
            ctx.ui.begin_box(LayoutDir::VBox, {16, 16, 260, 56});
            ctx.ui.button("GAME READY", 40.0f, FontRole::Title);
            ctx.ui.end_box();
        }
    });
    return 0;
}
EOF
fi

BUILD_DIR="build_${PLATFORM}"
CMAKE_ARGS=(
    -DCMAKE_BUILD_TYPE=Release
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5
)

# Reuse fetched dependencies if available
for SRC_DIR in build_native/_deps build_macos/_deps build_linux/_deps; do
    if [[ -d "${SRC_DIR}/entt-src" ]]; then
        CMAKE_ARGS+=("-DFETCHCONTENT_SOURCE_DIR_ENTT=${SCRIPT_DIR}/${SRC_DIR}/entt-src")
        break
    fi
done
for SRC_DIR in build_native/_deps build_macos/_deps build_linux/_deps; do
    if [[ -d "${SRC_DIR}/allegro5-src" ]]; then
        CMAKE_ARGS+=("-DFETCHCONTENT_SOURCE_DIR_ALLEGRO5=${SCRIPT_DIR}/${SRC_DIR}/allegro5-src")
        break
    fi
done

case "${PLATFORM}" in
    linux)
        if command -v apt-get &> /dev/null && ! dpkg -s libxcursor-dev &> /dev/null 2>&1; then
            SUDO=""
            [[ "${EUID:-$(id -u)}" -ne 0 ]] && command -v sudo &> /dev/null && SUDO="sudo"
            ${SUDO} apt-get update && ${SUDO} apt-get install -y --no-install-recommends \
                libx11-dev libxcursor-dev libxrandr-dev libxinerama-dev libxi-dev \
                libgl1-mesa-dev libglu1-mesa-dev libfreetype6-dev libogg-dev libvorbis-dev libopenal-dev
        fi
        ;;
    macos)
        ;;
    ios)
        CMAKE_ARGS+=(
            -G Xcode
            -DCMAKE_SYSTEM_NAME=iOS
            "-DCMAKE_OSX_ARCHITECTURES=arm64"
            -DCMAKE_XCODE_ATTRIBUTE_ONLY_ACTIVE_ARCH=NO
        )
        ;;
    tvos)
        CMAKE_ARGS+=(
            -G Xcode
            -DCMAKE_SYSTEM_NAME=tvOS
            "-DCMAKE_OSX_ARCHITECTURES=arm64"
            -DCMAKE_XCODE_ATTRIBUTE_ONLY_ACTIVE_ARCH=NO
        )
        ;;
    windows)
        if [[ "$(uname -s)" == "Linux" ]] && command -v x86_64-w64-mingw32-g++ &> /dev/null; then
            CMAKE_ARGS+=(
                -DCMAKE_SYSTEM_NAME=Windows
                -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc
                -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++
            )
        fi
        ;;
esac

echo "=== Configuring ${PLATFORM} Build (${BUILD_DIR}) ==="
cmake -B "${BUILD_DIR}" "${CMAKE_ARGS[@]}"

echo "=== Building Single Target: ${GAME_NAME} (${PLATFORM}) ==="
NPROC=$(sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4)
cmake --build "${BUILD_DIR}" --config Release --target "${GAME_NAME}" -j"${NPROC}"

echo "Done! Output located in: ${BUILD_DIR}/"
