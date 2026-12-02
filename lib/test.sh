#!/bin/sh
# lib/test.sh -- the smoke tests of lib/'s shared code, on this computer,
# with the address and undefined-behaviour checkers. Each core's proof
# against MAME is in its README; this checks the code still builds and
# behaves. CC=gcc lib/test.sh to try another compiler.
set -e
kit=$(cd "$(dirname "$0")/.." && pwd)
cc=${CC:-cc}
out=$(mktemp -d "${TMPDIR:-/tmp}/parrotcart-lib.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags="-std=c11 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -Wall -Wextra -Wno-missing-field-initializers"
sdk=$kit/sdk/firmware/revc/sdk
for t in z80 sched mcs48 sp0250 m6809 m6800 scalen dial dips; do
    extra=
    case $t in
        scalen) extra="$kit/lib/scalen/scalen.c $sdk/cvscale.c" ;;
        dips) extra="$kit/lib/dips/dips.c" ;;
    esac
    # shellcheck disable=SC2086
    $cc $flags -I"$kit/lib" -I"$sdk" "$kit/lib/$t/test.c" $extra -o "$out/$t"
    "$out/$t"
done
# lib/dips's card code builds (the plugins' tests write and read the file)
# shellcheck disable=SC2086
$cc $flags -I"$kit/lib" -I"$sdk" -c "$kit/lib/dips/dipscard.c" -o "$out/dipscard.o"
# shellcheck disable=SC2086
$cc $flags -DDIPS_NO_CREATE '-DCVPLUGIN_NEED0="/ARCADE/game.zip"' -I"$kit/lib" -I"$sdk" -c "$kit/lib/dips/dipscard.c" -o "$out/dipscard-nocreate.o"
