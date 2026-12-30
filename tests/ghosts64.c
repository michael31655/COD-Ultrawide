#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#pragma pack(push, 1)
typedef struct { char *name; DWORD flags; BYTE kind, modified; WORD gap; union { DWORD i[4]; float f[4]; char *t; } now, waiting, own; float least, most; } Setting;
#pragma pack(pop)
typedef struct { char *name; int len, kind; BYTE *text; } Layout;
static BYTE *const base = (BYTE *)0x140000000;
static const DWORD samples[5] = { 0x080000, 0x100000, 0x250000, 0x400000, 0x600000 };
static int failed; static Setting *cg, *ui; static Layout *pages; static BYTE *stock[2], *want[2]; static long stock_size[2], want_size[2];
static void ok(int good, const char *what) { printf("%s %s\n", good ? "PASS" : "FAIL", what); if (!good) failed++; }
static void *take(SIZE_T n) { return VirtualAlloc(0, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); }
static BYTE *whole(const char *n, long *size) { FILE *f = fopen(n, "rb"); BYTE *b; if (!f) { printf("no %s\n", n); exit(2); } fseek(f, 0, 2); *size = ftell(f); rewind(f); b = malloc(*size); *size = (long)fread(b, 1, *size, f); fclose(f); return b; }
static void both(Setting *s, float v) { s->now.f[0] = s->waiting.f[0] = v; }
static void text(const char *t) { char *n = strcpy(take(64), t); ui->now.t = ui->waiting.t = n; }
static int near_(float a, float b) { return fabsf(a - b) < 0.0005f; }
static int is(int n) { char t[32]; sprintf(t, "%g", cg->now.f[0]); return near_(cg->now.f[0], (float)n) && near_(cg->waiting.f[0], (float)n) && atoi(t) == n && !strchr(t, '.'); }
static int kept(void) { char t[16] = ""; FILE *f = fopen("COD-Ultrawide-FOV-2013.txt", "rb"); if (f) { fread(t, 1, 15, f); fclose(f); } return atoi(t); }
static int same(int i) { return pages[i * 3].len == want_size[i] && pages[i * 3].kind == 2 && !memcmp(pages[i * 3].text, want[i], want_size[i]); }
static void page(int i) { pages[i * 3].name = strcpy(take(64), i ? "ui/lui/sp_hud/ingameadvancedvideo.lua" : "ui/lui/advancedvideo.lua"); pages[i * 3].kind = 2; pages[i * 3].text = memcpy(take(stock_size[i]), stock[i], stock_size[i]); pages[i * 3].len = stock_size[i]; }
static void choose(int n) { char t[8]; if (ui) { sprintf(t, "%d", n); text(t); } else both(cg, (float)n); }

int main(int c, char **v)
{
    DWORD old, i; BYTE *nt = base + *(DWORD *)(base + 60); int direct = !strcmp(v[1], "direct"), start = atoi(v[2]); BYTE *data; Layout *broken;
    setvbuf(stdout, 0, _IONBF, 0);
    if (GetModuleHandleA(0) != (HMODULE)base || sizeof(Setting) != 72 || sizeof(Layout) != 24) { puts("wrong stand-in"); return 1; }
    for (i = 0; i < 2; i++) { stock[i] = whole(v[3 + i], &stock_size[i]); want[i] = whole(v[5 + i], &want_size[i]); }
    VirtualProtect(nt, 256, PAGE_READWRITE, &old); *(DWORD *)(nt + 8) = 0x6A7DBBD5; *(DWORD *)(nt + 80) = 0x07943600;
    for (i = 0; i < 5; i++) { VirtualAlloc(base + samples[i], 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); memset(base + samples[i], 0x33, 16); }
    if (!VirtualAlloc(base + 0x700000, 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE) || !(data = VirtualAlloc(base + 0x8F0000, 0x60000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE))) { puts("no memory"); return 1; }
    data += 0x4000;
    strcpy((char *)base + 0x700101, "cg_fov"); if (!direct) strcpy((char *)base + 0x700200, "xui_cg_fov"), base[0x700200] = 0;
    cg = (Setting *)(data + 0x1000); *(Setting **)(data + 0x3000) = cg; pages = (Layout *)(data + 0x8000) + 5; broken = pages + 9;
    cg->name = (char *)base + 0x700101; cg->flags = 68; cg->kind = 1; both(cg, 65); cg->own.f[0] = 65; cg->least = 1; cg->most = 80;
    if (!direct) { ui = cg + 5; ui->name = (char *)base + 0x700201; ui->kind = 7; text("65"); }
    if (!LoadLibraryA("hid.dll")) { puts("no mod"); return 1; }
    Sleep(1000); ok(is(start), "wanted number is set at the start");
    broken->name = strcpy(take(64), "ui/lui/advancedvideo.lua"); broken->name[7] = 'b'; broken->kind = 2; broken->len = stock_size[0]; broken->text = memcpy(take(stock_size[0]), stock[0], stock_size[0]);
    page(0); page(1); Sleep(900);
    ok(same(0), "main menu page is the expected copy"); ok(same(1), "pause menu page is the expected copy");
    ok(!memcmp(broken->text, stock[0], stock_size[0]) && broken->len == stock_size[0], "a page with another name is unchanged");
    if (ui) { char t[8]; sprintf(t, "%d", start); text(t); Sleep(50); ok(is(start) && !kept(), "the game filling the menu is no choice"); }
    i = start == 65 ? 66 : start - 1; choose(i); Sleep(100); ok(is(i) && kept() == (int)i, "one step is taken and saved");
    for (; i < 105; ) { choose(++i); Sleep(30); } Sleep(60); ok(is(105) && kept() == 105, "held down up to 105");
    choose(65); Sleep(60); if (ui) ok(is(65) && kept() == 65, "wraps to 65"); else ok(is(105), "65 after 105 is not taken, a new level does the same");
    choose(66); Sleep(60); ok(is(66) && kept() == 66, "next step is taken again");
    choose(65); Sleep(60); ok(cg->now.f[0] == 65 && kept() == 65, "65 can be chosen"); choose(105); Sleep(60); ok(is(105) && kept() == 105, "step back from 65 gives 105");
    for (i = 105; i > 90; ) { choose(--i); Sleep(30); } Sleep(60); ok(is(90) && kept() == 90, "back to 90");
    both(cg, 65); Sleep(60); ok(is(90) && kept() == 90, "a new level keeps the choice");
    both(cg, 50); Sleep(1500); ok(cg->now.f[0] == 50 && kept() == 90, "a scene's own value stays"); both(cg, 55.5f); Sleep(100); ok(cg->now.f[0] == 55.5f, "a moving value stays");
    both(cg, 78); Sleep(1500); both(cg, 105.00003f); Sleep(1500); ok(is(90), "a saved game with an older choice is corrected"); both(cg, 105.002f); Sleep(1500); ok(is(90), "a saved game of the older mod is corrected");
    both(cg, 90); Sleep(60); ok(is(90) && cg->now.f[0] != 90, "the same number as text is marked again");
    pages[0].name = (char *)1; pages[0].text = (BYTE *)1; Sleep(300); page(0); page(1); Sleep(3000); ok(same(0) && same(1), "loaded again: changed again");
    page(0); pages[0].text[900] ^= 1; Sleep(500); ok(pages[0].len == stock_size[0], "a page with other contents is unchanged");
    cg->name = (char *)1; Sleep(200); both(cg, 65); Sleep(200); ok(cg->now.f[0] == 65, "setting gone: nothing is written");
    printf("failed %d\n", failed); return failed;
}
