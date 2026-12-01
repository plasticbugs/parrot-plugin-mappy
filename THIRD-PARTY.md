# What in this repository came from elsewhere

The plugin's code is BSD-3-Clause (`LICENSE`). The plugin template it
started from (its build files, `lib/`, `test/`, `tools/`, `docs/` and
workflows) and the copy of the cart's SDK in `sdk/` are by the Parrot Cart
contributors, under the MIT license below. These parts came from other
projects and keep their original licenses:

| Where | What | License |
|---|---|---|
| `sdk/firmware/revc/sdk/tinyusb/` | [TinyUSB](https://github.com/hathach/tinyusb) (Ha Thach and contributors), with the cart's fixes, listed in its `VENDORED.md` | MIT (`sdk/firmware/revc/sdk/tinyusb/LICENSE`) |
| `sdk/firmware/revc/sdk/xinput.c`, `xinput.h` and the Xbox pads' driver in `cvpad.c` | ported from [OGX-Mini](https://github.com/wiredopposite/OGX-Mini)'s wired host drivers (Copyright (c) 2024 wiredOpposite, (c) 2024 OpenStickCommunity, (c) 2021 Jason Skuby, (c) 2020 Ryan Wendland), in C | MIT (in `xinput.c`) |
| `sdk/firmware/revc/midihello/tinyusb_fix/hub.c` | TinyUSB 0.18's hub driver with one fix (used only when a plugin builds against the pico-sdk's TinyUSB) | MIT (its header) |
| `sim/third_party/rtmidi/` | [RtMidi](https://github.com/thestk/rtmidi) 6.1.0 (Gary P. Scavone and contributors), unchanged, listed in its `VENDORED.md`: the simulator's MIDI ports | MIT-style (`sim/third_party/rtmidi/LICENSE`) |
| `lua/vendor/lua-5.4.8/` | [Lua](https://www.lua.org) 5.4.8 (Roberto Ierusalimschy, Luiz Henrique de Figueiredo and Waldemar Celes, PUC-Rio), with two lines of `luaconf.h` changed, listed in its `VENDORED.md`: the Lua plugin's language | MIT (`lua/vendor/lua-5.4.8/LICENSE`) |
| `lib/z80/` | the Z80, from [MAME](https://github.com/mamedev/mame) 0.288's `src/devices/cpu/z80` (`z80.cpp`, `z80.h`, `z80.lst`; Juergen Buchmueller, Andrei I. Holub), in C | BSD 3-Clause (`lib/z80/LICENSE`) |
| `lib/sched/` | MAME 0.288's scheduler, from `src/emu/schedule.cpp` and `src/emu/diexec.cpp` (Aaron Giles), in C | BSD 3-Clause (`lib/sched/LICENSE`) |
| `lib/mcs48/` | the 8035 (MCS-48), from MAME 0.288's `src/devices/cpu/mcs48/mcs48.cpp` (Dan Boris, Mirko Buffoni, Aaron Giles, Couriersud), in C | BSD 3-Clause (`lib/mcs48/LICENSE`) |
| `lib/sp0250/` | the SP0250 speech chip, from MAME 0.288's `src/devices/sound/sp0250.cpp` (Olivier Galibert), in C | BSD 3-Clause (`lib/sp0250/LICENSE`) |
| `lib/m6809/` | the 6809, from MAME 0.288's `src/devices/cpu/m6809` (`m6809.cpp`, `m6809.h`, `m6809inl.h`, `base6x09.lst`, `m6809.lst`; Nathan Woods), in C | BSD 3-Clause (`lib/m6809/LICENSE`) |
| `lib/m6800/` | the 6800, 6802 and 6808, from MAME 0.288's `src/devices/cpu/m6800` (`m6800.cpp`, `m6800.h`, `6800ops.hxx`; Aaron Giles), in C | BSD 3-Clause (`lib/m6800/LICENSE`) |
| `cmake/pico_sdk_import.cmake` | from the [Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk) | BSD 3-Clause |
| `tools/licenses/GPL-2.0.txt`, `GPL-3.0.txt`, `LGPL-2.1.txt` | the GNU licenses, as the [Free Software Foundation](https://www.gnu.org/licenses/) publishes them | verbatim copies, as each text allows |
| `tools/licenses/Apache-2.0.txt` | the Apache License 2.0, as the [Apache Software Foundation](https://www.apache.org/licenses/) publishes it | verbatim copy |

A plugin built with one of `lib/`'s MAME cores contains MAME's code, so
credit MAME and the core's copyright holders in its README. A built
plugin also contains the Raspberry Pi Pico SDK's runtime (BSD
3-Clause) and, if it uses USB, TinyUSB (MIT). Say so in your plugin's
credits (`docs/release-checklist.md`). A plugin written in Lua (`docs/lua.md`)
also contains Lua (MIT).

The 8x8 screen font's letter shapes come from the 1982 arcade game Mr. Do!

## MAME

The code in `src/` was written for this plugin. Parts of it are ports of
MAME's code, or were written with MAME's code as the reference. That code
is under the BSD 3-Clause license (`LICENSE`). It comes from MAME
(<https://github.com/mamedev/mame>, tag `mame0288`), and its copyright
holders are listed here.

| Here | From MAME | Copyright holders |
|---|---|---|
| `src/mp.c`, `src/mp.h`: the memory maps, the inputs and DIP switches, the interrupts, the palette, the tiles and the sprites | `src/mame/namco/mappy.cpp`, `mappy_v.cpp` | Nicola Salmoria |
| `src/mp.c`: the two 58XX I/O chips | `src/mame/namco/namcoio.cpp` | Nicola Salmoria |
| `src/mp.c`: the LS259 latch and the LS157 multiplexer | `src/devices/machine/74259.cpp`, `74157.cpp` | AJR |
| `src/mp.c`: the palette's resistor weights | `src/emu/video/resnet.cpp` | Couriersud |
| `src/mp.c`: the screen's timers, the watchdog and the sound manager's update timer | `src/emu/screen.cpp`, `src/devices/machine/watchdog.cpp`, `src/emu/sound.cpp` | Aaron Giles |
| `src/mpsnd.c`, `src/mpsnd.h`: the 15XX sound chip | `src/devices/sound/namco.cpp` | Nicola Salmoria, Aaron Giles |
| `src/mproms.c`: the ROMs' names, sizes and CRC-32s | `src/mame/namco/mappy.cpp` | Nicola Salmoria |
| `test/mp/mpdump.lua`: the tests' recorder | written for this plugin, against MAME's Lua interface | |

The two 6809s are `lib/m6809/` and the scheduler `lib/sched/` (above).

`src/mpcv.c`, `src/mprun.c`, `src/mpcard.c` and the sample code follow
the cart's Time Pilot plugin, by Parrot Cart.

Mappy is a trademark of its owner. This plugin isn't made or approved by
them. It contains none of the game.

## The plugin template's license

```
MIT License

Copyright (c) 2026 Parrot Cart contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
