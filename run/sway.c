/* run sway: records where the first 90 nodes of a unit are (bridge\sway-unit.txt: its id in hex), 60 times a second for 1.2 s, to bridge\sway.txt. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "hellforge_mod.h"
#include "hellforge_functions.h"
#define DIR "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\"
#define SAMPLES 72
static float g_p[SAMPLES][90][3];
static HfFn_UnitNodeWorldPosition g_at;
static unsigned long g_unit;
static DWORD WINAPI Record(void* unused)
{
    for (int n = 0; n < SAMPLES; n++, Sleep(16))
        for (int i = 0; i < 90; i++) { const float* p = g_at((uint32_t)g_unit, i); if (p) memcpy(g_p[n][i], p, 12); }
    FILE* f = fopen(DIR "sway.txt", "w");
    for (int n = 0; f && n < SAMPLES; n++)
        for (int i = 0; i < 90; i++) fprintf(f, "%.3f %.3f %.3f%s", (double)g_p[n][i][0], (double)g_p[n][i][1], (double)g_p[n][i][2], i < 89 ? " " : "\n");
    if (f) fclose(f);
    return 0;
}
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    HMODULE self;
    FILE* f = fopen(DIR "sway-unit.txt", "r");
    g_at = hf_fn_UnitNodeWorldPosition(mod);
    if (!f || !g_at || fscanf(f, "%lx", &g_unit) != 1) { snprintf(out, room, "no unit"); if (f) fclose(f); return 1; }
    fclose(f);
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (const char*)(void*)Record, &self);
    HANDLE t = CreateThread(NULL, 0, Record, NULL, 0, NULL);
    if (t) CloseHandle(t);
    snprintf(out, room, "recording");
    return 0;
}
