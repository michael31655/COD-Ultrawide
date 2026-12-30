#define FRAME 0x00CF0000
#define FRAME_EDGE 0x00000301

static BOOL borderless_wanted;

static void read_borderless(void)
{
    char path[MAX_PATH + 40];
    BOOL (WINAPI *aware)(void);
    DWORD n = GetModuleFileNameA(own, path, MAX_PATH), found;
    if (!n || n >= MAX_PATH) return;
    while (n && path[n - 1] != '\\') n--;
    lstrcpyA(path + n, "COD-Ultrawide-Borderless.txt");
    found = GetFileAttributesA(path);
    if (found == INVALID_FILE_ATTRIBUTES || (found & FILE_ATTRIBUTE_DIRECTORY)) return;
    borderless_wanted = TRUE;
    aware = (void *)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDPIAware");
    if (aware) aware();
    say("Borderless fullscreen is on.");
}

static BOOL CALLBACK borderless_window(HWND window, LPARAM notes)
{
    DWORD process = 0;
    LONG style, width, height;
    MONITORINFO screen;
    RECT inside, *m = &screen.rcMonitor;
    GetWindowThreadProcessId(window, &process);
    if (process != GetCurrentProcessId() || !IsWindowVisible(window)) return TRUE;
    style = GetWindowLongA(window, GWL_STYLE);
    if ((style & WS_CAPTION) != WS_CAPTION || (style & (WS_CHILD | WS_MINIMIZE))) return TRUE;
    screen.cbSize = sizeof screen;
    if (!GetClientRect(window, &inside) || !GetMonitorInfoA(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &screen)) return TRUE;
    width = m->right - m->left; height = m->bottom - m->top;
    if (inside.right * 10 < width * 9 || inside.bottom * 10 < height * 9) return TRUE;
    SetWindowLongA(window, GWL_STYLE, (style & ~FRAME) | (LONG)WS_POPUP);
    SetWindowLongA(window, GWL_EXSTYLE, GetWindowLongA(window, GWL_EXSTYLE) & ~FRAME_EDGE);
    SetWindowPos(window, 0, m->left, m->top, width, height, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    if (++*(int *)notes > 10) return TRUE;
    say("Window frame removed. The picture was %d x %d with style %lX, the screen is %d x %d.", inside.right, inside.bottom, style, width, height);
    GetClientRect(window, &inside);
    say("The picture is now %d x %d with style %lX.", inside.right, inside.bottom, GetWindowLongA(window, GWL_STYLE));
    return TRUE;
}

static DWORD WINAPI borderless_work(void *unused)
{
    int notes = 0;
    (void)unused;
    for (;; Sleep(100)) EnumWindows(borderless_window, (LPARAM)&notes);
    return 0;
}

static void watch_borderless(void)
{
    HANDLE thread;
    if (!borderless_wanted) return;
    thread = CreateThread(0, 0, borderless_work, 0, 0, 0);
    if (thread) CloseHandle(thread);
}
