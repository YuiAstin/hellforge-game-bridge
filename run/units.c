/* run units: where the units of given resources are, in every world of the engine. bridge\units.txt: a resource name or 0x hash a line. Reads only. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "hellforge_mod.h"
#include "hellforge_functions.h"
#define DIR "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\"
static const HfApi* hf;
static uintptr_t P(uintptr_t a) { uintptr_t v = 0; return a && !hf->read(a, &v, 8) ? v : 0; }
static uint32_t U(uintptr_t a) { uint32_t v = 0; return a && !hf->read(a, &v, 4) ? v : 0; }
__declspec(dllexport) int bridge_run(const HfApi* api, HfMod* mod, uintptr_t game, char* out, int room)
{
    hf = api;
    HfFn_MainWorld mainWorld = hf_fn_MainWorld(mod);
    HfFn_UnitNodeWorldPosition at = hf_fn_UnitNodeWorldPosition(mod);
    uintptr_t world = mainWorld ? (uintptr_t)mainWorld() : 0, other = P(game + 0x346BFA0);
    int len = snprintf(out, room, "main world %p, the game's %p;", (void*)world, (void*)other);
    char line[128];
    FILE* f = fopen(DIR "units.txt", "r");
    while (f && at && fgets(line, sizeof line, f) && len < room - 160)
    {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0]) continue;
        uint64_t want = !strncmp(line, "0x", 2) ? strtoull(line, NULL, 16) : hf->resource_hash(line);
        for (int w = 0; w < 2; w++)
        {
            uintptr_t in = w ? other : world, list = P(in + 0x2305C0);
            uint32_t n = U(in + 0x2305B8), found = 0;
            float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
            if (!in || (w && other == world) || n > 200000) continue;
            for (uint32_t i = 0; i < n; i++)
            {
                uintptr_t o = P(list + 8ull * i);
                if (!o || P(P(o + 0x30)) != want) continue;
                const float* p = at(U(o + 8), 0);
                found++;
                for (int k = 0; p && k < 3; k++) { lo[k] = fminf(lo[k], p[k]); hi[k] = fmaxf(hi[k], p[k]); }
            }
            len += snprintf(out + len, len < room ? room - len : 0, " %s%s: %u of %u", line, w ? " (game's)" : "", found, n);
            if (found) len += snprintf(out + len, len < room ? room - len : 0, " x %.0f..%.0f y %.0f..%.0f z %.1f..%.1f", (double)lo[0], (double)hi[0], (double)lo[1], (double)hi[1], (double)lo[2], (double)hi[2]);
            len += snprintf(out + len, len < room ? room - len : 0, ";");
        }
    }
    if (f) fclose(f);
    return 0;
}
