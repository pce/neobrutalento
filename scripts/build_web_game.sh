#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 ]]; then
    echo "Usage: $0 <game_name>"
    echo "Example: $0 wuxia3"
    exit 1
fi

GAME_NAME="$1"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "${SCRIPT_DIR}"

# 1. Auto-scaffold games/<game_name>/main.cpp if it does not exist yet
GAME_DIR="games/${GAME_NAME}"
if [[ ! -f "${GAME_DIR}/main.cpp" ]] && [[ ! -f "examples/${GAME_NAME}/main.cpp" ]]; then
    echo "=== Scaffolding new game at ${GAME_DIR}/main.cpp ==="
    mkdir -p "${GAME_DIR}"
    cat > "${GAME_DIR}/main.cpp" << 'EOF'
// @tag: GAME // C++23
// @title: NEW GAME
// @desc: Standalone Allegro 5 + EnTT WebAssembly game.

#include "core/app.hpp"
#include "core/str_fmt.hpp"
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

# 2. Ensure build_web is configured (reusing build_web.sh logic if not yet configured)
BUILD_DIR="build_web"
if [[ ! -f "${BUILD_DIR}/build.ninja" && ! -f "${BUILD_DIR}/Makefile" ]]; then
    echo "=== Initial Web CMake Configure ==="
    EM_CACHE_DIR="$(em-config CACHE)"
    SDL2_INC="${EM_CACHE_DIR}/sysroot/include/SDL2"
    SDL2_LIB="${EM_CACHE_DIR}/sysroot/lib/wasm32-emscripten/libSDL2.a"
    [[ ! -f "${SDL2_LIB}" ]] && SDL2_LIB="${EM_CACHE_DIR}/sysroot/lib/libSDL2.a"
    FT_INC="${EM_CACHE_DIR}/sysroot/include/freetype2"
    FT_LIB="${EM_CACHE_DIR}/sysroot/lib/wasm32-emscripten/libfreetype.a"
    [[ ! -f "${FT_LIB}" ]] && FT_LIB="${EM_CACHE_DIR}/sysroot/lib/libfreetype.a"

    embuilder build sdl2 freetype ogg vorbis
    emcmake cmake -B "${BUILD_DIR}" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
        -DALLEGRO_SDL=ON \
        -DSDL2_INCLUDE_DIR="${SDL2_INC}" \
        -DSDL2_LIBRARY="${SDL2_LIB}" \
        -DWANT_FONT=ON -DWANT_TTF=ON -DFREETYPE_FOUND=TRUE \
        -DFREETYPE_INCLUDE_DIRS="${FT_INC}" -DFREETYPE_LIBRARIES="${FT_LIB}" \
        -DWANT_ALLOW_SSE=OFF -DWANT_X11=OFF -DWANT_NATIVE_DIALOG=OFF \
        -DWANT_FLAC=OFF -DWANT_OPUS=OFF -DWANT_DUMB=OFF
fi

# 3. Compile ONLY the requested target (does NOT build other examples or web_index)
echo "=== Building Single Target: ${GAME_NAME} ==="
NPROC=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
cmake --build "${BUILD_DIR}" --target "${GAME_NAME}" -j"${NPROC}"

# 4. Package as a standalone deployable folder where the game IS index.html
OUT_DIR="dist_games/${GAME_NAME}"
rm -rf "${OUT_DIR}"
mkdir -p "${OUT_DIR}"

cp "${BUILD_DIR}/${GAME_NAME}.html" "${OUT_DIR}/index.html"
cp "${BUILD_DIR}/${GAME_NAME}.js"   "${OUT_DIR}/"
cp "${BUILD_DIR}/${GAME_NAME}.wasm" "${OUT_DIR}/"
cp "${BUILD_DIR}/${GAME_NAME}.data" "${OUT_DIR}/" 2>/dev/null || true
cp "${SCRIPT_DIR}/web/theme.css"    "${OUT_DIR}/theme.css"

# Hide the "[<- INDEX]" button in standalone single-game mode
sed -i.bak 's|<a id="back-link".*</a>||' "${OUT_DIR}/index.html" && rm -f "${OUT_DIR}/index.html.bak"

echo "Done! Standalone game ready at: ${OUT_DIR}/index.html"
echo "Test locally: python3 -m http.server -d ${OUT_DIR} 8080"
