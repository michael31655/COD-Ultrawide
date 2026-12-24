/* Passes every XInput call to the Windows copy. Loaded on first use, never in DllEntry.
   Each wrapper has its real argument list, so the stack stays right even without Windows' copy. */
static HMODULE own;
static HMODULE volatile windows_xinput;

static FARPROC find(const char *name)
{
    HMODULE module = windows_xinput;
    if (!module)
    {
        char path[MAX_PATH + 16];
        UINT n = GetSystemDirectoryA(path, MAX_PATH);
        if (!n || n >= MAX_PATH) return 0;
        lstrcpyA(path + n, "\\xinput1_3.dll");
        module = LoadLibraryA(path);
        if (!module || module == own) return 0;
        windows_xinput = module; /* loading twice gives the same handle */
    }
    return GetProcAddress(module, name);
}

/* What the call returns when Windows has no copy. */
#define NO_CONTROLLER 1167 /* ERROR_DEVICE_NOT_CONNECTED */

#define PASS(type, symbol, lookup, params, args, otherwise)      \
    type WINAPI symbol params                                    \
    {                                                            \
        static type (WINAPI * volatile real) params;             \
        if (!real)                                               \
        {                                                        \
            FARPROC p = find(lookup);                            \
            if (!p) { otherwise; }                               \
            real = (void *)p;                                    \
        }                                                        \
        return real args;                                        \
    }
#define ORDINAL(n) ((const char *)(n))

PASS(DWORD, XInputSetState, "XInputSetState", (DWORD i, void *v), (i, v), return NO_CONTROLLER)
PASS(DWORD, XInputGetCapabilities, "XInputGetCapabilities", (DWORD i, DWORD f, void *c), (i, f, c), return NO_CONTROLLER)
PASS(void, XInputEnable, "XInputEnable", (BOOL on), (on), return)
PASS(DWORD, XInputGetDSoundAudioDeviceGuids, "XInputGetDSoundAudioDeviceGuids", (DWORD i, GUID *r, GUID *c), (i, r, c), return NO_CONTROLLER)
PASS(DWORD, XInputGetBatteryInformation, "XInputGetBatteryInformation", (DWORD i, BYTE t, void *b), (i, t, b), return NO_CONTROLLER)
PASS(DWORD, XInputGetKeystroke, "XInputGetKeystroke", (DWORD i, DWORD r, void *k), (i, r, k), return NO_CONTROLLER)
PASS(DWORD, Unnamed100, ORDINAL(100), (DWORD i, void *s), (i, s), return NO_CONTROLLER)
PASS(DWORD, Unnamed101, ORDINAL(101), (DWORD i, DWORD f, void *p), (i, f, p), return ERROR_NOT_SUPPORTED)
PASS(DWORD, Unnamed102, ORDINAL(102), (DWORD i), (i), return ERROR_NOT_SUPPORTED)
PASS(DWORD, Unnamed103, ORDINAL(103), (DWORD i), (i), return ERROR_NOT_SUPPORTED)
PASS(DWORD, pass_get_state, "XInputGetState", (DWORD i, void *s), (i, s), return NO_CONTROLLER)
