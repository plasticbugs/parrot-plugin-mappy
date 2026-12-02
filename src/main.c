// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2026 Parrot Cart
//
// Mappy -- Namco's 1983 arcade game on the ColecoVision: the cart runs the
// arcade board (mp.c and mpsnd.c, MAME 0.288's emulation: the two 6809s,
// the two 58XX I/O chips and the 15XX sound chip) from the user's ROMs on
// the card, and mpcv.c sends the picture and the sound to the console as
// the frame kernel's lists. RESET goes back to the menu. (Time Pilot's
// main.c, from Donkey Kong's.)
//
//   core 1  serves the kernel and a list a TV frame (cvframes.c)
//   core 0  this loop: a list at a time (mprun.c), the board run for the
//           list's time, the changes to the picture of its last VBLANK and
//           the list's samples, handed to core 1 as soon as it will take it
//
// The console runs the lists back to back (their sound is a sample
// stream), and each list runs the board for just the list's time (16.77
// ms), so the game keeps the arcade's speed. A list that isn't ready when
// the console wants it makes the console run the last one again (its sound
// once more) and puts the game a list behind. The note counts those.
//
// The ROMs (MAME's "mappy" set: NEEDS /ARCADE/mappy.zip) are read from
// the file the menu found (firmware 1.11), then the rest of its folder;
// under an older menu from /ARCADE/mappy.zip and its folder, then the
// card's /MAPPY folder, loose or zipped, or /MAPPY.ZIP; each known by its
// size and CRC-32.
//
// Controls (the kit's arcade keys): the stick, or a USB pad's d-pad or left
// stick, runs left and right; either fire button or any face button opens
// a door; keypad * or #, or -, is a coin; keypad 1 or + starts one player,
// keypad 2 two.
//
// Keypad 3 (or a USB pad's Home) opens the settings page: the board's DIP
// switches by MAME's names (lib/dips, mappy_dips.h), kept in mappy.dip
// next to the set. A change starts the board again, as at power on.
#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#if __has_include("hardware/watchdog.h")
#include "hardware/watchdog.h"
#else                                   // (the kit's model of the console, test/host: no watchdog)
static inline void watchdog_enable(uint32_t ms, bool pause) { (void)ms; (void)pause; }
static inline void watchdog_update(void) {}
#endif

#include "cvdiag.h"
#include "cvframes.h"
#include "cvinput.h"
#include "cvsd.h"
#include "cvusb.h"
#include "gbkernel.h"
#include "handoff.h"
#include "vdp.h"
#include "dips/dipscard.h"
#include "mappy_dips.h"
#include "mp.h"
#include "mpcard.h"
#include "mpcv.h"
#include "mprun.h"
#include "mpsnd.h"

#define OPEN_US     20000           // serve the console this long before the card's (blocking) start
#define WATCHDOG_MS 4000            // a hang reboots into the menu
#define NOTE_US     1000000         // the menu's note is brought up to date this often
#define GAME        "Mappy"         // in the menu's notes
#define TAG         "MP"

static mpcv_t enc;
static mprun_t run;
static mp_roms_t roms;
static uint8_t list[MPCV_LIST_MAX];
static size_t list_len;
static bool list_pending;                   // built, not published yet
static uint32_t seen_frames;
static uint8_t *scratch;                    // mpcv's room before the game: a message's canvas, the card's reads
static size_t scratch_n;

#define CANVAS      (*(canvas_t *)(void *)scratch)
#define FS_ROOM     ((sizeof(fs_t) + 7) & ~(size_t)7)  // the card's state at the scratch's start, its reads after it

static dips_t dips;                         // the settings page and the board's switches
static char dips_dir[FS_LNAME];
static const char *dips_at;                 // the set's folder: mappy.dip goes there

// ---- the console ---------------------------------------------------------------------
static void tasks(void) {
    cvusb_task();
    cvf_task(time_us_32());
    watchdog_update();
}

static void publish(void) {
    if (list_pending && cvf_publish(list, list_len)) list_pending = false;
}

// TV frames the console has started since the last call (0: none yet, or
// the last list isn't out): for the messages' lists, a TV frame each
static uint32_t new_frames(void) {
    tasks();
    publish();
    if (list_pending) return 0;
    uint32_t f = cvf_frames(), n = f - seen_frames;
    seen_frames = f;
    return n;
}

static void send(void) {
    list_len = mpcv_tv_frame(&enc, list);
    list_pending = true;
    publish();
}

// ---- messages ------------------------------------------------------------------------
static void center(int y, const char *s, uint8_t color, int scale) {
    int w = (int)strlen(s) * 8 * scale;
    canvas_text(&CANVAS, w < VDP_W ? (VDP_W - w) / 2 : 0, y, s, color, scale);
}

static void message(const char *head, const char *l1, const char *l2, const char *l3) {
    canvas_init(&CANVAS);
    center(36, "MAPPY", C_LBLUE, 3);
    if (head) center(80, head, C_WHITE, 1);
    if (l1) center(100, l1, C_GRAY, 1);
    if (l2) center(112, l2, C_GRAY, 1);
    if (l3) center(124, l3, C_GRAY, 1);
    center(176, "RESET: BACK TO THE MENU", C_LBLUE, 1);
    mpcv_canvas(&enc, &CANVAS.px[0][0]);
}

// serve the console, a list a frame, for us microseconds (forever: 0)
static void serve_for(uint32_t us) {
    uint32_t t0 = time_us_32();
    while (!us || time_us_32() - t0 < us) {
        if (!new_frames()) continue;
        mpcv_sound_pcm(&enc, NULL, 0);
        send();
    }
}

static void __attribute__((noreturn)) fail(const char *why, const char *l2, const char *l3, const char *menu_note) {
    message("IT CAN'T START", why, l2, l3);
    cvf_note(menu_note);
    serve_for(0);
    for (;;) tight_loop_contents();
}

// between a file's sectors: the console keeps its picture
static void card_tick(void) {
    if (!new_frames()) return;
    mpcv_sound_pcm(&enc, NULL, 0);
    send();
}

// ---- the controls ----------------------------------------------------------------------
// The kit's arcade keys (.claude/skills/parrot-cart-plugin/references/
// porting.md), as the board's ports have them (active low, mp.h): COINS
// 0x01 coin 1; P1 0x02 right, 0x08 left; BUTTONS 0x01 the button (doors),
// 0x04 1P start, 0x08 2P start. A coin is a pulse of 6 lists from the
// press, and the key has to be up for 3 lists before the next one counts.
// Mappy's stick has two ways: left and right together are neither.
// (Keypad 3 and Home are the settings page's: game_list.)
#define DOOR_BUTTONS (GP_SOUTH | GP_EAST | GP_WEST | GP_NORTH)
static void controls(uint8_t joy, uint8_t fire, int key, uint32_t dirs, uint32_t buttons) {
    const bool right = !(joy & 2) || (dirs & GP_RIGHT), left = !(joy & 8) || (dirs & GP_LEFT);
    const bool door = (fire & 3) != 3 || (buttons & DOOR_BUTTONS);
    const bool coin = key == CVIN_STAR || key == CVIN_HASH || (buttons & GP_MINUS);
    const bool start1 = key == 1 || (buttons & GP_PLUS);
    const bool start2 = key == 2;
    // One coin a press: the coin switch down for 6 frames (lists), then up
    // for 3 before the next coin, so two quick presses are two coins.
    static bool coin_held;
    static int coins_owed, coin_down, coin_up;
    if (coin && !coin_held && coins_owed < 2) coins_owed++;
    coin_held = coin;
    if (!coin_down && !coin_up && coins_owed) { coins_owed--; coin_down = 6; }
    const bool coin_switch = coin_down > 0;
    if (coin_down) { if (!--coin_down) coin_up = 3; }
    else if (coin_up) coin_up--;
    uint8_t coins = 0, p1 = 0, b = 0;
    if (coin_switch) coins |= 0x01;
    if (right && !left) p1 |= 0x02;
    if (left && !right) p1 |= 0x08;
    if (door) b |= 0x01;
    if (start1) b |= 0x04;
    if (start2) b |= 0x08;
    mp_in.coins = (uint8_t)(0x0f & ~coins);
    mp_in.p1 = (uint8_t)(0x0f & ~p1);
    mp_in.buttons = (uint8_t)(0x0f & ~b);
}

// ---- the game ------------------------------------------------------------------------
static uint32_t published, frames_at_start, us_max, pics_at_note;

// ---- the settings page (lib/dips's dips_frame()) ---------------------------------------
// The board stops while it's up. The page is a message: drawn on the canvas
// in the scratch, where the picture keeps its state, so the picture is made
// again from nothing afterwards.
static void page_text(void *ctx, int col, int row, const char *s, uint8_t colour) {
    canvas_text((canvas_t *)ctx, col * 8, row * 8, s, colour, 1);
}

static void page_open(void *ctx) { (void)ctx; }

static void page_list(void *ctx) {
    (void)ctx;
    if (dips.dirty) {
        canvas_init(&CANVAS);
        dips_draw(&dips, page_text, &CANVAS);
        mpcv_canvas(&enc, &CANVAS.px[0][0]);
    }
    mpcv_sound_pcm(&enc, NULL, 0);
    list_len = mpcv_tv_frame(&enc, list);
    while (!cvf_publish(list, list_len)) tasks();
    published++;
    tasks();
}

// the page closed. Changed: mappy.dip written (the card mounted again: its
// state was in the scratch), and the board at power on with the switches
// (mp_reset: the graphics stay as mp_init decoded them). Either way the
// picture is made again, and the lists' count starts again.
static void page_back(void *ctx, bool changed) {
    (void)ctx;
    if (changed) {
        fs_t *fs = (fs_t *)(void *)scratch;
        dips.saved = false;
        if (fs_mount(fs, cvsd_read) == FS_OK) {
            fs_set_writer(fs, cvsd_write);
            dips.saved = dips_save(&dips, fs, dips_at, scratch + FS_ROOM);
        }
        mp_in.dsw1 = dips_port(&dips, 0, mp_in.dsw1);
        mp_in.dsw2 = dips_port(&dips, 1, mp_in.dsw2);
        mpsnd_init(roms.wave);
        mp_reset();
        mprun_start(&run, &enc);
    }
    scratch = mpcv_scratch(&scratch_n);
    frames_at_start = cvf_frames();
    published = 0;
}

static const dips_calls_t page_calls = {page_open, page_list, page_back};

// one list: the controls, the board for the list's time, the list made,
// then handed over as soon as core 1 takes it (or, keypad 3 or a pad's
// Home, the settings page's list)
static void game_list(void) {
    uint32_t t0 = time_us_32();
    uint8_t joy, fire, lines;
    cvf_input(&joy, &fire, &lines);                     // low = pressed
    const int key = cvin_decode_key(lines);
    uint32_t dirs = 0, buttons = 0;
    gamepad_t p;
    if (cvusb_pad(0, &p)) {
        dirs = cvusb_pad_dirs(&p);
        buttons = p.buttons;
    }
    const unsigned page = dips_keys(!(joy & 1) || (dirs & GP_UP), !(joy & 4) || (dirs & GP_DOWN),
                                    !(joy & 8) || (dirs & GP_LEFT), !(joy & 2) || (dirs & GP_RIGHT),
                                    (fire & 3) != 3 || (buttons & DOOR_BUTTONS), key, -1, buttons & GP_HOME);
    if (!dips_frame(&dips, page, NULL, NULL, NULL, &page_calls, NULL)) return;
    controls(joy, fire, key, dirs, buttons);
    list_len = mprun_list(&run, list);
    uint32_t us = time_us_32() - t0;
    if (us > us_max) us_max = us;
    while (!cvf_publish(list, list_len)) tasks();
    published++;
    tasks();
}

// the menu's bottom line, should RESET come: pictures a second, lists the
// console ran again for want of a new one (since the start), the slowest
// list this second, the bus's odd selects
static void update_note(void) {
    static uint32_t t_last;
    uint32_t t = time_us_32();
    if (t - t_last < NOTE_US) return;
    int32_t again = (int32_t)(cvf_frames() - frames_at_start) - (int32_t)(published - 1);
    if (again < 0) again = 0;
    unsigned per_s = MIN(run.pictures - pics_at_note, 99u), ms = MIN(us_max / 1000, 99u), tenths = us_max / 100 % 10;
    uint32_t unsel, early, unhdr;
    cvf_bus_counts(&unsel, &early, &unhdr);
    char n[48];
    snprintf(n, sizeof n, TAG " %u/s %ldL %u.%ums s%u h%u", per_s, (long)MIN(again, 9999), ms, tenths,
             (unsigned)MIN(unsel, 999u), (unsigned)MIN(unhdr, 999u));
    cvf_note(n);
    t_last = t;
    pics_at_note = run.pictures;
    us_max = 0;
}

int main(void) {
    static const cvf_config_t cfg = {gbkernel_bin, GBKERNEL_BIN_LEN, handoff_bin, HANDOFF_BIN_LEN};
    cvf_start(&cfg);
    cvd_start();
    cvd_stage(1);
    cvusb_start();                          // after the kernel's start: a host, for what is plugged into the hub
    mpcv_init(&enc);
    scratch = mpcv_scratch(&scratch_n);
    message("LOOKING FOR THE ROMS", "ON THE CARD", NULL, NULL);
    serve_for(OPEN_US);

    if (!cvsd_card_in() || !cvsd_init()) fail(cvsd_card_in() ? "THE CARD DIDN'T ANSWER" : "NO CARD IN THE SLOT", NULL, NULL, GAME ": no card");
    // the card's state, its reads and the graphics' ROMs in the scratch too
    // (no message is drawn until they are done with: fail() draws over
    // them, and mp_init decodes the graphics before the first picture)
    fs_t *fs = (fs_t *)(void *)scratch;
    size_t fs_room = FS_ROOM;
    mp_rom_gfx = scratch + scratch_n - MP_GFX_BYTES;
    if (fs_mount(fs, cvsd_read) != FS_OK) fail("NO FAT OR EXFAT ON THE CARD", NULL, NULL, GAME ": card didn't mount");
    cvd_stage(2);
    watchdog_enable(WATCHDOG_MS, true);
    // The set where the menu found it (NEEDS), then the rest of its
    // folder. From an older menu: CVPLUGIN_NEED0 and its folder, then
    // where it was before.
    uint8_t *buf = scratch + fs_room;
    const uint32_t max = (uint32_t)(scratch_n - fs_room - MP_GFX_BYTES);
    fs_file_t f;
    const char *path = cvsd_need(0, &f);
    const bool menu = path != NULL;
    if (!menu && fs_find(fs, CVPLUGIN_NEED0, &f) == FS_OK && !f.is_dir) path = CVPLUGIN_NEED0;
    uint32_t found = 0;
    if (path) found = mpcard_load_here(fs, path, &f, found, buf, max, card_tick);
    if (!menu) found = mpcard_load_roms(fs, found, buf, max, card_tick);
    cvd_stage(3);
    if (found != MPROMS_ALL) {
        int missing = 0;
        const char *first = "";
        for (int i = 0; i < MP_ROM_FILES; i++)
            if (!(found & 1u << i) && !missing++) first = mp_rom_files[i].name;
        char l2[40], note[48];
        if (!found) snprintf(l2, sizeof l2, "NONE OF ITS %d FILES IS THERE", MP_ROM_FILES);
        else snprintf(l2, sizeof l2, "%d OF %d MISSING: %.14s", missing, MP_ROM_FILES, first);
        for (char *c = l2; *c; c++)
            if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 'a' + 'A');
        snprintf(note, sizeof note, GAME ": %d ROM%s missing", missing, missing == 1 ? "" : "s");   // (32 characters at most)
        if (menu) {                         // the set the menu gave: it asks for another next time
            cvsd_need_bad(0);
            fail("THAT ISN'T MAPPY'S SET", "PICK IT AGAIN NEXT TIME", l2, note);
        }
        fail("PUT MAME'S MAPPY.ZIP", "IN /ARCADE ON THE CARD", l2, note);
    }
    // the settings, from mappy.dip next to the set if it's there (MAME's
    // defaults if not: mp.h)
    dips_init(&dips, &mappy_dips);
    dips_at = dips_folder(fs, MPCARD_HOME, dips_dir);
    if (dips_load(&dips, fs, dips_at, buf)) {
        mp_in.dsw1 = dips_port(&dips, 0, mp_in.dsw1);
        mp_in.dsw2 = dips_port(&dips, 1, mp_in.dsw2);
    }
    mproms_roms(&roms);
    mpsnd_init(roms.wave);
    mp_init(&roms);                         // the switches as above; decodes the graphics from the scratch
    mpcv_prepare();
    mprun_start(&run, &enc);
    cvd_stage(4);
    cvf_note(GAME);

    while (list_pending) tasks(), publish();          // the last message's list out first
    frames_at_start = cvf_frames();
    for (;;) {
        game_list();
        update_note();
    }
}
