#!/bin/sh
# mkbootadf.sh <xdftool> <hunk-exe> <prog-name> <out.adf> [icon.info]
# Build a bootable 880K floppy that runs <prog-name> at startup.  An
# optional icon is written as <prog-name>.info for a proper Workbench icon.
set -e
xdftool="$1"; exe="$2"; name="$3"; out="$4"; icon="$5"

ss="$(mktemp)"
printf '%s\n' "$name" > "$ss"
trap 'rm -f "$ss"' EXIT

rm -f "$out"
"$xdftool" "$out" \
    create + \
    format "$name" ffs + \
    boot install + \
    write "$exe" "$name" + \
    makedir s + \
    write "$ss" s/startup-sequence

if [ -n "$icon" ]; then
    "$xdftool" "$out" write "$icon" "$name.info"
fi
