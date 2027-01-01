/* run jigset: an experiment. One jiggle bone is added, in place, to the SEAF trooper's animation set (which has none):
 * the left forearm, with the Helldiver data pad's numbers and a wide cone. Troopers made afterwards would show it.
 * For a test session only (build 25480438). */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdio.h>
#include <windows.h>
#include "hellforge_mod.h"
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    uintptr_t exe = (uintptr_t)GetModuleHandleA(NULL);
    uint64_t type = 0xA486D4045106165Cull, name = 0x75F7E96AF7DCD303ull, resolved = 0;
    if (!hf->code_matches(exe + 0x5F2290, "4C 89 44 24 18 48 89 54 24 10 53 55 56 57 41 55 41 56 41 57 48 83 EC 30 44 8B 99 C0 02 00 00 33 F6")) { snprintf(out, room, "another build"); return -1; }
    uintptr_t core = *(uintptr_t*)(exe + 0x1A10208), manager = core ? *(uintptr_t*)(core + 0x3F8) : 0;
    if (!manager || !((uint8_t (*)(uintptr_t, uint64_t*, uint64_t*))(exe + 0x5F2160))(manager, &type, &name)) { snprintf(out, room, "the SEAF set is not loaded"); return -2; }
    uint8_t* set = (uint8_t*)((void* (*)(void*, const uint64_t*, const uint64_t*, uint64_t*))(exe + 0x5F2290))((void*)manager, &type, &name, &resolved);
    if (!set) { snprintf(out, room, "no set"); return -3; }
    if (!*(uint32_t*)(set + 0x48)) { snprintf(out, room, "no table was added"); return 1; }
    int bone = -1; float cone = 0.8f;
    FILE* f = fopen("Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\jigbone.txt", "r");
    if (f) { if (fscanf(f, "%d %f", &bone, &cone) < 1) bone = -1; fclose(f); }
    uint8_t* e = set + *(uint32_t*)(set + 0x48);
    if (bone >= 0 && bone < 88) { *(uint32_t*)e = (uint32_t)bone; *(float*)(e + 0x14) = cone; *(uint32_t*)(set + 0x44) = 1; }
    else *(uint32_t*)(set + 0x44) = 0;
    snprintf(out, room, "count now %u, bone %u, cone %.2f", *(uint32_t*)(set + 0x44), *(uint32_t*)e, (double)*(float*)(e + 0x14));
    return 0;
}
