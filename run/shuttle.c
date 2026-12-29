/* run shuttle: the extraction shuttle flown in from the sky. bridge\extract.txt holds "x y z [from x] [from y] [height]"; the
 * landing place, then how far off and how high it starts (default 0 -300 150). Host only. HellForge's spawn_pelican
 * (actions.c, SkyeShade) shows what the spawn call takes; that one is the transport Pelican, this the extraction one. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hellforge_mod.h"
#define FILE_IN "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\extract.txt"
#define SPAWN 0xFD9710u
#define SHUTTLE UINT64_C(0xEF3A4136B21592CB)
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    float at[4] = {0}, off[3] = {0, -300, 150};
    FILE* f = fopen(FILE_IN, "r");
    int got = f ? fscanf(f, "%f %f %f %f %f %f", &at[0], &at[1], &at[2], &off[0], &off[1], &off[2]) : 0;
    (void)mod;
    if (f) fclose(f);
    if (got < 3) { snprintf(out, room, "no place in extract.txt"); return -1; }
    if (!hf->code_matches(game + SPAWN, "4c 8b dc 49 89 5b 10 49 89 73 20 57 48 81 ec a0 00 00 00")) { snprintf(out, room, "another build"); return -1; }
    uintptr_t world = 0, table = 0;
    int there = 0;
    if (!hf->read(game + 0x346BF98, &world, 8) && world && !hf->read(world + 0xF12898, &table, 8) && table)
        for (uint32_t i = 0, k = (uint32_t)(SHUTTLE % 28); i < 28; i++, k = (k + 1) % 28)
        {
            uint64_t r = 0;
            if (hf->read(table + k * 16ull, &r, 8)) break;
            if (r == SHUTTLE) there = 1;
        }
    float l = sqrtf(off[0] * off[0] + off[1] * off[1]), fx = l > 1 ? -off[0] / l : 0, fy = l > 1 ? -off[1] / l : 1;
    static uint8_t context[0x1000];
    _Alignas(8) uint8_t d[0x58] = {1};
    memset(context, 0, sizeof context);
    memcpy(context + 0x610, at, 12);
    uint32_t none = 0x7FFF, entity = 0;
    float pose[16] = {fy, -fx, 0, 0, fx, fy, 0, 0, 0, 0, 1, 0, at[0] + off[0], at[1] + off[1], at[2] + off[2], 1};
    void* c = context;
    memcpy(d + 4, &none, 4); memcpy(d + 8, pose, sizeof pose); memcpy(d + 0x48, &c, 8);
    ((uint32_t* (*)(uint32_t*, uint64_t, void*))(game + SPAWN))(&entity, SHUTTLE, d);
    snprintf(out, room, "shuttle entity %u (in the first table: %d) to %.1f %.1f %.1f from %.0f %.0f %.0f", entity, there, (double)at[0], (double)at[1], (double)at[2], (double)pose[12], (double)pose[13], (double)pose[14]);
    return 0;
}
