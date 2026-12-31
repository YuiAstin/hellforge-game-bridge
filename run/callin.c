/* run callin: a stratagem's beacon, active at once at a place (bridge\callin.txt: type x y), as if the Helldiver had thrown it there. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hellforge_mod.h"
#include "hellforge_functions.h"
#define FILE_IN "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\callin.txt"
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    static uint8_t record[0x1000];
    unsigned type = 0, me = 0;
    float at[4] = {0};
    FILE* f = fopen(FILE_IN, "r");
    (void)hf;
    if (!f || fscanf(f, "%u %u %f %f", &me, &type, &at[0], &at[1]) != 4) { if (f) fclose(f); snprintf(out, room, "callin.txt: <Helldiver's entity> <type> <x> <y>"); return -1; }
    fclose(f);
    HfFn_ActivateStratagemBeacon activate = hf_fn_ActivateStratagemBeacon(mod);
    uintptr_t list = 0, manager = 0;
    uint32_t n = 0, id = 0;
    memcpy(&list, (void*)(game + 0x3326E68), 8);
    if (!activate || !list) return -1;
    memcpy(&n, (void*)(list + 0x5B98), 4);
    for (uint32_t i = 0; i < n && i < 4096 && !manager; i++) { memcpy(&id, (void*)(list + 0x5BA0 + i * 16 + 8), 4); if (id == 0x8F) memcpy(&manager, (void*)(list + 0x5BA0 + i * 16), 8); }
    if (!manager) { snprintf(out, room, "no beacon manager among %u", n); return -1; }
    memset(record, 0, sizeof record);
    memcpy(record + 0x610, at, 12);
    activate((void*)manager, -1, me, at, record, type, 0xFFFFFFFFu, 0, 0, 0);
    snprintf(out, room, "type %u called at %.1f %.1f", type, (double)at[0], (double)at[1]);
    return 0;
}
