/* run lockable: what the game's lock-on scan (game.dll 0x917120, 0x917BF0) asks of a target, for everything alive now, to bridge\lockable.txt:
 * the tags 0x8000000 and 0x8000000000 (one needed), its size class (health record +0x28, must be one the weapon allows), its side,
 * its lock points (nodes) and the six collision bodies the aim ray must hit (record of its side, +0x10). */
#include <stdint.h>
#include <stdio.h>
#include "hellforge_mod.h"
#define FILE_OUT "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\lockable.txt"
static const HfApi* hf;
static uint64_t P(uint64_t a) { uint64_t v = 0; return a > 0x10000 && !hf->read((uintptr_t)a, &v, 8) ? v : 0; }
static uint32_t U(uint64_t a) { uint32_t v = 0; return a > 0x10000 && !hf->read((uintptr_t)a, &v, 4) ? v : 0; }
static int Find(uint64_t map, uint32_t key, uint32_t* at)
{
    uint64_t t = P(map);
    uint32_t n = U(map + 8), empty = U(map + 12), m = U(map + 16) * key;
    for (uint32_t i = 0; t && i < n && i < 4096; i++)
    {
        uint64_t e = t + 8ull * ((i + m) & (n - 1));
        uint32_t k = U(e);
        if (k == key) { *at = U(e + 4); return *at != UINT32_MAX; }
        if (k == empty) return 0;
    }
    return 0;
}
__declspec(dllexport) int bridge_run(const HfApi* api, HfMod* mod, uintptr_t game, char* out, int room)
{
    (void)mod; hf = api;
    uint64_t tags = P(game + 0x3326430), side = P(game + 0x3326CB8), list = P(tags + 0x30);
    uint32_t n = U(tags + 0xC), shown = 0;
    FILE* f = fopen(FILE_OUT, "w");
    if (!f || !list) { if (f) fclose(f); snprintf(out, room, "nothing to read"); return -1; }
    for (uint32_t i = 0; i < n && i < 4096; i++)
    {
        uint64_t h = P(list + 8ull * i), type = P(h), mask = 0;
        uint32_t e = U(h + 8), at;
        int seen = Find(tags + 0x18, e, &at);
        if (seen) mask = P(P(tags + 0x38) + 8ull * at);
        uint64_t health = ((uint64_t (*)(uint64_t))(game + 0x507920))(h), rec = ((uint64_t (*)(uint64_t))(game + 0x4FA2B0))(h);
        fprintf(f, "%u type %016llx tags %016llx health %llx class %d", e, (unsigned long long)type, (unsigned long long)mask, (unsigned long long)!!health, health ? (int)U(health + 0x28) : -1);
        if (Find(side + 0x12050, e, &at))
        {
            uint64_t p = P(side + 0x12070) + 0x60ull * at;
            fprintf(f, " side %u points %u:", U(P(side + 0x12078) + 4ull * at), U(p + 0x50));
            for (uint32_t k = 0; k < U(p + 0x50) && k < 16; k++) fprintf(f, " %u", U(p + 0x10 + 4 * k));
            fprintf(f, " default %u", U(p));
        }
        else fprintf(f, " no side");
        if (rec) { fprintf(f, " rec"); for (int k = 0; k < 0x98; k += 8) fprintf(f, " %llx", (unsigned long long)P(rec + k)); }
        fprintf(f, "\n"); shown++;
    }
    fclose(f);
    snprintf(out, room, "%u written", shown);
    return 0;
}
