/* run extract: the extraction shuttle called to a place of our own. bridge\extract.txt holds "x y z [type]" (type 7, the
 * extraction beacon, if left out). What the game does itself at game.dll+0x6A6600, without its checks (objectives done, a
 * shuttle already called) and with our place instead of the map's extraction. Host only. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hellforge_mod.h"
#include "hellforge_functions.h"
#define FILE_IN "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\extract.txt"
static const HfApi* hf;
static uintptr_t P(uintptr_t a) { uintptr_t v = 0; return a && !hf->read(a, &v, 8) ? v : 0; }
static uint32_t U(uintptr_t a) { uint32_t v = 0; return a && !hf->read(a, &v, 4) ? v : 0; }
__declspec(dllexport) int bridge_run(const HfApi* api, HfMod* mod, uintptr_t game, char* out, int room)
{
    hf = api;
    float at[4] = {0};
    unsigned type = 7;
    FILE* f = fopen(FILE_IN, "r");
    int got = f ? fscanf(f, "%f %f %f %u", &at[0], &at[1], &at[2], &type) : 0;
    if (f) fclose(f);
    if (got < 3) { snprintf(out, room, "no place in extract.txt"); return -1; }
    HfFn_ActivateStratagemBeacon activate = hf_fn_ActivateStratagemBeacon(mod);
    uintptr_t list = P(game + 0x3326E68), manager = 0, players = P(game + 0x3326468), squad = P(game + 0x347CE50);
    uint32_t count = U(list + 0x5B98);
    for (uint32_t i = 0; list && i < count && i < 4096 && !manager; i++)
        if (U(list + 0x5BA0 + i * 16 + 8) == 0x8F) manager = P(list + 0x5BA0 + i * 16);
    uintptr_t row = type && type < 1200 ? P(game + 0x37CB600 + (uintptr_t)type * 8) : 0;
    if (!activate || !manager || !players || !U(players + 0x88) || !row) { snprintf(out, room, "missing: call %d manager %d players %d row %d", !!activate, !!manager, !!players, !!row); return -1; }
    if (U(row + 0x3C) == 0) { snprintf(out, room, "type %u needs a thrown beacon", type); return -1; }
    uint32_t entity = U(P(players + 0xE8) + 8), slot = 0xFFFFFFFFu, held = squad ? U(squad + 0x38 + 0x788) : 0;
    for (uint32_t i = 0; i < held && i < 32; i++) if (U(squad + 0x38 + 0x188 + i * 0x30) == type) { slot = i; break; }
    static uint8_t record[0x1000];
    memset(record, 0, sizeof record);
    memcpy(record + 0x610, at, 12);
    uint64_t r = activate((void*)manager, -1, entity, at, record, type, slot, 0, 0, 0);
    snprintf(out, room, "type %u (delivery kind %u) at %.1f %.1f %.1f, caller %u, slot %d of %u: returned %llx", type, U(row + 0x3C), (double)at[0], (double)at[1], (double)at[2], entity, (int)slot, held, (unsigned long long)r);
    return 0;
}
