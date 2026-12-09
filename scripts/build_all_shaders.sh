#!/bin/bash
# Build All Shaders for Multiple Platforms
# Compiles shaders from glsl_330 to Vulkan (SPIR-V), Metal (.metal), and GLSL ES 1.00 (.glsl)

set -e

# Configuration
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BASE_SHADER_DIR="${BASE_SHADER_DIR:-$PROJECT_ROOT/assets/shaders}"
SOURCE_DIR="${SOURCE_DIR:-$BASE_SHADER_DIR/glsl_330}"
PLATFORM="${PLATFORM:-all}"
OUTPUT_DIR=""

# Normalize SOURCE_DIR to remove trailing slashes
SOURCE_DIR="${SOURCE_DIR%/}"

usage() {
    echo "Build All Shaders for Multiple Platforms"
    echo ""
    echo "Usage: $0 [options]"
    echo ""
    echo "Options:"
    echo "  -p, --platform <platform>  Target platform: vulkan, metal, glsl_es, or all (default: all)"
    echo "  -s, --shader-dir <dir>     Source GLSL 330 directory (default: assets/shaders/glsl_330)"
    echo "  -o, --output <dir>         Override output directory (only valid when building a single platform)"
    echo "  -h, --help                 Show this help"
    exit 0
}

while [[ $# -gt 0 ]]; do
    case $1 in
        -p|--platform)
            PLATFORM="$2"
            shift 2
            ;;
        -o|--output)
            OUTPUT_DIR="$2"
            shift 2
            ;;
        -s|--shader-dir)
            SOURCE_DIR="$2"
            shift 2
            ;;
        -h|--help)
            usage
            ;;
        *)
            echo "Unknown option: $1"
            usage
            ;;
    esac
done

# Verify tools
if ! command -v glslc &> /dev/null; then
    echo "Error: glslc not found in PATH"
    exit 1
fi

if [[ "$PLATFORM" != "vulkan" ]] && ! command -v spirv-cross &> /dev/null; then
    echo "Error: spirv-cross is required to generate Metal or GLSL ES 100 shaders"
    exit 1
fi

# Find all .glsl files safely (handles spaces in paths)
SHADERS=()
while IFS= read -r -d '' file; do
    SHADERS+=("$file")
done < <(find "$SOURCE_DIR" -name "*.glsl" -type f -print0 | sort -z)

if [[ ${#SHADERS[@]} -eq 0 ]]; then
    echo "Error: No .glsl shaders found in $SOURCE_DIR"
    exit 1
fi

echo "Found ${#SHADERS[@]} shader files in $SOURCE_DIR"

# Helper: Compile GLSL 330 -> Vulkan SPIR-V
compile_vulkan() {
    local dest_root="$1"
    echo ""
    echo "=== Compiling to Vulkan SPIR-V ($dest_root) ==="
    for shader in "${SHADERS[@]}"; do
        rel_path="${shader#$SOURCE_DIR/}"
        filename=$(basename "$shader")
        out_file="$dest_root/${rel_path%.glsl}.spv"
        mkdir -p "$(dirname "$out_file")"

        # Determine shader stage from filename
        if [[ "$filename" == *"vert"* ]]; then
            stage="vertex"
        elif [[ "$filename" == *"frag"* ]]; then
            stage="fragment"
        elif [[ "$filename" == *"comp"* ]]; then
            stage="compute"
        else
            # Default to fragment for post-processing and other shaders
            stage="fragment"
        fi

        echo "  [Vulkan] $rel_path -> ${rel_path%.glsl}.spv"
        glslc --target-env=vulkan1.0 -fshader-stage="$stage" -I"$SOURCE_DIR" -o "$out_file" "$shader"
    done
}

# Helper: Cross-compile SPIR-V -> Metal (.metal)
compile_metal() {
    local spv_root="$1"
    local dest_root="$2"
    echo ""
    echo "=== Cross-compiling SPIR-V to Metal ($dest_root) ==="
    while IFS= read -r -d '' spv; do
        rel_path="${spv#$spv_root/}"
        out_file="$dest_root/${rel_path%.spv}.metal"
        mkdir -p "$(dirname "$out_file")"

        echo "  [Metal] $rel_path -> ${rel_path%.spv}.metal"
        spirv-cross "$spv" --msl --output "$out_file"
    done < <(find "$spv_root" -name "*.spv" -type f | sort -z)
}

# Helper: Cross-compile SPIR-V -> GLSL ES 1.00 (.glsl)
compile_glsl_es() {
    local spv_root="$1"
    local dest_root="$2"
    echo ""
    echo "=== Cross-compiling SPIR-V to GLSL ES 1.00 ($dest_root) ==="
    while IFS= read -r -d '' spv; do
        rel_path="${spv#$spv_root/}"
        out_file="$dest_root/${rel_path%.spv}.glsl"
        mkdir -p "$(dirname "$out_file")"

        echo "  [GLSL ES 100] $rel_path -> ${rel_path%.spv}.glsl"
        spirv-cross "$spv" --version 100 --es --output "$out_file"
    done < <(find "$spv_root" -name "*.spv" -type f | sort -z)
}

# Execute pipeline
VULKAN_OUT="${OUTPUT_DIR:-$BASE_SHADER_DIR/vulkan}"

case "$PLATFORM" in
    vulkan)
        compile_vulkan "$VULKAN_OUT"
        ;;
    metal)
        TEMP_SPV=$(mktemp -d)
        trap 'rm -rf "$TEMP_SPV"' EXIT
        compile_vulkan "$TEMP_SPV"
        compile_metal "$TEMP_SPV" "${OUTPUT_DIR:-$BASE_SHADER_DIR/metal}"
        ;;
    glsl_es|web)
        TEMP_SPV=$(mktemp -d)
        trap 'rm -rf "$TEMP_SPV"' EXIT
        compile_vulkan "$TEMP_SPV"
        compile_glsl_es "$TEMP_SPV" "${OUTPUT_DIR:-$BASE_SHADER_DIR/glsl_es}"
        ;;
    all)
        compile_vulkan "$BASE_SHADER_DIR/vulkan"
        compile_metal "$BASE_SHADER_DIR/vulkan" "$BASE_SHADER_DIR/metal"
        compile_glsl_es "$BASE_SHADER_DIR/vulkan" "$BASE_SHADER_DIR/glsl_es"
        ;;
    *)
        echo "Error: Invalid platform '$PLATFORM'"
        usage
        ;;
esac

echo ""
echo "Build complete!"
