extern int (*g_sys)(int, ...);
extern float g_w, g_h;

enum { CVAR_STRING = 0xa, LARGEST_MISSION = 124000000 };

int shot_skip(const char *command)
{
    static const char want[] = "screenshotJPEG savegame";
    char text[16];
    int i, pool = 0;
    if (!command) return 0;
    for (i = 0; want[i]; i++) if (command[i] != want[i]) return 0;
    for (i = 0; i < (int)sizeof text; i++) text[i] = 0;
    g_sys(CVAR_STRING, "uw_pool", text, (int)sizeof text);
    for (i = 0; i < 5 && text[i] >= '0' && text[i] <= '9'; i++) pool = pool * 10 + text[i] - '0';
    if (!pool) pool = 128;
    return (float)pool * 1048576 < (float)LARGEST_MISSION + g_w * g_h * 4;
}
