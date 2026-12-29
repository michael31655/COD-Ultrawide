/* The preview picture of a saved game, for COD (2003) and United Offensive. After a save by hand the game
   DLL sends the console command "screenshotJPEG savegame <name>". The engine then takes the whole screen,
   4 bytes a pixel, out of the memory pool it set aside at the start (com_hunkmegs, 128 MB). At high
   resolutions the pool is too small beside a large mission, and the game stops with an error. The installer
   and window.c raise the pool, which counts from the next start. Until then the picture is left out: the
   saved game itself is already written and only has no preview. */
extern int (*g_sys)(int, ...);
extern float g_w, g_h;

/* Request 0xa reads a setting: name, buffer, size. Not 9 as in the menu DLL: here 9 writes through a pointer
   to the game DLL's own record of a setting, and a name in its place crashed test build 4 after every save. */
enum { CVAR_STRING = 0xa, LARGEST_MISSION = 124000000 }; /* hunkusage.dat: 119,884,614 bytes for sicily1 */

/* 1 = leave this command out */
int shot_skip(const char *command)
{
    static const char want[] = "screenshotJPEG savegame";
    char text[16];
    int i, pool = 0;
    if (!command) return 0;
    for (i = 0; want[i]; i++) if (command[i] != want[i]) return 0;
    for (i = 0; i < (int)sizeof text; i++) text[i] = 0;
    g_sys(CVAR_STRING, "uw_pool", text, (int)sizeof text);  /* what this run of the game started with, from window.c */
    for (i = 0; i < 5 && text[i] >= '0' && text[i] <= '9'; i++) pool = pool * 10 + text[i] - '0';
    if (!pool) pool = 128;
    return (float)pool * 1048576 < (float)LARGEST_MISSION + g_w * g_h * 4;
}
