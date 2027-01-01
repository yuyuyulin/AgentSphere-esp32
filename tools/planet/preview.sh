#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build
dir=main/ui/round_amoled/planet
"${CXX:-clang++}" --target=wasm32 -std=c++17 -O3 -fno-exceptions -fno-builtin -nostdlib \
    -Wl,--no-entry -Wl,--export-all -Imain main/planet/game.cc "$dir/view.cc" tools/planet/preview.cc -o build/planet.wasm
node - <<'JS'
const fs=require('fs');
const html=fs.readFileSync('tools/planet/preview.html','utf8')
    .replace('@wasm@',fs.readFileSync('build/planet.wasm','base64'))
    .replace('@atlas@',fs.readFileSync('main/ui/round_amoled/planet/planet.atlas','base64'))
    .replace('@license@',fs.readFileSync('main/ui/fonts/LICENSE-SourceHanSansSC.txt','utf8'));
fs.writeFileSync('build/PocketPlanet.html',html);
JS
