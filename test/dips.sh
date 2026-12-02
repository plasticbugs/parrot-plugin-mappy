#!/bin/sh
# test/dips.sh -- the settings page (keypad 3, lib/dips) on the Mac.
#
#   MP_ROMS=path/to/mappy.zip [MAME_ROMPATH=folder/with/coleco.zip] test/dips.sh
#
#   1. lib/dips's own test: the keys, the page's lines, the file's bytes
#   2. test/mp/restart.c: mp_reset() with the switches changed is the board
#      at power on with them, frame for frame (after a game under way, and
#      with the graphics' ROMs gone, as on the cart)
#   3. src/ on the kit's model of the console and the card (test/host), as
#      test/run.sh runs it:
#        dips-menu   a card as firmware 1.14's menu leaves it (mappy.dip, 16
#                    zeros, made beside the set): keypad 3, down to LIVES,
#                    right (3 to 5), keypad 3 again: the file has them, the
#                    game starts again, and a game has 5 lives
#        dips-kept   the same card again, the page left shut: 5 from the start
#        dips-old    a card with no mappy.dip (a menu before 1.14): the page
#                    says the change isn't kept, the game has 5 lives all the
#                    same, and no file is made (the plugin makes none:
#                    DIPS_NO_CREATE, src/mpdips.c)
#        dips-none   a card with no mappy.dip, the page never opened: no
#                    file, 3 lives
#      Each run's lists then go to the real kernel in headless MAME
#      (tools/mame-replay.sh, with the BIOS in MAME_ROMPATH), and MAME's
#      picture must be the model's.
#
# The lives are the icons in the left margin at "PLAYER 1 READY": one less
# than the lives. test/mp/compare.sh game with MP_DSW="fd bf" checks the
# board against MAME with the switches changed. Output in a new folder each
# time, $TMPDIR/mappy-dips.XXXXXX (it says which).
set -e
here=$(cd "$(dirname "$0")" && pwd)
top=$(cd "$here/.." && pwd)
out=$(mktemp -d "${TMPDIR:-/tmp}/mappy-dips.XXXXXX")
echo "(output in $out)"
status=0
cc=${CC:-cc}
flags="-std=c11 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -Wall -Wextra -Wno-missing-field-initializers"

echo "lib/dips"
# shellcheck disable=SC2086
$cc $flags -I"$top/lib" "$top/lib/dips/test.c" "$top/lib/dips/dips.c" -o "$out/dips-test"
"$out/dips-test" | tail -1 || status=1

[ -n "$MP_ROMS" ] || { echo "(the rest needs MP_ROMS, MAME's mappy.zip)"; exit $status; }
[ -f "$MP_ROMS" ] || { echo "test/dips.sh: no $MP_ROMS" >&2; exit 2; }

echo "restart"
mkdir -p "$out/set"
unzip -q -o "$MP_ROMS" -d "$out/set"
$cc -std=c11 -O2 -g -Wall -Wextra -Wno-unused-parameter -I"$top/src" -I"$top/lib" "$here/mp/restart.c" \
    "$top/src/mp.c" "$top/src/mpsnd.c" -lm -o "$out/restart"
"$out/restart" "$out/set" fresh "$out/fresh.txt" | sed 's/^/  /'
"$out/restart" "$out/set" again "$out/again.txt" | sed 's/^/  /'
if cmp -s "$out/fresh.txt" "$out/again.txt"; then echo "  restarted with rank C and 5 lives: the board as at power on with them, 3600 frames"
else echo "  FAIL: the restarted board differs from one powered on: $(cmp "$out/fresh.txt" "$out/again.txt")"; status=1; fi

# the plugin's src/ on the model, as test/run.sh builds it
sh "$here/host/build.sh" "$top/src" "$out/run" > "$out/build.log" 2>&1 || { echo "FAIL: the model's build:"; tail "$out/build.log"; exit 1; }
have_mame=0
if [ -n "$MAME_ROMPATH" ] && command -v mame >/dev/null 2>&1 && command -v sjasmplus >/dev/null 2>&1; then have_mame=1; fi

card() {        # card NAME [dip]: mappy.zip in /ARCADE, and the menu's mappy.dip with "dip"
    mkdir -p "$out/tree-$1/ARCADE" "$out/tree-$1/PLUGINS"
    cp "$MP_ROMS" "$out/tree-$1/ARCADE/mappy.zip"
    [ "$2" != dip ] || head -c 16 /dev/zero > "$out/tree-$1/ARCADE/mappy.dip"
    "$top/tools/mkcard.sh" "$out/tree-$1" "$out/$1.cdr" fat32 mbr >/dev/null
}
dip_of() {      # dip_of CARD: mappy.dip's bytes in hex ("none": no file)
    mkdir -p "$out/mnt"
    hdiutil attach -quiet -readonly -nobrowse -mountpoint "$out/mnt" "$1"
    if [ -f "$out/mnt/ARCADE/mappy.dip" ]; then od -An -tx1 "$out/mnt/ARCADE/mappy.dip" | tr -d ' \n'; else echo none; fi
    hdiutil detach -quiet "$out/mnt"
}
model() {       # model NAME CARD SCRIPT
    o=$out/$1
    mkdir -p "$o"
    echo "$1"
    PC_OUT=$o PC_CARD=$2 PC_NEED0=/ARCADE/mappy.zip PC_END=26000 PC_SCRIPT=$3 "$out/run" >"$o/run.log" 2>&1 || true
    if grep -q 'FAIL' "$o/run.log" || grep -q 'runtime error' "$o/run.log"; then
        echo "  FAIL:"; grep 'FAIL\|runtime error' "$o/run.log" | head -5 | sed 's/^/    /'; status=1
    fi
    sed -n 's/.*lists back to back (.* T each[^,]*, \([0-9]*\) run again.*/  \1 lists run again/p' "$o/run.log" | tail -1
    grep -q 'note "MP [0-9]*/s' "$o/log.txt" || { echo "  FAIL: no game note"; status=1; }
    if [ $have_mame = 1 ]; then
        if "$top/tools/mame-replay.sh" "$o/lists.bin" "$o" 120 >"$o/mame.log" 2>&1 &&
           python3 -I "$top/tools/png256.py" same "$o/screen.png" "$o/mame-256x192.png" >>"$o/mame.log" 2>&1; then
            echo "  MAME: the real kernel shows the same picture ($(grep -o '[0-9]* of [0-9]* lists run' "$o/mame.log"))"
        else echo "  FAIL in MAME:"; tail -3 "$o/mame.log" | sed 's/^/    /'; status=1; fi
    fi
}
# 3: the page; down, down, down: LIVES; right: 3 to 5; 3: back, the game
# again; a coin and a start once it's past its start-up
page="1000:key=3 1100:key= 1500:snap=page 1600:joy=down 1700:joy= 1800:joy=down 1900:joy= 2000:joy=down 2100:joy=
      2200:joy=right 2300:joy= 2600:snap=changed 2700:key=3 2800:key= 20000:key=* 20150:key= 21000:key=1 21150:key=
      25000:snap=lives"
page=$(echo $page)      # one line: the model's script reads up to a space, not a line's end
plain="20000:key=* 20150:key= 21000:key=1 21150:key= 25000:snap=lives"
lives5=444950530102ffbf00000000000000aa

card menu dip
model dips-menu "$out/menu.cdr" "$page"
d=$(dip_of "$out/menu.cdr")
if [ "$d" = $lives5 ]; then echo "  mappy.dip: $d (lives 5)"; else echo "  FAIL: mappy.dip is $d"; status=1; fi
model dips-kept "$out/menu.cdr" "$plain"
card old
model dips-old "$out/old.cdr" "$page"
d=$(dip_of "$out/old.cdr")
if [ "$d" = none ]; then echo "  no mappy.dip made"; else echo "  FAIL: mappy.dip is $d"; status=1; fi
card none
model dips-none "$out/none.cdr" "$plain"
d=$(dip_of "$out/none.cdr")
if [ "$d" = none ]; then echo "  no mappy.dip made"; else echo "  FAIL: mappy.dip is $d"; status=1; fi
# the lives: icons in the left margin, counted along lines 68 and 86 (one
# less than the lives); 5 for dips-menu (after the restart), dips-kept
# (from the file) and dips-old (for as long as it runs), 3 for dips-none
python3 -I - "$out" "$top/tools" <<'PYEND' || status=1
import sys
sys.path.insert(0, sys.argv[2])
import png256
bad = 0
for name, want in (("dips-menu", 5), ("dips-kept", 5), ("dips-old", 5), ("dips-none", 3)):
    _, _, rows = png256.read(sys.argv[1] + "/" + name + "/lives.png")
    n = 1
    for y in (68, 86):
        lit = [rows[y][x] != (0, 0, 0) for x in range(48)]
        n += sum(1 for x in range(48) if lit[x] and (x == 0 or not lit[x - 1]))
    print("  %s: %d lives" % (name, n) if n == want else "  FAIL: %s shows %d lives, not %d" % (name, n, want))
    bad += n != want
# the page's line 19 (lines 152-159), "NOT SAVED: GET FIRMWARE 1.14", on a
# card without the menu's file only
for name, want in (("dips-menu", False), ("dips-old", True)):
    _, _, rows = png256.read(sys.argv[1] + "/" + name + "/changed.png")
    lit = any(p != (0, 0, 0) for y in range(152, 160) for p in rows[y])
    print("  %s: the page %s" % (name, "says the change isn't kept" if lit else "says nothing of keeping it")
          if lit == want else "  FAIL: %s's page %s the not-saved line" % (name, "has" if lit else "lacks"))
    bad += lit != want
sys.exit(1 if bad else 0)
PYEND
[ $status = 0 ] && echo "dips: all passed" || echo "dips: FAILED"
exit $status
