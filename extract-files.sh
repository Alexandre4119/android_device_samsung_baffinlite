#!/bin/sh
#
# Pull the proprietary blobs listed in proprietary-files.txt off a running
# device (or from a system dump mounted at $SYSTEM_DUMP) into the vendor tree.
#
# Usage (works from any directory):
#     ./extract-files.sh              # pull via adb from a booted device
#     SYSTEM_DUMP=/tmp/system ./extract-files.sh   # copy from a mounted dump
#
VENDOR=samsung
DEVICE=baffinlite

MY_DIR=$(cd "$(dirname "$0")" && pwd)
TOP=$(cd "$MY_DIR/../../.." && pwd)
BASE=$TOP/vendor/$VENDOR/$DEVICE/proprietary

if [ -z "$SYSTEM_DUMP" ]; then
    if ! command -v adb >/dev/null 2>&1; then
        echo "adb not found and SYSTEM_DUMP is not set" >&2
        exit 1
    fi
    adb root >/dev/null 2>&1 || true
    adb wait-for-device
fi

echo "Pulling device files..."
while IFS= read -r FILE; do
    case "$FILE" in
        ''|\#*) continue ;;
    esac
    DIR=$(dirname "$FILE")
    mkdir -p "$BASE/$DIR"
    if [ -n "$SYSTEM_DUMP" ]; then
        cp -f "$SYSTEM_DUMP/$FILE" "$BASE/$FILE" || echo "missing: $FILE" >&2
    else
        adb pull "/system/$FILE" "$BASE/$FILE" >/dev/null 2>&1 || echo "missing: $FILE" >&2
    fi
done < "$MY_DIR/proprietary-files.txt"

"$MY_DIR/setup-makefiles.sh"
