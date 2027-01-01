/* run hold: asks for the packages of the items in hold.txt (entity resources as hex), so that `foe` can spawn them; run it again until each says 'resident'. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hellforge_mod.h"
#define FILE_IN "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\hold.txt"
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    unsigned long long res;
    int at = 0;
    FILE* f = fopen(FILE_IN, "r");
    (void)game;
    if (!f) { snprintf(out, room, "no %s", FILE_IN); return 1; }
    while (fscanf(f, "%llx", &res) == 1 && at < room - 120)
    {
        uint32_t stride = 0;
        uint64_t pkg = 0;
        uintptr_t r = hf->component_record("LoadoutPackageComponentData", res, &stride);
        if (r) memcpy(&pkg, (void*)(r + 8), 8);
        int s = pkg && pkg != ~0ull ? hf->load_package(mod, pkg) : -1;
        at += snprintf(out + at, room - at, "%016llx: package %016llx %s; ", res, (unsigned long long)pkg, s == HF_PACKAGE_RESIDENT ? "resident" : s == HF_PACKAGE_LOADING ? "loading" : s < 0 ? "none" : "refused");
    }
    fclose(f);
    return 0;
}
