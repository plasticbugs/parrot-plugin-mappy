#!/bin/sh
# mamerun.sh OUTDIR SCRIPT FRAMES [PIXEVERY] -- MAME's mappy, headless,
# with mpdump.lua: OUTDIR/mame.dump (and mame.pix). MP_WAV set: MAME's
# sound to that file too (-wavwrite, 48 kHz). MP_TRACE set: a CPU's trace
# too (mpdump.lua; MAME's debugger on, headless). MP_ROMS is the set's zip.
# MP_DSW="fd bf": the DIP switches DSW1 and DSW2 (hex, as MAME's ports read
# them; its defaults ff ff), through a cfg file, as if set in MAME's menu.
#
# MAME runs headless, always: no window, no sound, as fast as it goes, and
# a time limit so it can't hang.
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=$1; script=$2; frames=$3; pixevery=${4:-0}
roms=${MP_ROMS:?MP_ROMS is the mappy.zip to use}
mkdir -p "$out"
rp=$(mktemp -d "${TMPDIR:-/tmp}/mprp.XXXXXX")
cp "$roms" "$rp/mappy.zip"
mkdir "$rp/cfg" "$rp/nvram"
if [ -n "${MP_DSW:-}" ]; then
    # shellcheck disable=SC2086
    set -- $MP_DSW
    d1=$((0x$1)) d2=$((0x$2))
    # each switch as MAME's cfg keeps a change made in its menu: mask, MAME's default, the value
    {
        echo '<?xml version="1.0"?>'
        echo '<mameconfig version="10"><system name="mappy"><input>'
        for f in "DSW1 7 7" "DSW1 24 24" "DSW1 32 32" "DSW1 64 64" "DSW1 128 128" "DSW2 7 7" "DSW2 56 56" "DSW2 192 192"; do
            # shellcheck disable=SC2086
            set -- $f
            v=$d1; [ "$1" = DSW2 ] && v=$d2
            echo "<port tag=\":$1\" type=\"DIPSWITCH\" mask=\"$2\" defvalue=\"$3\" value=\"$((v & $2))\" />"
        done
        echo '</input></system></mameconfig>'
    } > "$rp/cfg/mappy.cfg"
fi
pix=
[ "$pixevery" -gt 0 ] && pix="$out/mame.pix"
secs=$(( frames / 60 + 30 ))
MP_SCRIPT="$script" MP_DUMP="$out/mame.dump" MP_FRAMES="$frames" MP_PIX="$pix" MP_PIXEVERY="$pixevery" \
SDL_VIDEODRIVER=dummy mame mappy -rompath "$rp" ${MP_TRACE:+-debug -debugger none} \
    -video none -videodriver dummy -window -nomaximize -sound none \
    -nothrottle -frameskip 0 -skip_gameinfo -seconds_to_run "$secs" \
    -cfg_directory "$rp/cfg" -nvram_directory "$rp/nvram" -snapshot_directory "$rp/snap" \
    -autoboot_delay 0 -autoboot_script "$here/mpdump.lua" ${MP_WAV:+-wavwrite "$MP_WAV"} >"$out/mame.log" 2>&1 || true
rm -rf "${rp:?}"
