#!/bin/bash
# Regenerates custom-xion/mavlink/generated/ from xion.xml + xion_gcs.xml.
#
# Run this whenever xion.xml changes, or when QGC_MAVLINK_GIT_TAG (the
# c_library_v2 pin in cmake/CustomOptions.cmake) is moved: xion_gcs.h holds the
# checksum table for *every* message, so it has to match the pinned library.
#
# Needs: pip install pymavlink lxml
# Usage: ./generate.sh [path to the fetched c_library_v2]
#        default: the copy CPM fetched into ../../build-xion/cpm_modules/mavlink
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
MAVLIB=${1:-$(ls -d "$HERE"/../../build-xion/cpm_modules/mavlink/*/ 2>/dev/null | head -1)}
[ -d "$MAVLIB/message_definitions" ] || { echo "c_library_v2 not found (configure build-xion first, or pass its path)"; exit 1; }
MAVGEN=$(command -v mavgen.py) || { echo "mavgen.py not found: pip install pymavlink lxml"; exit 1; }

TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
mkdir "$TMP/defs"
cp "$MAVLIB"/message_definitions/*.xml "$TMP/defs/"
cp "$HERE/xion.xml" "$HERE/xion_gcs.xml" "$TMP/defs/"
python3 "$MAVGEN" --lang C --wire-protocol 2.0 --output "$TMP/out" "$TMP/defs/xion_gcs.xml" > "$TMP/log" 2>&1 || { cat "$TMP/log"; exit 1; }

rm -rf "$HERE/generated"
mkdir -p "$HERE/generated"
cp -r "$TMP/out/xion" "$TMP/out/xion_gcs" "$HERE/generated/"
rm -f "$HERE"/generated/*/testsuite.h
# Helpers the pinned (older) c_library_v2 does not have yet, see mav_array_compat.h
cp "$HERE/mav_array_compat.h" "$HERE/generated/xion/"
sed -i 's|^#include "../protocol.h"$|#include "../protocol.h"\n#include "./mav_array_compat.h"|' "$HERE/generated/xion/xion.h"
grep -q mav_array_compat.h "$HERE/generated/xion/xion.h" || { echo "could not add mav_array_compat.h to xion.h"; exit 1; }
echo "Generated from $MAVLIB:"
grep -h "define MAVLINK_MSG_ID_ECM.* [0-9]*$" "$HERE"/generated/xion/mavlink_msg_*.h | grep -v "_LEN\|_CRC"
grep -h "_CRC [0-9]*$" "$HERE"/generated/xion/mavlink_msg_*.h
