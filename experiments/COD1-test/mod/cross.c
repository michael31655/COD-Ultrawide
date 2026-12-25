/* Crosshair size for COD (2003) and United Offensive. The game draws the crosshair pictures at a fixed
   size in pixels, so they shrink as the resolution grows. The two sizes in the weapon data are raised
   while the crosshair is drawn and put back right after. The gaps between the lines, which show the
   spread, do not use these sizes and stay as they are. */
extern float g_h, g_k;
static struct { int *at, was, now; } kept[4];
static int count;

/* How much larger the pictures must be to look as they did at 1024x768. Close to a whole number they
   get that number, which keeps their edges sharp. */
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
    for (k = 0; k < count; k++) if (kept[k].at == size) return;   /* both guns can be the same kind */
    kept[count].at = size;
    kept[count].was = *size;
    *size = kept[count++].now = (int)((float)*size * cross_scale() + .5f);
}

/* hand: the weapon in hand. entities, stride, number: the mounted gun in use, if any. center: where the
   weapon data holds the size of the middle picture; the size of the four lines follows it. */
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

/* The scope picture is drawn in between. One kind of scope uses the size of the middle picture too, but
   already makes it larger with the screen, so it gets the original. */
extern double game_scope(void);
double cross_scope(void)
{
    double left;
    int k;
    for (k = 0; k < count; k++) *kept[k].at = kept[k].was;
    left = game_scope();                    /* how much of the crosshair is still to be seen */
    for (k = 0; k < count; k++) *kept[k].at = kept[k].now;
    return left;
}
