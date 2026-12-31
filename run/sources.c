/* run sources: how many sound sources the game's sound world holds. One that only climbs is a leak: a unit's list of them
 * takes about 1000 before the game closes. (WwiseApi +0x590 makes a source, +0x598 ends it, +0x5A0 answers -1 for one that is gone.) */
#include <stdint.h>
#include <stdio.h>
#include "hellforge_mod.h"
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    uint64_t g = 0, w = 0;
    uint32_t sources = 0, objects = 0;
    (void)mod;
    if (hf->read(game + 0x3326340, &g, 8) || !g || hf->read(g + 0x10F8, &w, 8) || !w || hf->read(w + 0x2A1F0, &sources, 4) || hf->read(w + 0x2A1C0, &objects, 4)) { snprintf(out, room, "no sound world"); return -1; }
    snprintf(out, room, "%u sources on %u objects", sources, objects);
    return (int)sources;
}
