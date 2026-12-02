// mappy_dips.h -- made by tools/mkdips.py from MAME 0.288's mappy (Mappy (US)); don't edit.
// Its ports: 0 DSW1, 1 DSW2.
// Command: tools/mkdips.py mappy --title MAPPY -o src/mappy_dips.h
#pragma once
#include "dips/dips.h"

static const dips_switch_t mappy_dips_sw[] = {
    {"DIFFICULTY", 0, 0x07, 0, 8},   // DSW1 Difficulty
    {"DEMO SOUNDS", 0, 0x20, 8, 2},   // DSW1 Demo Sounds
    {"BONUS LIFE", 1, 0x38, 10, 15},   // DSW2 Bonus Life
    {"LIVES", 1, 0xc0, 25, 4},   // DSW2 Lives
    {"COIN A", 1, 0x07, 29, 8},   // DSW2 Coin A
};

static const dips_option_t mappy_dips_opt[] = {
    {0x07, DIPS_ALWAYS, 0, 0, "RANK A"},
    {0x06, DIPS_ALWAYS, 0, 0, "RANK B"},
    {0x05, DIPS_ALWAYS, 0, 0, "RANK C"},
    {0x04, DIPS_ALWAYS, 0, 0, "RANK D"},
    {0x03, DIPS_ALWAYS, 0, 0, "RANK E"},
    {0x02, DIPS_ALWAYS, 0, 0, "RANK F"},
    {0x01, DIPS_ALWAYS, 0, 0, "RANK G"},
    {0x00, DIPS_ALWAYS, 0, 0, "RANK H"},
    {0x00, DIPS_ALWAYS, 0, 0, "OFF"},
    {0x20, DIPS_ALWAYS, 0, 0, "ON"},
    {0x18, 1 | DIPS_NE, 0xc0, 0x80, "20K ONLY"},
    {0x30, 1 | DIPS_NE, 0xc0, 0x80, "20K & 60K ONLY"},
    {0x38, 1 | DIPS_NE, 0xc0, 0x80, "20K & 70K ONLY"},
    {0x10, 1 | DIPS_NE, 0xc0, 0x80, "20K,70K +70K"},
    {0x28, 1 | DIPS_NE, 0xc0, 0x80, "20K & 80K ONLY"},
    {0x08, 1 | DIPS_NE, 0xc0, 0x80, "20K,80K +80K"},
    {0x20, 1 | DIPS_NE, 0xc0, 0x80, "30K & 100K ONLY"},
    {0x20, 1, 0xc0, 0x80, "30K ONLY"},
    {0x38, 1, 0xc0, 0x80, "30K & 80K ONLY"},
    {0x30, 1, 0xc0, 0x80, "30K & 100K ONLY"},
    {0x10, 1, 0xc0, 0x80, "30K,100K +100K"},
    {0x28, 1, 0xc0, 0x80, "30K & 120K ONLY"},
    {0x18, 1, 0xc0, 0x80, "40K ONLY"},
    {0x08, 1, 0xc0, 0x80, "40K,120K +120K"},
    {0x00, DIPS_ALWAYS, 0, 0, "NONE"},
    {0x40, DIPS_ALWAYS, 0, 0, "1"},
    {0x00, DIPS_ALWAYS, 0, 0, "2"},
    {0xc0, DIPS_ALWAYS, 0, 0, "3"},
    {0x80, DIPS_ALWAYS, 0, 0, "5"},
    {0x01, DIPS_ALWAYS, 0, 0, "3 COINS/1 CREDIT"},
    {0x03, DIPS_ALWAYS, 0, 0, "2 COINS/1 CREDIT"},
    {0x00, DIPS_ALWAYS, 0, 0, "3 COINS/2 CREDITS"},
    {0x07, DIPS_ALWAYS, 0, 0, "1 COIN/1 CREDIT"},
    {0x02, DIPS_ALWAYS, 0, 0, "2 COINS/3 CREDITS"},
    {0x06, DIPS_ALWAYS, 0, 0, "1 COIN/2 CREDITS"},
    {0x05, DIPS_ALWAYS, 0, 0, "1 COIN/3 CREDITS"},
    {0x04, DIPS_ALWAYS, 0, 0, "1 COIN/6 CREDITS"},
};

static const dips_game_t mappy_dips = {
    "MAPPY", "mappy", 2, 5, 0,
    {0xff, 0xff},
    {0x27, 0xff},
    mappy_dips_sw, mappy_dips_opt,
};
