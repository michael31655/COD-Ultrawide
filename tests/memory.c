#include <windows.h>
static void *slot;
#define SLOT_ALLOC (&slot)
static DWORD vars[0x700000];
#define VARS ((BYTE*)vars)
#define VARS_BYTES sizeof vars
void *memset(void *t,int v,size_t c){volatile BYTE*b=t;while(c--)*b++=(BYTE)v;return t;}
static void say(const char *f, ...) { char l[400]; DWORD d; int n; va_list a; va_start(a, f); n = wvsprintfA(l, f, a); va_end(a); l[n++] = '\n'; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), l, n, &d, 0); }
#include "memory.h"
typedef void *(WINAPI *Alloc)(void *, SIZE_T, DWORD, DWORD);
static DWORD WINAPI go(void*x){ (void)x; watch_memory(); return 0; }
void __stdcall start(void){ int i; DWORD c; slot=(void*)GetProcAddress(GetModuleHandleA("kernel32.dll"),"VirtualAlloc"); watch_alloc();
 vars[7]=HUNK_OLD; vars[1000]=(DWORD)((Alloc)slot)(0,HUNK_OLD,MEM_RESERVE,PAGE_READWRITE); vars[1003]=HUNK_OLD;
 CreateThread(0,0,go,0,0,&c); Sleep(600);
 for(i=0;i<200;i++){ if(!((Alloc)slot)(0,0x2000000,MEM_RESERVE,PAGE_READWRITE)) break; Sleep(20);} say("got %d blocks of 32 MB",i); Sleep(5500); ExitProcess(0); }
