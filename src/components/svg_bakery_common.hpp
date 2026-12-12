// src/components/svg_bakery_common.hpp
#pragma once
#include <cstdint>
#include <string>

enum class SvgBakePolicy : uint8_t {
    RuntimeMemoryOnly   = 0, // Always rasterize/triangulate in RAM; never touch disk
    LoadBakedOrBake     = 1, // Check baked_asset_uri first; if missing, bake and optionally persist
    ForceRebakeAndSave  = 2, // Re-generate from SVG and overwrite baked_asset_uri (desktop/tools)
    RequirePrebakedOnly = 3  // Strict WASM/production mode: fail fast if pre-baked asset is missing
};

enum class SvgBakeryStatus : uint8_t {
    Idle          = 0,
    Queued        = 1,
    LoadedBaked   = 2, // Loaded directly from pre-baked .pmesh or .png/.ktx2
    BakedAtRuntime= 3, // Generated from SVG on the fly (and cached if writable)
    Failed        = 4
};