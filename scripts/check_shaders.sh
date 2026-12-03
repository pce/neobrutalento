#!/usr/bin/env bash

set -euo pipefail

for f in $(find assets/shadersi/es100 -name "*.glsl" ! -path "*/common/*"); do
    glslangValidator -S frag --stdin -e main < <(printf "#version 100\nprecision highp float;\n"; cat "$f") > /dev/null
done

echo "All shaders passed GLSL ES 1.00 validation!"

