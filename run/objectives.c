/* run objectives: every objective of the mission, and each main one or step that is still open made done (the host's own call).
 * For looking at what comes after a mission without playing it. Build 25480438. */
#include <stdint.h>
#include <stdio.h>
#include "hellforge_mod.h"
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    uintptr_t m = 0, heads = 0, inst = 0, net = 0;
    uint32_t n = 0;
    int at = 0;
    (void)mod;
    if (!hf->code_matches(game + 0x5D7CE0, "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 56 48 83 EC 20")) { snprintf(out, room, "another build"); return -1; }
    if (hf->read(game + 0x3326DA0, &m, 8) || !m || hf->read(m + 0x24, &n, 4) || hf->read(m + 0x50, &heads, 8) || hf->read(m + 0x60, &inst, 8) || hf->read(m + 0x68, &net, 8)) { snprintf(out, room, "no objectives"); return -1; }
    for (uint32_t i = 0; i < n && i < 16 && at < room - 80; i++)
    {
        uintptr_t h = 0;
        uint64_t res = 0;
        uint32_t e = 0, cls = 9, state = 9, was;
        if (hf->read(heads + 8u * i, &h, 8) || !h || hf->read(h, &res, 8) || hf->read(h + 8, &e, 4) || hf->read(inst + 0x1078u * i + 0x1038, &cls, 4) || hf->read(net + 100u * i + 0x20, &state, 4)) continue;
        was = state;
        for (int k = 0; k < 8 && cls < 2 && state == 0; k++) { ((void (*)(uintptr_t, uint32_t))(game + 0x5D7CE0))(m, e); hf->read(net + 100u * i + 0x20, &state, 4); }
        at += snprintf(out + at, room - at, "%016llx class %u state %u > %u; ", (unsigned long long)res, cls, was, state);
    }
    return (int)n;
}
