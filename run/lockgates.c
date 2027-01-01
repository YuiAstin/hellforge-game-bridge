/* run lockgates: every question of the lock-on scan (0x917120), asked with the game's own functions, for each thing with a side. Each but
 * "class" (one of the weapon's) must be 0 to pass; then where its lock point is, and its distance from the Helldiver. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include "hellforge_mod.h"
static uint64_t Q(uint64_t a) { return *(uint64_t*)a; }
static uint32_t D(uint64_t a) { return *(uint32_t*)a; }
static int Find(uint64_t map, uint32_t key, uint32_t* at)
{
    uint64_t t = Q(map);
    uint32_t n = D(map + 8), empty = D(map + 12), m = D(map + 16) * key;
    for (uint32_t i = 0; t && i < n; i++) { uint64_t e = t + 8ull * ((i + m) & (n - 1)); if (D(e) == key) { *at = D(e + 4); return *at != UINT32_MAX; } if (D(e) == empty) return 0; }
    return 0;
}
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t g, char* out, int room)
{
    uint64_t tags = Q(g + 0x3326430), list = Q(tags + 0x30), side = Q(g + 0x3326CB8), spawner = Q(g + 0x33265C8), scene = Q(Q(g + 0x3326308) + 0x18);
    uint32_t me = hf->entity_of_network(mod, D(Q(g + 0x3326468) + 0x3A8)), k, a = 0;
    float mine[3] = {0};
    int at = 0;
    for (int pass = 0; pass < 2; pass++)
        for (uint32_t i = 0; i < D(tags + 0xC) && at < room - 300; i++)
        {
            uint64_t h = Q(list + 8ull * i), r;
            uint32_t e = D(h + 8), unit = D(h + 12);
            if (!Find(side + 0x12050, e, &k) || (!pass && e != me)) continue;
            uint64_t p = Q(side + 0x12070) + 0x60ull * k;
            uint32_t node = D(p + 0x50) ? D(p + 0x10) : D(p);
            const float* w = ((const float* (*)(uint32_t, uint32_t))Q(scene + 0x88))(unit, node);
            if (!pass) { for (int j = 0; j < 3; j++) mine[j] = w[j]; continue; }
            r = ((uint64_t (*)(uint64_t))(g + 0x507920))(h);
            at += snprintf(out + at, room - at, "{%u %016llx dead %d gone %d tag39 %d spawner %d class %d same-side %d points %u node %u at %.1f %.1f %.1f dist %.1f} ", e, (unsigned long long)Q(h),
                           ((uint8_t (*)(uint64_t, uint32_t))(g + 0x927050))(Q(g + 0x3326688), e), ((int (*)(uint64_t, uint32_t))(g + 0x13E3A80))(0, unit), ((uint8_t (*)(uint64_t, uint32_t, uint64_t))(g + 0x6B5190))(0, e, 0x8000000000ull),
                           Find(spawner + 0x28, e, &a), r ? (int)D(r + 0x28) : -1, ((uint8_t (*)(uint64_t, uint32_t, uint32_t))(g + 0x8D4F40))(side, e, me), D(p + 0x50), node, (double)w[0], (double)w[1], (double)w[2],
                           (double)sqrtf((w[0] - mine[0]) * (w[0] - mine[0]) + (w[1] - mine[1]) * (w[1] - mine[1]) + (w[2] - mine[2]) * (w[2] - mine[2])));
        }
    return 0;
}
