# Building for WebAssembly (WASM)

This guide covers building the AllegroProject for WebAssembly using Emscripten.

## Prerequisites

### Option 1: Install Emscripten via Homebrew (macOS)

```bash
brew install emscripten
# Source the environment
source /opt/homebrew/opt/emscripten/libexec/emsdk_env.sh
# or
source /usr/local/opt/emscripten/libexec/emsdk_env.sh
```

### Option 2: Install Emscripten via Emscripten SDK

```bash
# Clone emsdk
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk

# Install and activate latest version
./emsdk install latest
./emsdk activate latest

# Source the environment (add to ~/.bashrc for persistence)
source ./emsdk_env.sh

# Go back to your project
cd /path/to/your/project
```

### Option 3: Install Emscripten via apt (Linux)

```bash
# Install dependencies
sudo apt-get update
sudo apt-get install -y \
    emscripten \
    cmake \
    build-essential \
    git

# Source the environment
source /usr/share/emscripten/emsdk_env.sh
```

### Option 4: Use emsdk from PATH (if already in PATH)

```bash
# If emsdk is already installed and in your PATH, just source it
source /path/to/emsdk/emsdk_env.sh
```

## Build Instructions

### Quick Build (Recommended)

```bash
# From project root
./scripts/build_web.sh
```

### Manual Build

```bash
# Create build directory
mkdir -p build_web
cd build_web

# Configure with Emscripten
emcmake cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DWANT_X11=OFF \
    -DWANT_NATIVE_DIALOG=OFF \
    -DWANT_FLAC=OFF \
    -DWANT_OPUS=OFF \
    -DWANT_DUMB=OFF \
    -DALLEGRO_SDL=ON \
    -DSDL2_INCLUDE_DIR=$(dirname $(which emcc))/cache/sysroot/include

# Build
cmake --build . -t al_example

# Copy assets
cp -r ../assets/* .
```

### Build All Examples

```bash
# From build_web directory
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DWANT_X11=OFF \
    -DWANT_NATIVE_DIALOG=OFF \
    -DWANT_FLAC=OFF \
    -DWANT_OPUS=OFF \
    -DWANT_DUMB=OFF \
    -DALLEGRO_SDL=ON \
    -DSDL2_INCLUDE_DIR=$(dirname $(which emcc))/cache/sysroot/include

cmake --build . -j$(nproc)
```

## Running the Game

### Local Development Server

```bash
# From project root
python3 -m http.server -d build_web 8080

# Then open http://localhost:8080/al_example.html in your browser
```

### Production Deployment

For production, you may want to:
1. Build with optimizations enabled (already set to Release)
2. Use a production web server (nginx, Apache, etc.)
3. Consider using a WASM bundler for better performance

## Troubleshooting

### "emcmake not found"

Install Emscripten using one of the methods above, then source the environment.

### "Cannot find -lallegro_ttf"

This is a known issue with Emscripten and FreeType. You have two options:

**Option 1: Install FreeType for Emscripten**
```bash
# Install emscripten-flac and emscripten-opus for better audio support
emcmake cmake .. -DENABLE_FLAC=ON -DENABLE_OPUS=ON
```

**Option 2: Make allegro_ttf optional** (Already handled in CMakeLists.txt)

The CMakeLists.txt now conditionally links allegro_ttf:
```cmake
if(TARGET allegro_ttf)
  target_link_libraries(engine_core PUBLIC allegro_ttf)
endif()
```

### "SDL2 not found"

Emscripten auto-detects SDL2 from its sysroot. If it fails:

```bash
# Set SDL2 include directory explicitly
SDL2_INCLUDE_DIR=$(dirname $(which emcc))/cache/sysroot/include
emcmake cmake .. -DSDL2_INCLUDE_DIR="$SDL2_INCLUDE_DIR"
```

### "Cannot find -lstdc++"

Emscripten doesn't need stdc++ for C++11/14/17/23. If you get this error:

```bash
# Add this to your CMakeLists.txt
target_link_libraries(your_target PRIVATE stdc++_shared)
```

### "Cannot find -lstdc++fs"

For C++23 std::format support:

```bash
# Add this to your CMakeLists.txt
target_link_libraries(your_target PRIVATE stdc++fs)
```

### "Cannot find -lstdc++static"

If you're using static linking:

```bash
# Add this to your CMakeLists.txt
target_link_libraries(your_target PRIVATE stdc++_static)
```

### "Cannot find -lstdc++fs"

For C++23 std::format support:

```bash
# Add this to your CMakeLists.txt
target_link_libraries(your_target PRIVATE stdc++fs)
```

### "Cannot find -lstdc++"

For C++23 std::format support:

```bash
# Add this to your CMakeLists.txt
target_link_libraries(your_target PRIVATE stdc++_shared)
```

## Project-Specific Notes

### CMakeLists.txt Modifications

For this project, ensure your CMakeLists.txt includes:

```cmake
# For WebAssembly
if(EMSCRIPTEN)
  set_target_properties(${TARGET_NAME} PROPERTIES SUFFIX ".html")
  target_link_options(${TARGET_NAME} PRIVATE
    "-sUSE_FREETYPE=1"
    "-sUSE_VORBIS=1"
    "-sUSE_OGG=1"
    "-sUSE_LIBJPEG=1"
    "-sUSE_LIBPNG=1"
    "-sMAX_WEBGL_VERSION=2"
    "-sFULL_ES3=1"
    "-sASYNCIFY=1"
    "-sALLOW_MEMORY_GROWTH=1"
    "-sTOTAL_MEMORY=268435456"
    "--preload-file=${CMAKE_CURRENT_SOURCE_DIR}/assets@/assets"
  )
endif()
```

### src/core/app.hpp Modifications

```cpp
// Guard TTF initialization
#ifdef HAS_ALLEGRO_TTF
al_init_ttf_addon();
#endif
```

### src/core/assets.hpp Modifications

```cpp
// Guard TTF font loading
#ifdef HAS_ALLEGRO_TTF
al_load_ttf_font(...);
#endif
```

## Performance Tips

1. **Use Release build type** (already set by default)
2. **Enable ASYNCIFY** for better JavaScript interop
3. **Set appropriate TOTAL_MEMORY** (256MB is a good starting point)
4. **Enable ALLOW_MEMORY_GROWTH** for games with dynamic memory needs
5. **Use -O3** for maximum optimization
6. **Consider using -sWASM=1** for better WASM support (Emscripten 3.1.45+)

## File Structure After Build

```
build_web/
├── al_example.html
├── al_example.js
├── al_example.wasm
├── al_example.data
└── assets/
    ├── shader/
    │   ├── default_vert.glsl
    │   ├── bg.glsl
    │   └── pp_fx.glsl
    └── audio/
        └── ...

dist_web/
├── al_example.html
├── al_example.js
├── al_example.wasm
└── al_example.data
```

## Debugging

### Enable Debug Symbols

```bash
emcmake cmake .. -DCMAKE_BUILD_TYPE=Debug
```

### Enable Emscripten Debug

```bash
# In emsdk_env.sh, set:
EMSCRIPTEN_DEBUG=1
```

### View WASM Errors

```bash
# Enable verbose output
emcmake cmake .. -DCMAKE_VERBOSE_MAKEFILE=ON
```

## Browser Compatibility

WebAssembly games work on:
- Chrome/Chromium (88+)
- Firefox (88+)
- Safari (16.4+)
- Edge (88+)

## Next Steps

After building, you can:
1. Test the game in your browser
2. Deploy to a web server
3. Share the game with others
4. Continue developing new features

## See Also

- [Emscripten Documentation](https://emscripten.org/docs/getting_started/)
- [Emscripten GitHub](https://github.com/emscripten-core/emscripten)
- [Allegro 5 Emscripten Support](https://liballeg.org/allegro5/5.2.10.0/html/allegro5.html)
