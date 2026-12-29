/* run pelican: the behaviour records of every extraction shuttle (behaviour 202): stage, target, fields. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hellforge_mod.h"
static const HfApi* hf;
static uintptr_t P(uintptr_t a) { uintptr_t v = 0; return a && !hf->read(a, &v, 8) ? v : 0; }
static uint32_t U(uintptr_t a) { uint32_t v = 0; return a && !hf->read(a, &v, 4) ? v : 0; }
__declspec(dllexport) int bridge_run(const HfApi* api, HfMod* mod, uintptr_t game, char* out, int room)
{
    (void)mod; hf = api;
    uintptr_t m = P(game + 0x3326740), r = P(m + 0x60);
    int len = snprintf(out, room, "records %p", (void*)r), found = 0;
    for (uint32_t i = 0; r && i < 2048 && found < 3; i++)
    {
        uintptr_t a = r + i * 0x1F8ull;
        if (U(a) != 202) continue;
        found++;
        len += snprintf(out + len, room - len, " | record %u:", i);
        for (int k = 0; k < 0x1F8 && len < room - 40; k += 4)
        {
            uint32_t u = U(a + k); float v; memcpy(&v, &u, 4);
            if (!u) continue;
            if ((v > 0.001f && v < 1e6f) || (v < -0.001f && v > -1e6f)) len += snprintf(out + len, room - len, " %x=%g", k, (double)v); else len += snprintf(out + len, room - len, " %x=0x%x", k, u);
        }
    }
    return found;
}
