/* run pods: every hellpod in the mission: its entity, where it is, its resource, what it carries, and its record's words that look like
 * numbers. And the local Helldiver: the player list's respawn place. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hellforge_mod.h"
#include "hellforge_functions.h"
#define R(a, v) memcpy(&(v), (const void*)(a), sizeof(v))
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    uintptr_t m = 0, pl = 0, d = 0, rec = 0, x = 0;
    uint32_t n = 0, players = 0;
    int k = 0;
    (void)hf;
    HfFn_UnitNodeWorldPosition at = hf_fn_UnitNodeWorldPosition(mod);
    R(game + 0x3326468, pl);
    if (pl)
    {
        float p[3];
        R(pl + 0x84, players);
        R(pl + 0x10C, p);
        k += snprintf(out + k, room - k, "players %u; slot 0 respawn %.1f %.1f %.1f;", players, (double)p[0], (double)p[1], (double)p[2]);
    }
    R(game + 0x3326D58, m);
    if (!m) return 0;
    R(m + 0x2C, n); R(m + 0x58, d); R(m + 0x68, rec);
    k += snprintf(out + k, room - k, " %u pods", n);
    for (uint32_t i = 0; i < n && i < 12 && k < room - 700; i++)
    {
        uint64_t res = 0; uint32_t e = 0, unit = 0, own = 0;
        R(d + 8 * i, x);
        if (!x) continue;
        R(x, res); R(x + 8, e); R(x + 12, unit); R(x + 0x14, own);
        const float* p = at ? at(unit, 0) : NULL;
        k += snprintf(out + k, room - k, " | entity %u res %016llx own %u at %.1f %.1f %.1f:", e, (unsigned long long)res, own & 1, p ? (double)p[0] : 0, p ? (double)p[1] : 0, p ? (double)p[2] : 0);
        for (int w = 0; w < 40 && k < room - 60; w++)
        {
            uint32_t u; float f;
            R(rec + 0xA0ull * i + 4 * w, u); memcpy(&f, &u, 4);
            if (!u) continue;
            if (isfinite(f) && fabsf(f) > 1e-3f && fabsf(f) < 1e5f) k += snprintf(out + k, room - k, " %x=%.2f", 4 * w, (double)f);
            else k += snprintf(out + k, room - k, " %x:%x", 4 * w, u);
        }
    }
    return 0;
}
