extern float g_h, g_k;
static struct { int *at, was, now; } kept[4];
static int count;

static float cross_scale(void)
{
    float s = g_h / 768;
    int n = (int)(s + .5f);
    if (s <= 1) return 1;
    return s - (float)n < .2f && (float)n - s < .2f ? (float)n : s;
}

static void grow(int *size)
{
    int k;
    for (k = 0; k < count; k++) if (kept[k].at == size) return;
    kept[count].at = size;
    kept[count].was = *size;
    *size = kept[count++].now = (int)((float)*size * cross_scale() + .5f);
}

void cross_begin(char *hand, char **weapons, const unsigned char *entities, int stride, int number, int center)
{
    char *gun = 0;
    count = 0;
    if (g_k <= 1) return;
    if (number >= 0 && number < 1024 && weapons && entities[number * stride + 3]) gun = weapons[entities[number * stride + 3]];
    if (hand) { grow((int *)(hand + center)); grow((int *)(hand + center + 4)); }
    if (gun) { grow((int *)(gun + center)); grow((int *)(gun + center + 4)); }
}

void cross_end(void)
{
    while (count) { count--; *kept[count].at = kept[count].was; }
}

extern double game_scope(void);
double cross_scope(void)
{
    double left;
    int k;
    for (k = 0; k < count; k++) *kept[k].at = kept[k].was;
    left = game_scope();
    for (k = 0; k < count; k++) *kept[k].at = kept[k].now;
    return left;
}
