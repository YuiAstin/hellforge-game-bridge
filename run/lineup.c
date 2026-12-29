/* run lineup: game units stood up to look at. bridge\lineup.txt, a line each: "<unit> <package> <x> <y> <degrees>". Every call asks for
 * the packages not in yet and puts up what has come and is not standing (its place is written to lineup-done.txt; empty it for a
 * new mission). With "- <x> <y>" for a line's unit left out. Host or not: only this machine sees them. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "hellforge_mod.h"
#include "hellforge_functions.h"
#define DIR "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\"
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    (void)game;
    HfFn_WorldSpawnUnit spawn = hf_fn_WorldSpawnUnit(mod);
    HfFn_MainWorld world = hf_fn_MainWorld(mod);
    HfFn_CanGetResource can = hf_fn_CanGetResource(mod);
    char line[200], done[8192] = "";
    FILE* f = fopen(DIR "lineup-done.txt", "r");
    if (f) { done[fread(done, 1, sizeof done - 1, f)] = 0; fclose(f); }
    f = fopen(DIR "lineup.txt", "r");
    if (!f || !spawn || !world || !can) { if (f) fclose(f); snprintf(out, room, "no list or calls"); return -1; }
    int len = 0, n = 0;
    while (fgets(line, sizeof line, f))
    {
        unsigned long long unit, pkg;
        float x, y, deg;
        char tag[40];
        if (sscanf(line, "%llx %llx %f %f %f", &unit, &pkg, &x, &y, &deg) != 5) continue;
        snprintf(tag, sizeof tag, "#%d;", ++n);
        if (strstr(done, tag)) continue;
        uint64_t res = unit, none = 0;
        int r = pkg ? hf->load_package(mod, pkg) : HF_PACKAGE_RESIDENT, in = can(UINT64_C(0xE0A48D0BE9A7453F), res) & 1;
        if (r != HF_PACKAGE_RESIDENT || !in) { len += snprintf(out + len, len < room ? room - len : 0, "%d: package %d unit %d; ", n, r, in); if (len > room - 40) break; continue; }
        float a = deg * 0.01745329f, c = cosf(a), s = sinf(a), pose[16] = {c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, x, y, 0, 1};
        void* u = spawn(world(), &res, &none, pose, 0, 0, 1, 0);
        len += snprintf(out + len, len < room ? room - len : 0, "%d %s; ", n, u ? "up" : "refused"); if (len > room - 40) break;
        if (u) strcat(done, tag);
    }
    fclose(f);
    f = fopen(DIR "lineup-done.txt", "w");
    if (f) { fputs(done, f); fclose(f); }
    return 0;
}
