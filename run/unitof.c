/* run unitof: the unit of an entity (bridge\entity.txt: its number), in hex for pose, kids and sway, and where it stands. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hellforge_mod.h"
#include "hellforge_functions.h"
#define FILE_IN "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\entity.txt"
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    unsigned e = 0;
    FILE* f = fopen(FILE_IN, "r");
    (void)hf; (void)game;
    if (f) { if (fscanf(f, "%u", &e) != 1) e = 0; fclose(f); }
    HfFn_EntityDescriptor describe = hf_fn_EntityDescriptor(mod);
    HfFn_UnitNodeWorldPosition at = hf_fn_UnitNodeWorldPosition(mod);
    const uint8_t* d = e && describe ? (const uint8_t*)describe(e) : NULL;
    uint32_t unit = 0;
    if (d) memcpy(&unit, d + 12, 4);
    const float* p = unit && at ? at(unit, 0) : NULL;
    if (!p) { snprintf(out, room, "entity %u has no unit", e); return -1; }
    snprintf(out, room, "%08x at %.2f %.2f %.2f", unit, (double)p[0], (double)p[1], (double)p[2]);
    return 0;
}
