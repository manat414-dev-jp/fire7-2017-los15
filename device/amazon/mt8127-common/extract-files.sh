#!/bin/bash
#
# Copyright (C) 2018 The LineageOS Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#
# Supports extracting Fire OS 55.6.5.9 blobs from:
#   1. Connected device via adb (no arguments)
#   2. Local extracted /system dump directory
#   3. Local official Fire OS .bin OTA archive (requires unzip, python3, sdat2img.py, debugfs)

set -e

VENDOR=amazon
DEVICE_COMMON=mt8127-common

MY_DIR="${BASH_SOURCE%/*}"
if [[ ! -d "$MY_DIR" ]]; then MY_DIR="$PWD"; fi

LINEAGE_ROOT="$MY_DIR"/../../..

HELPER="$LINEAGE_ROOT"/vendor/lineage/build/tools/extract_utils.sh
if [ ! -f "$HELPER" ]; then
    echo "Unable to find LineageOS helper script at $HELPER"
    echo "Run this script from inside a LineageOS 15.1 source tree."
    exit 1
fi
# shellcheck source=/dev/null
. "$HELPER"

TMP_WORK=""
cleanup() {
    if [ -n "$TMP_WORK" ] && [ -d "$TMP_WORK" ]; then
        rm -rf "$TMP_WORK"
    fi
}
trap cleanup EXIT

extract_from_ota_bin() {
    local ota_bin="$1"
    local list_file="$2"
    local out_sys

    command -v unzip >/dev/null 2>&1 || { echo "Missing required tool: unzip" >&2; exit 1; }
    command -v python3 >/dev/null 2>&1 || { echo "Missing required tool: python3" >&2; exit 1; }
    command -v debugfs >/dev/null 2>&1 || { echo "Missing required tool: debugfs (e2fsprogs)" >&2; exit 1; }

    local sdat2img=""
    if command -v sdat2img.py >/dev/null 2>&1; then
        sdat2img="$(command -v sdat2img.py)"
    elif [ -f "$LINEAGE_ROOT/tools/extract-utils/sdat2img.py" ]; then
        sdat2img="$LINEAGE_ROOT/tools/extract-utils/sdat2img.py"
    else
        echo "Missing sdat2img.py. Convert system.new.dat + system.transfer.list to an extracted" >&2
        echo "system directory first, then re-run: $0 /path/to/system_dump" >&2
        exit 1
    fi

    TMP_WORK="$(mktemp -d)"
    out_sys="$TMP_WORK/system_dump"
    mkdir -p "$out_sys"

    echo "Unpacking OTA data from $ota_bin ..." >&2
    unzip -q -o "$ota_bin" system.transfer.list system.new.dat -d "$TMP_WORK"
    echo "Converting system.new.dat to ext4 image ..." >&2
    python3 "$sdat2img" "$TMP_WORK/system.transfer.list" "$TMP_WORK/system.new.dat" "$TMP_WORK/system.img" >/dev/null
    rm -f "$TMP_WORK/system.new.dat" "$TMP_WORK/system.transfer.list"

    echo "Extracting listed blobs via debugfs ..." >&2
    local line rel dst_dir
    while IFS= read -r line || [ -n "$line" ]; do
        line="${line%%#*}"
        line="${line//[$'\r\t ']/}"
        [ -z "$line" ] && continue
        line="${line#-}"
        rel="${line%%|*}"
        rel="${rel%%:*}"
        dst_dir="$out_sys/$(dirname "$rel")"
        mkdir -p "$dst_dir"
        if ! debugfs -R "dump /$rel $out_sys/$rel" "$TMP_WORK/system.img" >/dev/null 2>&1; then
            echo "WARNING: missing in stock OTA image: /$rel" >&2
        fi
    done < "$list_file"
    rm -f "$TMP_WORK/system.img"

    SRC="$out_sys"
}

if [ $# -eq 0 ]; then
    SRC=adb
elif [ $# -eq 1 ]; then
    if [ -f "$1" ]; then
        case "$1" in
            *.bin|*.zip)
                extract_from_ota_bin "$1" "$MY_DIR/proprietary-files.txt"
                ;;
            *)
                echo "Unsupported archive file: $1 (expected .bin, .zip, or directory)" >&2
                exit 1
                ;;
        esac
    elif [ -d "$1" ]; then
        SRC="$1"
    else
        echo "Source not found: $1" >&2
        exit 1
    fi
else
    echo "usage: $0 [PATH_TO_SYSTEM_DUMP_DIR_OR_STOCK_OTA_BIN]" >&2
    exit 1
fi

setup_vendor "$DEVICE_COMMON" "$VENDOR" "$LINEAGE_ROOT" true
extract "$MY_DIR/proprietary-files.txt" "$SRC"
"$MY_DIR/setup-makefiles.sh"
