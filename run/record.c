/* run record: records the game's own sound (only this process's: WASAPI process loopback) to a wav, on a thread of its own, with what
 * bridge\record.txt says: seconds (to 300), then the path. It returns at once; the file is there when the time is up.
 * A thread, not a program: HellForge lets the game start none. It keeps this snippet loaded until the game closes. */
#define COBJMACROS
#include <initguid.h>
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hellforge_mod.h"
#define FILE_IN "Z:\\HD2HF\\HellForge\\userdata\\environment\\Local\\HellForgeMods\\bridge\\record.txt"
static unsigned s_secs;
static char s_path[300];
static volatile LONG s_busy;
static HANDLE s_done;
typedef struct { int type; DWORD pid; int mode; } Loopback;
typedef HRESULT (WINAPI *ActivateFn)(LPCWSTR, REFIID, PROPVARIANT*, IActivateAudioInterfaceCompletionHandler*, IActivateAudioInterfaceAsyncOperation**);
static HRESULT STDMETHODCALLTYPE Query(IActivateAudioInterfaceCompletionHandler* t, REFIID r, void** o) { (void)r; *o = t; return S_OK; }
static ULONG STDMETHODCALLTYPE Count(IActivateAudioInterfaceCompletionHandler* t) { (void)t; return 1; }
static HRESULT STDMETHODCALLTYPE Done(IActivateAudioInterfaceCompletionHandler* t, IActivateAudioInterfaceAsyncOperation* op) { (void)t; (void)op; SetEvent(s_done); return S_OK; }
static IActivateAudioInterfaceCompletionHandlerVtbl s_calls = {Query, Count, Count, Done};
static IActivateAudioInterfaceCompletionHandler s_handler = {&s_calls};
static void Write(const short* b, size_t frames)
{
    FILE* f = fopen(s_path, "wb");
    DWORD bytes = (DWORD)frames * 4, head[11] = {0x46464952, bytes + 36, 0x45564157, 0x20746D66, 16, 0x00020001, 48000, 192000, 0x00100004, 0x61746164, bytes};
    if (!f) return;
    fwrite(head, 4, 11, f); fwrite(b, 4, frames, f); fclose(f);
}
static void Record(void)
{
    Loopback p = {1, GetCurrentProcessId(), 0};
    PROPVARIANT v;
    WAVEFORMATEX form = {1, 2, 48000, 192000, 4, 16, 0};
    IActivateAudioInterfaceAsyncOperation* op = NULL;
    IUnknown* u = NULL;
    IAudioCaptureClient* cap = NULL;
    HMODULE m = LoadLibraryA("mmdevapi.dll");
    ActivateFn act = m ? (ActivateFn)(void*)GetProcAddress(m, "ActivateAudioInterfaceAsync") : NULL;
    HRESULT r = E_FAIL;
    memset(&v, 0, sizeof v); v.vt = VT_BLOB; v.blob.cbSize = sizeof p; v.blob.pBlobData = (BYTE*)&p;
    if (!act || act(L"VAD\\Process_Loopback", &IID_IAudioClient, &v, &s_handler, &op)) return;
    WaitForSingleObject(s_done, 5000);
    IActivateAudioInterfaceAsyncOperation_GetActivateResult(op, &r, &u);
    IAudioClient* a = (IAudioClient*)u;
    if (r || !a || IAudioClient_Initialize(a, AUDCLNT_SHAREMODE_SHARED, 0x00020000, 2000000, 0, &form, NULL) || IAudioClient_GetService(a, &IID_IAudioCaptureClient, (void**)&cap)) return;
    size_t room = (size_t)s_secs * 48000, n = 0;
    short* b = calloc(room, 4);
    if (!b) return;
    IAudioClient_Start(a);
    for (ULONGLONG end = GetTickCount64() + 1000ull * s_secs; GetTickCount64() < end;)
    {
        UINT32 k = 0, got; BYTE* d; DWORD flags;
        IAudioCaptureClient_GetNextPacketSize(cap, &k);
        if (!k) { Sleep(5); continue; }
        if (IAudioCaptureClient_GetBuffer(cap, &d, &got, &flags, NULL, NULL)) break;
        for (UINT32 i = 0; i < got && n < room; i++, n++) if (!(flags & 2)) memcpy(b + 2 * n, d + 4 * i, 4);
        IAudioCaptureClient_ReleaseBuffer(cap, got);
    }
    IAudioClient_Stop(a);
    Write(b, n);
    free(b);
}
static DWORD WINAPI Run(void* x) { (void)x; CoInitializeEx(NULL, COINIT_MULTITHREADED); Record(); CoUninitialize(); InterlockedExchange(&s_busy, 0); return 0; }
__declspec(dllexport) int bridge_run(const HfApi* hf, HfMod* mod, uintptr_t game, char* out, int room)
{
    HMODULE me;
    (void)hf; (void)mod; (void)game;
    if (InterlockedExchange(&s_busy, 1)) { snprintf(out, room, "still recording"); return -1; }
    FILE* f = fopen(FILE_IN, "r");
    int n = f ? fscanf(f, "%u %299[^\r\n]", &s_secs, s_path) : 0;
    if (f) fclose(f);
    if (n != 2 || !s_secs || s_secs > 300) { s_busy = 0; snprintf(out, room, "record.txt: seconds (to 300) and a path"); return -1; }
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (const char*)&s_busy, &me);
    if (!s_done) s_done = CreateEventA(NULL, 0, 0, NULL);
    HANDLE t = CreateThread(NULL, 0, Run, NULL, 0, NULL);
    if (t) CloseHandle(t);
    snprintf(out, room, "recording %u s to %s", s_secs, s_path);
    return 0;
}
