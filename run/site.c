/* run site: on the ship, the missions on offer to bridge\site-rows.txt; in a mission, the ground's height on a grid over the
 * map, what stands on it, and the units, to bridge\site-<seed or n>.bin / .txt */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "hellforge_mod.h"
#define DIR "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\"
static const HfApi* hf;
static uintptr_t P(uintptr_t a) { uintptr_t v = 0; return a && !hf->read(a, &v, 8) ? v : 0; }
static int32_t I(uintptr_t a) { int32_t v = -1; return hf->read(a, &v, 4) ? -1 : v; }
#define N 256
#define STEP 4.0f
__declspec(dllexport) int bridge_run(const HfApi* api, HfMod* mod, uintptr_t game, char* out, int room)
{
    hf = api;
    uintptr_t exe = (uintptr_t)GetModuleHandleA("helldivers2.exe"), war = P(game + 0x347CEE8);
    if (!exe) exe = (uintptr_t)GetModuleHandleA(NULL);
    if (hf->game_state(mod) == HF_STATE_SHIP)
    {
        FILE* f = fopen(DIR "site-rows.txt", "w");
        int n = I(war + 0xFFC08);
        for (int i = 0; f && i < n && i < 256; i++)
        {
            uintptr_t r = war + 0xF9A10 + (uintptr_t)i * 0x4C;
            fprintf(f, "place %d difficulty %d type %d seed %08x |", I(r + 0x2C), I(r + 0x3C), I(r + 0x30), (unsigned)I(r + 0x34));
            for (int k = 0; k < 0x4C; k += 4) fprintf(f, " %x", (unsigned)I(r + k));
            fprintf(f, "\n");
        }
        if (f) fclose(f);
        snprintf(out, room, "%d missions written", n);
        return 0;
    }
    uint32_t (*worldId)(const void*) = (void*)(exe + 0x79F860);
    uint32_t (*ray)(uint32_t, const void*, const void*, float, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, void*, uint32_t) = (void*)(exe + 0x7F4590);
    if (!hf->code_matches(exe + 0x79F860, "33 c0 4c 8d 05 c7 b2 01 02 0f 1f 80 00 00 00 00 49 39 0c c0 74 0c ff c0 83 f8 04 75 f3") || !hf->code_matches(exe + 0x7F4590, "48 8b c4 f3 0f 11 58 20 89 48 08 55 53 56 57 41 54 41 55 41 56 41 57 48"))
    { snprintf(out, room, "ray code differs"); return -1; }
    uintptr_t world = P(game + 0x346BFA0);
    uint32_t id = world ? worldId((const void*)world) : 9;
    if (id >= 4) { snprintf(out, room, "no world"); return -1; }
    static float h[N][N][2];      /* the ground's height, and how high what stands there reaches over it */
    static uint8_t hits[64 * 44];
    int ground = 0, blocked = 0;
    DWORD t = GetTickCount();
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++)
    {
        float from[3] = {(x - N / 2 + 0.5f) * STEP, (y - N / 2 + 0.5f) * STEP, 300}, down[3] = {0, 0, -1}, g = NAN, top = 0;
        memset(hits, 0, sizeof hits);
        uint32_t n = ray(id, from, down, 500, 2, 1, 0, 0x80000009u, 0, hits, 64);
        for (uint32_t i = 0; i < n && i < 64; i++)
        {
            float d; uint32_t u;
            memcpy(&d, hits + 44u * i + 24, 4); memcpy(&u, hits + 44u * i + 28, 4);
            if (!isfinite(d)) continue;
            if (!u) { if (!(g >= 300 - d)) g = 300 - d; }
            else if (300 - d > top || !top) top = 300 - d;
        }
        if (isfinite(g)) { ground++; if (top > g + 0.5f) blocked++; }
        h[y][x][0] = g; h[y][x][1] = top ? top - g : 0;
    }
    char path[MAX_PATH];
    int32_t seed = -1;
    uintptr_t lg = P(game + 0x346BF98);
    snprintf(path, sizeof path, DIR "site.bin");
    FILE* f = fopen(path, "wb");
    if (f) { fwrite(h, 1, sizeof h, f); fclose(f); }
    int len = snprintf(out, room, "%d of %d points on the ground, %d built on, %lu ms; lg %p", ground, N * N, blocked, GetTickCount() - t, (void*)lg);
    if (lg)
    {
        int n = I(lg + 0x11A7170);
        len += snprintf(out + len, room - len, "; extraction places %d:", n);
        for (int i = 0; i < 3; i++) { len += snprintf(out + len, room - len, " ["); for (int k = 0; k < 10; k++) { float v = 0; hf->read(lg + 0x8ABCC0 + (uintptr_t)i * 40 + (uintptr_t)k * 4, &v, 4); len += snprintf(out + len, room - len, "%g ", (double)v); } len += snprintf(out + len, room - len, "]"); }
    }
    (void)seed;
    return 0;
}
