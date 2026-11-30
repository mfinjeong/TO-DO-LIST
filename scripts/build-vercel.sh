#!/bin/sh
set -eu

cd "$(dirname "$0")/.."

if ! command -v emcc >/dev/null 2>&1; then
    sdk_version=4.0.23
    sdk_dir=$(mktemp -d)
    trap 'rm -rf "$sdk_dir"' EXIT
    curl -fsSL "https://github.com/emscripten-core/emsdk/archive/refs/tags/${sdk_version}.tar.gz" \
        -o "$sdk_dir/emsdk.tar.gz"
    tar -xzf "$sdk_dir/emsdk.tar.gz" -C "$sdk_dir" --strip-components=1
    "$sdk_dir/emsdk" install "$sdk_version"
    "$sdk_dir/emsdk" activate "$sdk_version" --embedded
    export PATH="$sdk_dir/upstream/emscripten:$PATH"
fi

mkdir -p dist
sed '/<title>/i\
  <meta name="todo-runtime" content="wasm">
' web/index.html > dist/index.html
cp web/style.css web/app.js web/browser-api.mjs dist/
emcc -std=c11 -Wall -Wextra -O2 -DWEB_MODE -DWASM_MODE \
    --no-entry -sMODULARIZE -sEXPORT_ES6 -sALLOW_MEMORY_GROWTH \
    -sEXPORTED_RUNTIME_METHODS=ccall \
    to_do_list.c -o dist/todo.mjs
