/* run camera: a camera of our own, through the game's own camera queue (build 25480438). Local to this machine.
 * bridge\camera.txt, one line; the shot then stays until `back`, no code runs meanwhile:
 *   state                              what the queue holds (changes nothing)
 *   look <x y z> <tx ty tz> <fov> <s>  from a place, at a place; fov in degrees (0 the present one); s: blend, 0 a cut
 *   glide <vx vy vz>                   our shot starts to move, m/s, its direction kept (after its blend is over)
 *   back <s>                           the game's own follow camera of the local Helldiver again, over s seconds */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hellforge_mod.h"
#define FILE_IN "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\camera.txt"
#define CAMERA 0x346D560u    /* game.dll: -> the camera system; +0x0C its pose (rows right, forward, up, position), +0x1F8 tail, +0x1FC head, */
#define SHOT 0xE8u           /* +0x200 32 records: +0 u16 kind, +0xA4 easing, +0xA8 seconds, +0xAC elapsed, +0xB8 place, +0xC4 fov, +0xC8 rotation */
#define GAME 0x3326340u
#define MARK 0x43495559u     /* ours, in a field (+0x60) that kinds 0 and 1 do not use */
typedef uint8_t* (*PushFixed)(void* cam, const float* at, const float* q, int32_t easing, float seconds, float fov);
typedef void (*PushFollow)(void* unused, uint8_t force);
typedef void (*Freeze)(void* cam, uint8_t* record);
typedef float* (*ToQuaternion)(float* q, const float* pose);
static const struct { uint32_t at; const char* bytes; } kCode[] = {
    {0x127D1F0, "48 89 5c 24 08 48 89 6c 24 10 48 89 74 24 18 48 89 7c 24 20 41 56 48 81 ec 30 01 00 00 49 8b f8"},
    {0x1296250, "48 89 5c 24 10 48 89 74 24 20 48 89 4c 24 08 57 48 83 ec 20 48 8b 05"},
    {0x173A120, "48 8b c4 48 89 58 20 57 48 81 ec c0 00 00 00 0f 29 70 e8 0f 29 78 d8"},
    {0x12771D0, "48 89 5c 24 08 57 48 83 ec 30 66 83 3a 00"},
    {0x1279190, "40 55 53 41 55 48 8d ac 24 00 ff ff ff 48 81 ec 00 02 00 00"}};
static uint8_t* Newest(uint8_t* cam)
{
    uint32_t tail, head;
    memcpy(&tail, cam + 0x1F8, 4); memcpy(&head, cam + 0x1FC, 4);
    return tail < 32 && head < 32 && tail != head ? cam + 0x200 + ((head + 31) & 31) * (size_t)SHOT : NULL;
}
static uint32_t U(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
static float F(const uint8_t* p) { float v; memcpy(&v, p, 4); return v; }
static void Put(uint8_t* p, float v) { memcpy(p, &v, 4); }
static void Cut(uintptr_t game)   /* what the game sets at each hard cut of its own */
{
    uint8_t* g = *(uint8_t**)(game + GAME);
    if (g) { *(uint32_t*)(g + 0x10C4) = 1; g[0x78AC014] = 1; }
}
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    (void)mod;
    char line[256] = "", word[16] = "";
    float v[8] = {0};
    for (unsigned i = 0; i < sizeof kCode / sizeof kCode[0]; i++)
        if (!hf->code_matches(game + kCode[i].at, kCode[i].bytes)) { snprintf(out, room, "game.dll+0x%X is not the reviewed code", kCode[i].at); return -1; }
    FILE* f = fopen(FILE_IN, "r");
    if (f) { if (!fgets(line, sizeof line, f)) line[0] = 0; fclose(f); }
    int n = sscanf(line, "%15s %f %f %f %f %f %f %f %f", word, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7) - 1;
    for (int i = 0; i < 8; i++) if (!isfinite(v[i]) || fabsf(v[i]) > 5000) { snprintf(out, room, "a number is out of range"); return -1; }
    uint8_t* cam = *(uint8_t**)(game + CAMERA);
    uint8_t* top = cam ? Newest(cam) : NULL;
    if (!top) { snprintf(out, room, "no camera in the queue: not in a mission or on the ship"); return -1; }
    int ours = U(top + 0x60) == MARK && *(uint16_t*)top <= 1;
    if (!strcmp(word, "look") && n == 8)
    {
        float d[3] = {v[3] - v[0], v[4] - v[1], v[5] - v[2]}, l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), h, pose[16] = {0}, q[4];
        for (int i = 0; i < 3; i++) d[i] /= l > 0.01f ? l : 1;
        h = sqrtf(d[0] * d[0] + d[1] * d[1]);
        if (l < 0.01f || h < 0.01f || v[7] < 0 || v[7] > 10 || v[6] < 0 || v[6] > 120) { snprintf(out, room, "straight up or down, no distance, or fov/blend out of range"); return -1; }
        float m[16] = {d[1] / h, -d[0] / h, 0, 0, d[0], d[1], d[2], 0, -d[0] * d[2] / h, -d[1] * d[2] / h, h, 0, v[0], v[1], v[2], 1};
        memcpy(pose, m, sizeof pose);
        ((ToQuaternion)(game + 0x173A120))(q, pose);
        /* the follow camera pushes itself again when aiming changes, over ours while it blends in: stop it first, as the game does */
        if (*(uint16_t*)top == 4 || *(uint16_t*)top == 6) ((Freeze)(game + 0x12771D0))(cam, top);
        uint8_t* r = ((PushFixed)(game + 0x127D1F0))(cam, v, q, v[7] > 0 ? 7 : 0, v[7], v[6]);
        *(uint32_t*)(r + 0x60) = MARK;
        if (v[7] <= 0) Cut(game);
    }
    else if (!strcmp(word, "glide") && n == 3)
    {
        if (!ours || F(top + 0xAC) < F(top + 0xA8)) { snprintf(out, room, "no shot of ours, or its blend is not over"); return -1; }
        memcpy(top + 4, top + 0xB8, 12);      /* kind 1: its place, fov, speed; it keeps the view's direction */
        memcpy(top + 0x10, top + 0xC4, 4);
        for (int i = 0; i < 3; i++) Put(top + 0x14 + 4 * i, v[i]);
        *(uint16_t*)top = 1;
    }
    else if (!strcmp(word, "back"))
    {
        if (!ours) { snprintf(out, room, "the newest camera is not ours (kind %u): left alone", *(uint16_t*)top); return 0; }
        ((PushFollow)(game + 0x1296250))(NULL, 1);
        uint8_t* r = Newest(cam);
        if (!r || r == top) { snprintf(out, room, "no local Helldiver to go back to: our shot stays"); return -1; }
        *(uint32_t*)(r + 0xA4) = v[0] > 0 ? 7 : 0; Put(r + 0xA8, v[0] > 0 ? v[0] : 0); memset(r + 0xAC, 0, 9);
        if (v[0] <= 0) Cut(game);
    }
    else if (strcmp(word, "state")) { snprintf(out, room, "camera.txt: state | look x y z tx ty tz fov s | glide vx vy vz | back s"); return -1; }
    top = Newest(cam);
    int len = snprintf(out, room, "view at %.2f %.2f %.2f looking %.2f %.2f %.2f;", F(cam + 0x3C), F(cam + 0x40), F(cam + 0x44), F(cam + 0x1C), F(cam + 0x20), F(cam + 0x24));
    for (uint32_t i = U(cam + 0x1F8), k = 0; i != U(cam + 0x1FC) && k < 6 && len < room - 90; i = (i + 1) & 31, k++)
    {
        uint8_t* r = cam + 0x200 + i * (size_t)SHOT;
        len += snprintf(out + len, room - len, " [%u kind %u%s ease %u %.2f/%.2f s fov %.1f]", i, *(uint16_t*)r, U(r + 0x60) == MARK ? " ours" : "", U(r + 0xA4), F(r + 0xAC), F(r + 0xA8), F(r + 0xC4) * 57.29578f);
    }
    return 1;
}
