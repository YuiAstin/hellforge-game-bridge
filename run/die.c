/* run die: ends the life of an entity (bridge\entity.txt: its number), the way a deadly hit does: a respawn is what follows for a Helldiver. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hellforge_mod.h"
#include "hellforge_functions.h"
#include "hellforge_globals.h"
#define HASH_AT 0x1030
#define FILE_IN "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\entity.txt"
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    unsigned e = 0;
    FILE* f = fopen(FILE_IN, "r");
    (void)hf; (void)game;
    if (f) { if (fscanf(f, "%u", &e) != 1) e = 0; fclose(f); }
    HfFn_SetLifeState set = hf_fn_SetLifeState(mod);
    uint8_t* m = (uint8_t*)hf_global_HealthManager(mod);
    if (!e || !m || !set) { snprintf(out, room, "no entity or no way"); return -1; }
    /* the manager's entity table: entries, how many, the empty key, the multiplier */
    uint64_t* entries; uint32_t n, empty, mult, index = UINT32_MAX;
    memcpy(&entries, m + HASH_AT, 8); memcpy(&n, m + HASH_AT + 8, 4); memcpy(&empty, m + HASH_AT + 12, 4); memcpy(&mult, m + HASH_AT + 16, 4);
    for (uint32_t i = 0; i < n; i++)
    {
        uint32_t row[2];
        memcpy(row, entries + ((e * mult + i) & (n - 1)), 8);
        if (row[0] == e) { index = row[1]; break; }
        if (row[0] == empty) break;
    }
    if (index == UINT32_MAX) { snprintf(out, room, "entity %u has no health", e); return -1; }
    set(m, index, 2, 0, 0);
    snprintf(out, room, "entity %u, health record %u: dead", e, index);
    return 0;
}
