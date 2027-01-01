#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT HUP INT TERM
c++ -std=c++17 -O1 -Wall -Wextra -Werror -Imain tests/planet/test.cc \
    main/ui/round_amoled/planet/view.cc main/planet/game.cc -o "$out/test"
"$out/test"
