/* run solid: what stands 1 to 14 m high, every 0.25 m of x -80..80, y -35..135: a ray down at each point.
 * bridge\solid.bin: 640 x 680 bytes, 1 where something solid is. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "hellforge_mod.h"
#define DIR "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\"
#define W 640
#define H 680
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    (void)mod;
    uintptr_t exe = (uintptr_t)GetModuleHandleA("helldivers2.exe"), world = 0;
    if (!exe) exe = (uintptr_t)GetModuleHandleA(NULL);
    uint32_t (*worldId)(const void*) = (void*)(exe + 0x79F860);
    uint32_t (*ray)(uint32_t, const void*, const void*, float, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, void*, uint32_t) = (void*)(exe + 0x7F4590);
    if (!hf->code_matches(exe + 0x7F4590, "48 8b c4 f3 0f 11 58 20 89 48 08 55 53 56 57") || hf->read(game + 0x346BFA0, &world, 8) || !world) { snprintf(out, room, "no world"); return -1; }
    uint32_t id = worldId((const void*)world);
    static uint8_t grid[H][W], hits[16 * 44];
    int solid = 0;
    memset(grid, 0, sizeof grid);
    for (int j = 0; j < H; j++)
    {
        float y = -35 + (j + 0.5f) * 0.25f;
        for (int i = 0; i < W; i++)
        {
            float x = -80 + (i + 0.5f) * 0.25f, from[3] = {x, y, 14}, down[3] = {0, 0, -1};
            memset(hits, 0, sizeof hits);
            uint32_t n = ray(id, from, down, 13.0f, 2, 1, 0, 0x80000009u, 0, hits, 16);
            for (uint32_t k = 0; k < n && k < 16; k++) { uint32_t u; memcpy(&u, hits + 44u * k + 28, 4); if (u) { grid[j][i] = 1; solid++; break; } }
        }
    }
    FILE* f = fopen(DIR "solid.bin", "wb");
    if (f) { fwrite(grid, 1, sizeof grid, f); fclose(f); }
    snprintf(out, room, "%d of %d points under something 1 to 14 m high", solid, W * H);
    return 0;
}
