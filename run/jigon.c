/* run jigon: an experiment, jigseaf done right: the bone is also named in the list of active jiggle bones of every state (+0x88 count, +0x8C offset). jigon.txt: <bone> <cone rad> <length m> <stiffness> <damping>. One jiggle bone is added, in place, to the SEAF trooper's animation set (which has none):
 * the left forearm, with the Helldiver data pad's numbers and a wide cone. Troopers made afterwards would show it.
 * For a test session only (build 25480438). */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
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
    if (*(uint32_t*)(set + 0x44)) { snprintf(out, room, "it has %u already (table +0x%x)", *(uint32_t*)(set + 0x44), *(uint32_t*)(set + 0x48)); return 1; }
    uint8_t* at = NULL;
    MEMORY_BASIC_INFORMATION mi;
    for (uintptr_t a = (uintptr_t)set + 0x100000; a < (uintptr_t)set + 0xF0000000ull && VirtualQuery((void*)a, &mi, sizeof mi) == sizeof mi; a = (uintptr_t)mi.BaseAddress + mi.RegionSize)
    {
        if (mi.State != MEM_FREE || mi.RegionSize < 0x20000) continue;
        uintptr_t want = ((uintptr_t)mi.BaseAddress + 0xFFFF) & ~(uintptr_t)0xFFFF;
        if (want + 0x10000 > (uintptr_t)mi.BaseAddress + mi.RegionSize) continue;
        at = VirtualAlloc((void*)want, 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (at) break;
    }
    if (!at) { snprintf(out, room, "no room within reach of the set"); return -4; }
    int bone = 28;
    float f[9] = {0.5f, -9.8f, 0, 0, 0.8f, 0, 0, 0, 0};
    FILE* t = fopen("Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\jigon.txt", "r");
    if (t) { if (fscanf(t, "%d %f %f %f %f", &bone, &f[4], &f[0], &f[2], &f[3]) < 1) bone = 28; fclose(t); }
    *(uint32_t*)at = (uint32_t)bone;
    memcpy(at + 4, f, sizeof f);
    *(uint64_t*)(at + 0x28) = 0x1157A0C0FFEE0001ull;
    *(uint32_t*)(at + 0x30) = 2;
    *(uint32_t*)(at + 0x34) = 0;
    *(uint32_t*)(at + 0x40) = 0;   /* the list: bone 0 of the table */
    uint8_t* list = set + *(uint32_t*)(set + 8);
    uint32_t layers = *(uint32_t*)(set + 4), states = 0, had = 0;
    if (layers > 64) { snprintf(out, room, "not the layout: %u layers", layers); return -5; }
    for (uint32_t l = 0; l < layers; l++)
    {
        uint8_t* layer = list + ((uint32_t*)list)[1 + l];
        uint32_t n = ((uint32_t*)layer)[2];
        if (*(uint32_t*)layer != 300 || n > 4096) { snprintf(out, room, "layer %u is not one (%u, %u states)", l, *(uint32_t*)layer, n); return -6; }
        for (uint32_t k = 0; k < n; k++)
        {
            uint8_t* state = layer + ((uint32_t*)layer)[3 + k];
            DWORD was;
            if (*(uint32_t*)(state + 0x88)) { had++; continue; }
            VirtualProtect(state + 0x88, 8, PAGE_READWRITE, &was);
            *(uint32_t*)(state + 0x8C) = (uint32_t)(at + 0x40 - state);
            *(uint32_t*)(state + 0x88) = 1;
            states++;
        }
    }
    DWORD old = 0;
    VirtualProtect(set, 0x1000, PAGE_READWRITE, &old);
    *(uint32_t*)(set + 0x48) = (uint32_t)(at - set);
    *(uint32_t*)(set + 0x44) = 1;
    snprintf(out, room, "one jiggle bone on bone %d, in %u states of %u layers (%u had a list)", bone, states, layers, had);
    return 0;
}
