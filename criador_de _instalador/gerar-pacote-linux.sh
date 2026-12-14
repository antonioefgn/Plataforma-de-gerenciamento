#!/usr/bin/env bash
set -euo pipefail

raiz="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
build="$raiz/build/linux-release"

cmake -S "$raiz" -B "$build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --parallel
cpack --config "$build/CPackConfig.cmake" -B "$raiz/dist/linux"

echo "Pacotes criados em: $raiz/dist/linux"
