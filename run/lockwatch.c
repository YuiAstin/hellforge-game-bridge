/* run lockwatch: watches the lock-on scan put a target on its list (0x916C10): the first run hooks it, each later one says, per target, how often
 * it was asked, how often the list grew, and the last numbers it was given. Stays loaded until the game closes. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "hellforge_mod.h"
typedef void (*InsertFn)(uint64_t m, uint64_t weapon, uint64_t who, const float* at, uint32_t node, const float* from, float range, const float* screen, float cone);
static InsertFn s_was;
static struct { uint32_t e; unsigned asked, grew; float at[3], from[3], range, screen[2], cone; uint32_t count; } s_seen[24];
static void Watch(uint64_t m, uint64_t weapon, uint64_t who, const float* at, uint32_t node, const float* from, float range, const float* screen, float cone)
{
    uint32_t e = *(uint32_t*)(who + 8), n = *(uint32_t*)(m + 8);
    int k = 0;
    s_was(m, weapon, who, at, node, from, range, screen, cone);
    while (k < 23 && s_seen[k].e && s_seen[k].e != e) k++;
    s_seen[k].e = e; s_seen[k].asked++; s_seen[k].grew += *(uint32_t*)(m + 8) > n; s_seen[k].count = *(uint32_t*)(m + 8);
    memcpy(s_seen[k].at, at, 12); memcpy(s_seen[k].from, from, 12); memcpy(s_seen[k].screen, screen, 8);
    s_seen[k].range = range; s_seen[k].cone = cone;
}
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    HMODULE me;
    int at = 0;
    if (!s_was)
    {
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (const char*)&s_was, &me);
        int r = hf->hook(mod, game + 0x916C10, (void*)Watch, (void**)&s_was);
        snprintf(out, room, r ? "could not be hooked (%d)" : "watching", r);
        return r;
    }
    for (int k = 0; k < 24 && s_seen[k].e && at < room - 220; k++)
        at += snprintf(out + at, room - at, "{%u asked %u grew %u list %u at %.1f %.1f %.1f from %.1f %.1f %.1f range %.0f screen %.0f %.0f cone %.3f} ", s_seen[k].e, s_seen[k].asked, s_seen[k].grew, s_seen[k].count, (double)s_seen[k].at[0], (double)s_seen[k].at[1],
                       (double)s_seen[k].at[2], (double)s_seen[k].from[0], (double)s_seen[k].from[1], (double)s_seen[k].from[2], (double)s_seen[k].range, (double)s_seen[k].screen[0], (double)s_seen[k].screen[1], (double)s_seen[k].cone);
    memset(s_seen, 0, sizeof s_seen);
    if (!at) snprintf(out, room, "nobody asked");
    return 0;
}
