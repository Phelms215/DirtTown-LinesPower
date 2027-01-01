#!/bin/bash
# Makes the models and the station's items of Lines & Power: build/lines_power and build/lines_power_items. "./build.sh check" also
# runs the checker and builds the example of the SDK, build/lines_power_example, "./build.sh preview" draws the pictures into build/preview,
# "./build.sh zip" packs the download.
set -e; cd "$(dirname "$0")"
ITEMS=build/lines_power_items/official/lines_power; MODELS=build/lines_power/lines_power_models
rm -rf build/lines_power build/lines_power_items build/lines_power_example; mkdir -p "$ITEMS" "$MODELS"

./dll.sh "$([ "$1" != check ] || echo example)"
cp build-dll/lines_power.dll mod/*.toml build/lines_power/
[ "$1" != check ] || { mkdir -p build/lines_power_example; cp build-dll/lines_power_example.dll sdk/example/mod.toml build/lines_power_example/; }

# The loader takes a folder with "official" in it for items alone and leaves its .dll out, so the items have a folder of their own
python3 tools/models.py "$MODELS" "$ITEMS"
cat > build/lines_power_items/mod.toml <<'T'
name = "Lines & Power, station items"
version = "0.3.0"
author = "Phelms215"
description = "The trucks, trailers, poles, transformers and power hookups at the station. Belongs to Lines & Power."
loader = "4.0"
T
! grep -hE '^id = ".*_[0-9]+"' "$ITEMS/mod.toml" || { echo "the game refuses items whose name ends in _ and digits"; exit 1; }
for f in "$ITEMS"/* "$MODELS"/*; do case "$(basename "$f")" in lp_*|mod.toml|figures.toml) ;; *) echo "$f must start with lp_"; exit 1;; esac; done
python3 tools/docs.py "$MODELS" "$ITEMS" docs/items.md
echo "built build/lines_power and build/lines_power_items"
[ "$1" != check ] || python3 tools/check.py "$MODELS" "$ITEMS"
[ "$1" != preview ] || python3 tools/preview.py "$MODELS" "$ITEMS" build/preview
python3 tools/packs.py build/lines_power_items/official lines_power tools/packs.txt      # the game takes 32 items in one pack
[ "$1" != zip ] || python3 tools/pack.py
