/* run jigsee: how a bone sits in its parent on some entities. bridge\jigsee.txt: "<bone> <parent> <entity> <entity> ..." */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <windows.h>
#include "hellforge_mod.h"
static uint32_t Name(const char* s)
{
    const uint64_t m = 0xC6A4A7935BD1E995ull; size_t n = strlen(s); uint64_t h = n * m, k;
    for (; n >= 8; n -= 8, s += 8) { memcpy(&k, s, 8); k *= m; k ^= k >> 47; k *= m; h ^= k; h *= m; }
    if (n) { k = 0; memcpy(&k, s, n); h ^= k; h *= m; }
    h ^= h >> 47; h *= m; return (uint32_t)((h ^ (h >> 47)) >> 32);
}
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    uintptr_t exe = (uintptr_t)GetModuleHandleA(NULL);
    uint8_t* (*desc)(uint32_t) = (uint8_t* (*)(uint32_t))hf->function(mod, "EntityDescriptor");
    uint32_t (*node)(uint32_t, uint32_t) = (uint32_t (*)(uint32_t, uint32_t))(exe + 0x1FE5E0);
    uint32_t (*has)(uint32_t, uint32_t) = (uint32_t (*)(uint32_t, uint32_t))(exe + 0x1FE590);
    const float* (*pose)(uint32_t, int32_t) = (const float* (*)(uint32_t, int32_t))(exe + 0x1FD220);
    uint32_t who[12] = {0};
    char bone[48] = "", parent[48] = "";
    int len = 0, count = 0;
    FILE* f = fopen("Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\jigsee.txt", "r");
    if (!f || fscanf(f, "%47s %47s", bone, parent) != 2) { snprintf(out, room, "no jigsee.txt"); return -2; }
    while (count < 12 && fscanf(f, "%u", &who[count]) == 1) count++;
    fclose(f);
    if (!desc || !hf->code_matches(exe + 0x1FD220, "40 53 48 83 EC 20 48 63 DA E8")) { snprintf(out, room, "calls not found"); return -1; }
    for (int i = 0; i < count; i++)
    {
        uint8_t* d = desc(who[i]);
        if (!d || *(uint32_t*)(d + 8) != who[i]) { len += snprintf(out + len, room - len, "%u: gone; ", who[i]); continue; }
        uint32_t unit = *(uint32_t*)(d + 12);
        if (!(has(unit, Name(bone)) & 1) || !(has(unit, Name(parent)) & 1)) { len += snprintf(out + len, room - len, "%u: no such bone; ", who[i]); continue; }
        float b[16], p[16];
        memcpy(b, pose(unit, (int32_t)node(unit, Name(bone))), 64);
        memcpy(p, pose(unit, (int32_t)node(unit, Name(parent))), 64);
        len += snprintf(out + len, room - len, "%u: %.3f %.3f %.3f; ", who[i],
                        (double)(b[0] * p[0] + b[1] * p[1] + b[2] * p[2]), (double)(b[4] * p[4] + b[5] * p[5] + b[6] * p[6]), (double)(b[8] * p[8] + b[9] * p[9] + b[10] * p[10]));
    }
    return 0;
}
