// restart.c -- mp_reset() is the board at power on: the settings page
// (keypad 3) starts the board again with its DIP switches changed, and a
// restart must leave nothing of the run before it. Not for the cart.
//
//   restart ROMDIR fresh|again OUT
//
// ROMDIR holds MAME's mappy set, unzipped (test/mp/setup.sh makes one).
// "fresh" powers the board on with DSW1 fd (rank C) and DSW2 bf (5 lives)
// and plays a scripted coin, start and run; "again" powers it on with
// MAME's ff ff, plays a game for a while, then mp_reset()s it with fd bf
// and plays the same script. Each writes a line a frame (the RAM's, the
// 15XX's and the 58XXs' hash, both CPUs' registers and cycles, the sound's
// samples' hash) to OUT: the two files must be the same.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mp.h"
#include "mpsnd.h"

static uint8_t maincpu[0x6000], sub[0x2000], tiles[0x1000], spr0[0x2000], spr1[0x2000], proms[0x220], wave[0x100];

static void load(const char *dir, const char *name, uint8_t *dst, size_t size) {
	char path[1024];
	snprintf(path, sizeof path, "%s/%s", dir, name);
	FILE *f = fopen(path, "rb");
	if (!f || fread(dst, 1, size, f) != size) { fprintf(stderr, "restart: can't read %s\n", path); exit(2); }
	fclose(f);
}

static uint32_t fnv(uint32_t h, const void *v, size_t n) {
	const uint8_t *p = v;
	while (n--) h = (h ^ *p++) * 16777619u;
	return h;
}

// a coin at 1000, a start at 1060, then left and right in turns, a door now and then
static void inputs(int n) {
	uint8_t coins = n >= 1000 && n < 1006 ? 0x01 : 0, b = n >= 1060 && n < 1066 ? 0x04 : 0, p1 = 0;
	if (n >= 1120) {
		p1 = (n / 80) & 1 ? 0x02 : 0x08;
		if (n % 200 < 4) b |= 0x01;
	}
	mp_in.coins = (uint8_t)(0x0f & ~coins);
	mp_in.p1 = (uint8_t)(0x0f & ~p1);
	mp_in.buttons = (uint8_t)(0x0f & ~b);
}

static void play(FILE *out, int frames) {
	for (int n = 1; n <= frames; n++) {
		mp_frame();
		inputs(n);
		uint32_t h = fnv(2166136261u, mp_mem, sizeof mp_mem);
		h = fnv(h, mp_snd, sizeof mp_snd);
		h = fnv(h, mp_io, sizeof mp_io);
		h = fnv(h, &mp_scroll, 1);
		h = fnv(h, &mp_latch, 1);
		for (int c = 0; c < 2; c++) {
			uint16_t r[6];
			mp_regs(c, r);
			h = fnv(h, r, sizeof r);
			uint8_t r8[2] = {mp_regs8(c, 0), mp_regs8(c, 1)};
			h = fnv(h, r8, 2);
		}
		uint32_t s = 2166136261u;
		uint64_t now = mp_snd_now();
		while (mpsnd_tick() + 4 <= now) {
			int32_t v = mpsnd_run(4);
			s = fnv(s, &v, sizeof v);
		}
		if (out)
			fprintf(out, "%d %08x %08x %llu %llu %llu %u %u\n", n, h, s, (unsigned long long)mp_time(),
			        (unsigned long long)mp_cycles(0), (unsigned long long)mp_cycles(1), mp_frames, mp_watchdog_fired);
	}
}

int main(int argc, char **argv) {
	if (argc != 4 || (strcmp(argv[2], "fresh") && strcmp(argv[2], "again"))) {
		fprintf(stderr, "usage: restart ROMDIR fresh|again OUT\n");
		return 2;
	}
	const char *dir = argv[1];
	load(dir, "mpx_3.1d", maincpu, 0x2000);
	load(dir, "mp1_2.1c", maincpu + 0x2000, 0x2000);
	load(dir, "mpx_1.1b", maincpu + 0x4000, 0x2000);
	load(dir, "mp1_4.1k", sub, 0x2000);
	load(dir, "mp1_5.3b", tiles, 0x1000);
	load(dir, "mp1_6.3m", spr0, 0x2000);
	load(dir, "mp1_7.3n", spr1, 0x2000);
	load(dir, "mp1-5.5b", proms, 0x20);
	load(dir, "mp1-6.4c", proms + 0x20, 0x100);
	load(dir, "mp1-7.5k", proms + 0x120, 0x100);
	load(dir, "mp1-3.3m", wave, 0x100);
	mp_roms_t roms = {maincpu, sub, tiles, spr0, spr1, proms, wave};
	FILE *out = fopen(argv[3], "w");
	if (!out) { perror(argv[3]); return 2; }
	inputs(0);
	if (!strcmp(argv[2], "fresh")) {
		mp_in.dsw1 = 0xfd;
		mp_in.dsw2 = 0xbf;
		mpsnd_init(wave);
		mp_init(&roms);
	} else {
		mpsnd_init(wave);
		mp_init(&roms);
		play(NULL, 3000);                   // a game, under way
		// the graphics' ROMs gone, as on the cart once mp_init has decoded them
		memset(tiles, 0, sizeof tiles);
		memset(spr0, 0, sizeof spr0);
		memset(spr1, 0, sizeof spr1);
		mp_in.dsw1 = 0xfd;
		mp_in.dsw2 = 0xbf;
		inputs(0);
		mpsnd_init(wave);                   // (the plugin's page_back: mpsnd_init, mp_reset)
		mp_reset();
	}
	play(out, 3600);
	fclose(out);
	printf("restart %s: 3600 frames, main CPU at %llu cycles\n", argv[2], (unsigned long long)mp_cycles(0));
	return 0;
}
