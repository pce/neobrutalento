

# Native build
cmake --build build_native --target forest_jumper -j$(nproc)
./build_native/forest_jumper

# WebAssembly build (produces dist_web/forest_jumper.html)
./scripts/build_web.sh



