#!/usr/bin/env bash
set -euo pipefail

# Usage:
#   ./scripts/compile_slang.sh           # Incremental build (only compiles missing or outdated targets)
#   ./scripts/compile_slang.sh --force   # Overwrite all existing targets
#   ./scripts/compile_slang.sh --clean   # Wipe generated backend directories and rebuild from Slang

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "${SCRIPT_DIR}"

BASE="assets/shaders"
SLANG_DIR="${BASE}/slang"
BACKENDS=(glsl_330 glsl_es vulkan vulkan_es metal)

CLEAN_MODE=0
FORCE_MODE=0

for arg in "$@"; do
    case "${arg}" in
        --clean) CLEAN_MODE=1 ;;
        --force) FORCE_MODE=1 ;;
        -h|--help)
            echo "Usage: $0 [--clean] [--force]"
            echo "  (default)  Only compiles targets that are missing or older than the .slang source."
            echo "  --force    Overwrites all generated shader outputs."
            echo "  --clean    Removes all generated backend shader outputs before compiling."
            exit 0
            ;;
        *)
            echo "Unknown option: ${arg} (use --clean or --force)"
            exit 1
            ;;
    esac
done

# Auto-locate slangc from PATH or VULKAN_SDK
SLANGC_BIN="$(command -v slangc || true)"
if [[ -z "${SLANGC_BIN}" && -n "${VULKAN_SDK:-}" && -x "${VULKAN_SDK}/bin/slangc" ]]; then
    SLANGC_BIN="${VULKAN_SDK}/bin/slangc"
fi

if [[ -z "${SLANGC_BIN}" ]]; then
    echo "Error: 'slangc' not found in PATH or \$VULKAN_SDK/bin."
    exit 1
fi

if [[ "${CLEAN_MODE}" -eq 1 ]]; then
    echo "=== Cleaning generated shader backends ==="
    for b in "${BACKENDS[@]}"; do
        if [[ -d "${BASE}/${b}" ]]; then
            find "${BASE}/${b}" -type f \( -name "*.glsl" -o -name "*.spv" -o -name "*.metal" \) -delete
        fi
    done
    FORCE_MODE=1
fi

should_build() {
    local src="$1"
    local out="$2"
    [[ "${FORCE_MODE}" -eq 1 || ! -f "${out}" || "${src}" -nt "${out}" ]]
}

compiled_count=0
skipped_count=0

compile_stage() {
    local src="$1"
    local sub_dir="$2"
    local out_stem="$3"
    local stage="$4"
    local entry="$5"

    # 1. Desktop OpenGL 3.3 (glsl_330)
    local out_gl330="${BASE}/glsl_330/${sub_dir}/${out_stem}.glsl"
    if should_build "${src}" "${out_gl330}"; then
        mkdir -p "$(dirname "${out_gl330}")"
        "${SLANGC_BIN}" "${src}" -I "${SLANG_DIR}/common" -target glsl -profile glsl_330 \
            -stage "${stage}" -entry "${entry}" -o "${out_gl330}"
        ((++compiled_count))
    else
        ((++skipped_count))
    fi

    # 2. WebGL 2 / GLSL ES 3.00 (glsl_es)
    local out_gles="${BASE}/glsl_es/${sub_dir}/${out_stem}.glsl"
    if should_build "${src}" "${out_gles}"; then
        mkdir -p "$(dirname "${out_gles}")"
        "${SLANGC_BIN}" "${src}" -I "${SLANG_DIR}/common" -target glsl -profile glsl_330 \
            -stage "${stage}" -entry "${entry}" -o "${out_gles}"
        perl -i -pe 's/^#version 330.*/#version 300 es\nprecision highp float;\nprecision highp int;/' "${out_gles}"
        ((++compiled_count))
    else
        ((++skipped_count))
    fi

    # 3. Vulkan Desktop SPIR-V + GLSL 450 (vulkan)
    local out_spv="${BASE}/vulkan/${sub_dir}/${out_stem}.spv"
    local out_vk_glsl="${BASE}/vulkan/${sub_dir}/${out_stem}.glsl"
    if should_build "${src}" "${out_spv}"; then
        mkdir -p "$(dirname "${out_spv}")"
        "${SLANGC_BIN}" "${src}" -I "${SLANG_DIR}/common" -target spirv -profile spirv_1_5 \
            -stage "${stage}" -entry "${entry}" -o "${out_spv}"
        "${SLANGC_BIN}" "${src}" -I "${SLANG_DIR}/common" -target glsl -profile glsl_450 \
            -stage "${stage}" -entry "${entry}" -o "${out_vk_glsl}"
        ((++compiled_count))
    else
        ((++skipped_count))
    fi

    # 4. Vulkan Mobile ES SPIR-V (vulkan_es)
    local out_vkes="${BASE}/vulkan_es/${sub_dir}/${out_stem}.spv"
    if should_build "${src}" "${out_vkes}"; then
        mkdir -p "$(dirname "${out_vkes}")"
        "${SLANGC_BIN}" "${src}" -I "${SLANG_DIR}/common" -target spirv -profile spirv_1_3 \
            -stage "${stage}" -entry "${entry}" -o "${out_vkes}"
        ((++compiled_count))
    else
        ((++skipped_count))
    fi

    # 5. Apple Metal MSL (metal)
    local out_metal="${BASE}/metal/${sub_dir}/${out_stem}.metal"
    if should_build "${src}" "${out_metal}"; then
        mkdir -p "$(dirname "${out_metal}")"
        "${SLANGC_BIN}" "${src}" -I "${SLANG_DIR}/common" -target metal \
            -stage "${stage}" -entry "${entry}" -o "${out_metal}"
        ((++compiled_count))
    else
        ((++skipped_count))
    fi
}

echo "=== Compiling Slang shaders (${SLANGC_BIN}) ==="

while IFS= read -r src; do
    rel="${src#${SLANG_DIR}/}"
    # Skip library/interface modules under common/ that have no shader entry points
    [[ "${rel}" == common/* ]] && continue

    sub_dir="$(dirname "${rel}")"
    [[ "${sub_dir}" == "." ]] && sub_dir="world"
    stem="$(basename "${rel}" .slang)"

    # Detect vertex entry point ([shader("vertex")])
    if grep -q '\[shader("vertex")\]' "${src}"; then
        v_entry="vs_main"
        grep -q 'main(' "${src}" && ! grep -q 'vs_main(' "${src}" && v_entry="main"
        v_stem="${stem}"
        [[ "${v_stem}" != *vert* ]] && v_stem="${stem}_vert"
        compile_stage "${src}" "${sub_dir}" "${v_stem}" "vertex" "${v_entry}"
    fi

    # Detect fragment entry point ([shader("fragment")])
    if grep -q '\[shader("fragment")\]' "${src}"; then
        f_entry="main"
        grep -q 'fs_main(' "${src}" && f_entry="fs_main"
        compile_stage "${src}" "${sub_dir}" "${stem}" "fragment" "${f_entry}"
    fi
done < <(find "${SLANG_DIR}" -name "*.slang" | sort)

echo "Done! Compiled: ${compiled_count} | Up-to-date (skipped): ${skipped_count}"
