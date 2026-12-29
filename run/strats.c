/* run strats: the extraction kinds' settings rows, and every beacon the stratagem manager holds. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hellforge_mod.h"
#define FILE_OUT "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\strats.txt"
static const HfApi* hf;
static uintptr_t P(uintptr_t a) { uintptr_t v = 0; return a && !hf->read(a, &v, 8) ? v : 0; }
static uint32_t U(uintptr_t a) { uint32_t v = 0; return a && !hf->read(a, &v, 4) ? v : 0; }
static void Dump(FILE* f, uintptr_t a, int n)
{
    for (int k = 0; k < n; k += 4)
    {
        uint32_t u = U(a + k); float v; memcpy(&v, &u, 4);
        if (!(k & 31)) fprintf(f, "\n  +%03x", k);
        if ((v > 0.001f && v < 100000.f) || (v < -0.001f && v > -100000.f)) fprintf(f, " %g", (double)v); else fprintf(f, " %x", u);
    }
    fprintf(f, "\n");
}
__declspec(dllexport) int bridge_run(const HfApi* api, HfMod* mod, uintptr_t game, char* out, int room)
{
    (void)mod; hf = api;
    static const int types[] = {7, 36, 40, 98, 111, 148};
    uintptr_t list = P(game + 0x3326E68), manager = 0, squad = P(game + 0x347CE50);
    uint32_t count = U(list + 0x5B98);
    for (uint32_t i = 0; list && i < count && i < 4096 && !manager; i++)
        if (U(list + 0x5BA0 + i * 16 + 8) == 0x8F) manager = P(list + 0x5BA0 + i * 16);
    FILE* f = fopen(FILE_OUT, "w");
    if (!f || !manager) { if (f) fclose(f); snprintf(out, room, "no manager or file"); return -1; }
    for (int i = 0; i < 6; i++) { uintptr_t r = P(game + 0x37CB600 + (uintptr_t)types[i] * 8); fprintf(f, "row %d at %p", types[i], (void*)r); if (r) Dump(f, r, 0x140); }
    uint32_t held = U(squad + 0x38 + 0x788);
    fprintf(f, "held %u:", held); for (uint32_t i = 0; i < held && i < 32; i++) { fprintf(f, "\n slot %u", i); Dump(f, squad + 0x38 + 0x188 + i * 0x30, 0x30); }
    fprintf(f, "manager"); Dump(f, manager, 0x100);
    uint32_t n = U(manager + 0x10), m = U(manager + 0x14);
    for (uint32_t i = 0; i < 8; i++) { fprintf(f, "element %u", i); Dump(f, P(manager + 0x78) + i * 0x40, 0x40); }
    fclose(f);
    snprintf(out, room, "manager counts %u %u, held %u", n, m, held);
    return 0;
}
