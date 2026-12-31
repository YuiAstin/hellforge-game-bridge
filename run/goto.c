/* run goto: puts an entity somewhere: bridge\goto.txt holds its number and x y z (the Helldiver's number: `me`). */
#include <stdint.h>
#include <stdio.h>
#include "hellforge_mod.h"
#define FILE_IN "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\goto.txt"
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    unsigned e = 0;
    float p[3];
    FILE* f = fopen(FILE_IN, "r");
    (void)mod;
    int n = f ? fscanf(f, "%u %f %f %f", &e, &p[0], &p[1], &p[2]) : 0;
    if (f) fclose(f);
    if (n != 4) { snprintf(out, room, "goto.txt: an entity and x y z are needed"); return -1; }
    if (!hf->code_matches(game + 0x5A2BB0, "48 89 5c 24 08 48 89 6c 24 10 56 57 41 54 41 56 41 57 48 83 ec 40")) { snprintf(out, room, "not the reviewed code"); return -1; }
    ((void (*)(void*, uint32_t, const float*))(game + 0x5A2BB0))(NULL, e, p);
    snprintf(out, room, "%u to %.1f %.1f %.1f", e, (double)p[0], (double)p[1], (double)p[2]);
    return 0;
}
