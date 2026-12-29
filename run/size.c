/* run size: a unit's solid shape. bridge\size.txt holds its resource; it is put at (120, -120), measured with rays, left there.
 * To bridge\size-<resource>.txt: the top's height every 0.4 m, 48 x 48 m round it. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "hellforge_mod.h"
#include "hellforge_functions.h"
#define R 60
#define DIR "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\"
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    unsigned long long name = 0;
    FILE* f = fopen(DIR "size.txt", "r");
    if (!f || fscanf(f, "%llx", &name) != 1) { if (f) fclose(f); snprintf(out, room, "no size.txt"); return -1; }
    fclose(f);
    uint64_t res = name, none = 0;
    uintptr_t exe = (uintptr_t)GetModuleHandleA("helldivers2.exe"), world = 0;
    if (!exe) exe = (uintptr_t)GetModuleHandleA(NULL);
    uint32_t (*worldId)(const void*) = (void*)(exe + 0x79F860);
    uint32_t (*ray)(uint32_t, const void*, const void*, float, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, void*, uint32_t) = (void*)(exe + 0x7F4590);
    HfFn_WorldSpawnUnit spawn = hf_fn_WorldSpawnUnit(mod);
    HfFn_MainWorld main = hf_fn_MainWorld(mod);
    HfFn_CanGetResource can = hf_fn_CanGetResource(mod);
    if (!hf->code_matches(exe + 0x7F4590, "48 8b c4 f3 0f 11 58 20 89 48 08 55 53 56 57") || !spawn || !main || !can || hf->read(game + 0x346BFA0, &world, 8) || !world) { snprintf(out, room, "calls missing"); return -1; }
    if (!(can(UINT64_C(0xE0A48D0BE9A7453F), res) & 1)) { snprintf(out, room, "not loaded here"); return -1; }
    static uint64_t placed; static uint32_t handle;
    float o[3] = {120, -120, 0}, pose[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, o[0], o[1], o[2], 1};
    if (placed != res) { void* u = spawn(main(), &res, &none, pose, 0, 0, 1, 0); if (!u || hf->read((uintptr_t)u + 8, &handle, 4)) { snprintf(out, room, "not placed"); return -1; } placed = res; }
    uint32_t id = worldId((const void*)world);
    char path[300];
    snprintf(path, sizeof path, DIR "size-%016llx.txt", name);
    f = fopen(path, "w");
    float lo[3] = {99, 99, 99}, hi[3] = {-99, -99, -99};
    static uint8_t hits[32 * 44];
    for (int j = R; f && j >= -R; j--)
    {
        for (int i = -R; i <= R; i++)
        {
            float x = i * 0.4f, y = j * 0.4f, from[3] = {o[0] + x, o[1] + y, 40}, down[3] = {0, 0, -1}, top = 0;
            memset(hits, 0, sizeof hits);
            uint32_t n = ray(id, from, down, 60, 2, 1, 0, 0x80000009u, 0, hits, 32);
            for (uint32_t k = 0; k < n && k < 32; k++) { float d; uint32_t u; memcpy(&d, hits + 44u * k + 24, 4); memcpy(&u, hits + 44u * k + 28, 4); if (u && 40 - d > top) top = 40 - d; }
            if (top > 0.3f) { if (x < lo[0]) lo[0] = x; if (x > hi[0]) hi[0] = x; if (y < lo[1]) lo[1] = y; if (y > hi[1]) hi[1] = y; if (top > hi[2]) hi[2] = top; }
            fprintf(f, "%.1f ", (double)top);
        }
        fprintf(f, "\n");
    }
    if (f) fclose(f);
    snprintf(out, room, "unit %08x: x %.2f..%.2f y %.2f..%.2f, %.2f high", handle, (double)lo[0], (double)hi[0], (double)lo[1], (double)hi[1], (double)hi[2]);
    return 0;
}
