#!/usr/bin/env bash
# Build a separate portable preview without installing over a development copy.
set -euo pipefail
[[ "${MSYSTEM:-}" == UCRT64 ]] || { echo 'Run from MSYS2 UCRT64.' >&2; exit 1; }
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="${XRM64_RELEASE_BUILD_DIR:-$ROOT/Build/Release/Windows-build}"
STAGE="$ROOT/Build/Release/Windows-stage"
LIGHTNING_HEADERS="$ROOT/Source/3rdParty/mupen64plus-rsp-parallel/lightning/include"
if [[ ! -f "$LIGHTNING_HEADERS/lightning.h" ]]; then
  sed "s|@MAYBE_INCLUDE_STDINT_H@|#include <stdint.h>|" "$LIGHTNING_HEADERS/lightning.h.in" > "$LIGHTNING_HEADERS/lightning.h"
fi
cmake -S "$ROOT" -B "$BUILD" -G 'MSYS Makefiles' \
  -DCMAKE_BUILD_TYPE=Release -DRMG_XR=ON -DPORTABLE_INSTALL=ON \
  -DXRM64_VERSION="$(tr -d '\r\n' < "$ROOT/VERSION")" \
  -DUPDATER=ON -DXRM64_UPDATER_REHEARSAL=OFF -DXRM64_DEV_INTERPOLATION=OFF -DVRU=OFF -DUSE_ANGRYLION=OFF -DUSE_CCACHE=OFF
cmake --build "$BUILD" --parallel "${RMGXR_JOBS:-6}"
cmake --install "$BUILD" --prefix "$STAGE" --strip
echo "Staged preview: $STAGE/Bin/Release"
