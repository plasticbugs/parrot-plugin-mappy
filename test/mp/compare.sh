#!/bin/sh
# compare.sh [attract|game] [frames] -- the board model against MAME 0.288,
# frame by frame: video RAM, work RAM (the sprites in it), the 15XX's
# registers and shared RAM, the 58XXs, both CPUs' registers at every
# VBLANK, and every 60th frame's picture.
#
#   attract  no inputs (default 3600 frames)
#   game     a coin, one player, then mp_host's bot plays (bot.h) until
#            its lives are gone (default 7800 frames); its inputs are
#            recorded as a script and MAME plays the same script
#
# MAME runs headless. Everything goes under $TMPDIR (MP_WORK). MP_ROMS is
# the mappy.zip to use. MP_DSW="fd bf" sets the DIP switches (DSW1 DSW2 in
# hex, as MAME's ports read them; its defaults ff ff): the model gets them
# with -dsw, MAME through a cfg file (mamerun.sh).
set -e
here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "$here/../../src" && pwd)
lib=$(cd "$here/../../lib" && pwd)
name=${1:-attract}
case $name in
attract) frames=${2:-3600} ;;
game) frames=${2:-7800} ;;
*) echo "compare.sh: attract or game" >&2; exit 2 ;;
esac
work=${MP_WORK:-${TMPDIR:-/tmp}/mappy-test}
set_dir=$("$here/setup.sh")
out="$work/compare-$name"
rm -rf "${out:?}"; mkdir -p "$out"
cc -O2 -Wall -I"$src" -I"$lib" -I"$here" -o "$out/mp_host" "$here/mp_host.c" "$src/mp.c" "$src/mpsnd.c" -lm
if [ "$name" = game ]; then
    printf '1000 coins 01\n1006 coins 00\n1060 buttons 04\n1066 buttons 00\n' > "$out/start.txt"
    # shellcheck disable=SC2086
    "$out/mp_host" "$set_dir" -frames "$frames" -script "$out/start.txt" -bot 1120 -record "$out/script.txt" ${MP_DSW:+-dsw $MP_DSW} 2>/dev/null
else
    : > "$out/script.txt"
fi
# shellcheck disable=SC2086
"$out/mp_host" "$set_dir" -frames "$frames" -script "$out/script.txt" -dump "$out/model.dump" \
    -pix "$out/model.pix" -pixevery 60 ${MP_DSW:+-dsw $MP_DSW}
"$here/mamerun.sh" "$out" "$out/script.txt" "$frames" 60
python3 -I "$here/cmpdump.py" "$out/mame.dump" "$out/model.dump" "$out/mame.pix" "$out/model.pix"
