/* run sees: entity ids in sees.txt (beside entity.txt): for each its side (faction mask), and if it has eyes, the sides it is on, what it lists and what is in its
 * list of enemies. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <windows.h>
#include "hellforge_mod.h"
static int Rd(uintptr_t at, void* out, size_t n) { SIZE_T got = 0; return at > 0x10000 && ReadProcessMemory(GetCurrentProcess(), (void*)at, out, n, &got) && got == n; }
static uintptr_t P(uintptr_t at) { uintptr_t v = 0; Rd(at, &v, 8); return v; }
static int Find(uintptr_t map, uint32_t key, uint32_t* out)
{
    uintptr_t rows = P(map);
    uint32_t h[3], row[2];
    if (!rows || !Rd(map + 8, h, 12) || !h[0]) return 0;
    for (uint32_t i = 0; i < h[0]; i++) { if (!Rd(rows + 8ull * ((i + h[2] * key) & (h[0] - 1)), row, 8)) return 0; if (row[0] == key) { *out = row[1]; return row[1] != 0xFFFFFFFFu; } if (row[0] == h[1]) return 0; }
    return 0;
}
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    char path[MAX_PATH];
    int at = 0;
    uint32_t e, i;
    snprintf(path, sizeof path, "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\sees.txt");
    FILE* f = fopen(path, "r");
    if (!f) { snprintf(out, room, "no %s", path); return 1; }
    uintptr_t fm = P(game + 0x3326CB8), pm = P(game + 0x3326548);
    while (fscanf(f, "%u", &e) == 1 && at < room - 400)
    {
        uint32_t mask = 0xFFFFFFFFu, n = 0, own[2] = {0, 0};
        if (Find(fm + 0x12050, e, &i)) Rd(P(fm + 0x12078) + 4ull * i, &mask, 4);
        at += snprintf(out + at, room - at, "{%u side %x", e, mask);
        if (Find(pm + 0x30, e, &i))
        {
            uintptr_t r = P(pm + 0x50) + 0x13F8ull * i;
            Rd(r + 0x13E8, own, 8); Rd(r + 0x310, &n, 4);
            at += snprintf(out + at, room - at, " eyes of %x lists %x enemies %u:", own[0], own[1], n);
            for (uint32_t k = 0; k < n && k < 16; k++) { uint32_t w[20]; if (Rd(r + 0x318 + 0x50ull * k, w, sizeof w)) at += snprintf(out + at, room - at, " %u/%u/%x", w[0], w[1], w[19]); }
        }
        at += snprintf(out + at, room - at, "} ");
    }
    fclose(f);
    return 0;
}
