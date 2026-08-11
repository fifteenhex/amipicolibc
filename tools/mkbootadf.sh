#!/bin/sh
# mkbootadf.sh <xdftool> <hunk-exe> <prog-name> <out.adf>
# Build a bootable 880K floppy that runs <prog-name> at startup.
set -e
xdftool="$1"; exe="$2"; name="$3"; out="$4"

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
