/* run lockclass: a test: bridge\lockclass.txt: <entity> <class>: its size class (its own health record, +0x28), and the first lock-on weapon's
 * firing mode 1 allowed what its mode 0 is (the P-33's unguided mode locks nothing). Memory only: gone with the game. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hellforge_mod.h"
#define FILE_IN "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\lockclass.txt"
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    unsigned e = 0, cls = 0, was = 99;
    FILE* f = fopen(FILE_IN, "r");
    int k = f ? fscanf(f, "%u %u", &e, &cls) : 0;
    (void)hf; (void)mod;
    if (f) fclose(f);
    if (k != 2 || cls > 3) { snprintf(out, room, "lockclass.txt: entity class"); return -1; }
    uint64_t tags = *(uint64_t*)(game + 0x3326430), list = *(uint64_t*)(tags + 0x30), m = *(uint64_t*)(game + 0x3326BD8);
    for (uint32_t i = 0; i < *(uint32_t*)(tags + 0xC); i++)
    {
        uint64_t h = *(uint64_t*)(list + 8ull * i);
        if (*(uint32_t*)(h + 8) != e) continue;
        uint64_t r = ((uint64_t (*)(uint64_t))(game + 0x507920))(h);
        if (r) { was = *(uint32_t*)(r + 0x28); *(uint32_t*)(r + 0x28) = cls; }
    }
    if (*(uint32_t*)(m + 0x834))
    {
        uint64_t rec = ((uint64_t (*)(uint64_t))(game + 0x506FE0))(**(uint64_t**)(m + 0x858));
        memcpy((void*)(rec + 0x5C), (void*)(rec + 0x50), 8);
        *(uint32_t*)(*(uint64_t*)(m + 0x860) + 0) = 77;   /* read again */
    }
    snprintf(out, room, "class %u -> %u", was, cls);
    return 0;
}
