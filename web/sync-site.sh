#!/bin/sh
# Copies the Web build into the site (docs/assets/synth/), which GitHub Pages
# serves as is: Pages builds Jekyll but not WebAssembly, so the build output is
# committed. CI rebuilds it and fails if the committed copy is stale.
#
#   web/sync-site.sh [build-web/web/dist]
set -eu
dist=${1:-build-web/web/dist}
here=$(cd "$(dirname "$0")/.." && pwd)
for f in resonant.wasm resonant-synth.js resonant-processor.js; do
  cp "$dist/$f" "$here/docs/assets/synth/$f"
done
echo "docs/assets/synth updated from $dist"
