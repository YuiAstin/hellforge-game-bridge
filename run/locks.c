/* run locks: the lock-on weapons alive now ([game+0x3326BD8]): what each may lock (its size classes), its lock, and the targets its scan
 * holds, with what the line to each target hit (any unit but the target itself refuses it, save the six of the target's side record). */
#include <stdint.h>
#include <stdio.h>
#include "hellforge_mod.h"
static const HfApi* hf;
static uint64_t P(uint64_t a) { uint64_t v = 0; return a > 0x10000 && !hf->read((uintptr_t)a, &v, 8) ? v : 0; }
static uint32_t U(uint64_t a) { uint32_t v = 0; return a > 0x10000 && !hf->read((uintptr_t)a, &v, 4) ? v : 0; }
static float F(uint64_t a) { float v = 0; return a > 0x10000 && !hf->read((uintptr_t)a, &v, 4) ? v : 0; }
__declspec(dllexport) int bridge_run(const HfApi* api, HfMod* mod, uintptr_t game, char* out, int room)
{
    (void)mod; hf = api;
    uint64_t m = P(game + 0x3326BD8), scene = P(P(game + 0x3326308) + 0x18), rays = P(m + 0x810);
    uint32_t n = U(m + 0x834), c = U(m + 8);
    int at = snprintf(out, room, "%u weapons, %u targets;", n, c);
    for (uint32_t i = 0; i < n && i < 6 && at < room - 200; i++)
    {
        uint64_t h = P(P(m + 0x858) + 8ull * i), rec = h ? ((uint64_t (*)(uint64_t))(game + 0x506FE0))(h) : 0, st = P(m + 0x860) + 12ull * i, lk = P(m + 0x870) + 20ull * i;
        at += snprintf(out + at, room - at, " [%u %016llx on %u cone %.3f unaimed %u classes %x(%08x %08x) lock %.2f %u net %x node %u]", U(h + 8), (unsigned long long)P(h), U(rec + 0x1C) & 255, (double)F(rec + 0x24), U(rec + 0x28) & 255,
                       U(st + 4), U(rec + 0x40), U(rec + 0x44), (double)F(lk + 4), U(lk + 8) & 255, U(lk + 12), U(lk + 16));
    }
    if (n && at < room - 500)
    {
        uint64_t h = P(P(m + 0x858)), rec = ((uint64_t (*)(uint64_t))(game + 0x506FE0))(h);
        at += snprintf(out + at, room - at, " aimed %d state %x %x %x; record", ((int (*)(uint64_t, uint32_t))(game + 0x742FE0))(P(game + 0x3326A38), U(h + 8)), U(P(m + 0x860)), U(P(m + 0x860) + 4), U(P(m + 0x860) + 8));
        for (int k = 0; k < 0x7C; k += 4) at += snprintf(out + at, room - at, " %x", U(rec + k));
    }
    for (uint32_t i = 0; i < c && i < 12 && at < room - 200; i++)
    {
        uint64_t e = m + 12 + 64ull * i;
        uint32_t slot = U(e + 12);
        uint64_t ray = slot ? rays + 64ull * (slot - 1) : 0, hits = ray ? P(ray + 8) : 0;
        uint32_t k = ray ? U(ray + 0x30) : 0, unit = k ? U(hits + 0x1C) : 0;
        uint64_t res = unit && ((uint8_t (*)(uint32_t))P(scene + 0x720))(unit) ? ((uint64_t (*)(uint32_t))P(scene + 0x750))(unit) : 0;
        at += snprintf(out + at, room - at, " {net %x node %u ray %u hits %u unit %x %016llx}", U(e + 4), U(e + 8), slot, k, unit, (unsigned long long)res);
    }
    return (int)c;
}
