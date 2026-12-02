// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Parrot Cart contributors
//
// mpdips.c -- lib/dips, the settings page and mappy.dip, built with the
// plugin's sources: the Mac's builds (test/host, sim/) take every .c in
// src/, as the cart's build takes this one (at -Os, with the card's code).
//
// DIPS_NO_CREATE: the menu makes mappy.dip (firmware 1.14, USES dips), and
// the plugin only writes into it. Making the file itself takes fsro's
// fs_create() and its buffers, about 24 KB with the page, and the plugin
// has 17 KB to spare.
#define DIPS_NO_CREATE
#include "dips/dips.c"
#include "dips/dipscard.c"
