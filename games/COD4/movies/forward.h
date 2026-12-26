/* Passes every DirectDraw call to the Windows copy, loaded on first use. Each stub jumps there with
   the caller's stack untouched, so the argument lists do not matter. */
static const char *const names[] = {
    "AcquireDDThreadLock",
    "CompleteCreateSysmemSurface",
    "D3DParseUnknownCommand",
    "DDGetAttachedSurfaceLcl",
    "DDInternalLock",
    "DDInternalUnlock",
    "DSoundHelp",
    "DirectDrawCreate",
    "DirectDrawCreateClipper",
    "DirectDrawCreateEx",
    "DirectDrawEnumerateA",
    "DirectDrawEnumerateExA",
    "DirectDrawEnumerateExW",
    "DirectDrawEnumerateW",
    "DllCanUnloadNow",
    "DllGetClassObject",
    "GetDDSurfaceLocal",
    "GetOLEThunkData",
    "GetSurfaceFromDC",
    "RegisterSpecialCase",
    "ReleaseDDThreadLock",
    "SetAppCompatData",
};
static void *volatile found[sizeof names / sizeof *names];

void *__cdecl resolve(int i)
{
    if (!found[i])
    {
        char path[MAX_PATH + 16];
        HMODULE module = 0;
        UINT n = GetSystemDirectoryA(path, MAX_PATH);
        if (n && n < MAX_PATH) { lstrcpyA(path + n, "\\ddraw.dll"); module = LoadLibraryA(path); }
        if (module && module != own) found[i] = (void *)GetProcAddress(module, names[i]);
    }
    return found[i];
}

#define STUB(i, name) __asm__(".text\n.globl _pass_" #name "\n_pass_" #name ":\n" \
    "pushl $" #i "\ncall _resolve\naddl $4, %esp\njmp *%eax\n");
STUB(0, AcquireDDThreadLock)
STUB(1, CompleteCreateSysmemSurface)
STUB(2, D3DParseUnknownCommand)
STUB(3, DDGetAttachedSurfaceLcl)
STUB(4, DDInternalLock)
STUB(5, DDInternalUnlock)
STUB(6, DSoundHelp)
STUB(7, DirectDrawCreate)
STUB(8, DirectDrawCreateClipper)
STUB(9, DirectDrawCreateEx)
STUB(10, DirectDrawEnumerateA)
STUB(11, DirectDrawEnumerateExA)
STUB(12, DirectDrawEnumerateExW)
STUB(13, DirectDrawEnumerateW)
STUB(14, DllCanUnloadNow)
STUB(15, DllGetClassObject)
STUB(16, GetDDSurfaceLocal)
STUB(17, GetOLEThunkData)
STUB(18, GetSurfaceFromDC)
STUB(19, RegisterSpecialCase)
STUB(20, ReleaseDDThreadLock)
STUB(21, SetAppCompatData)
