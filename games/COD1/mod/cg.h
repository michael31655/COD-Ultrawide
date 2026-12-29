#define CGAME
#define N_SHADER 0x31
#define N_FONT 0x34
#define N_WIDTH 0x35
#define N_TEXT 0x37
#define N_TEXTCUR 0x38
#define N_SCENE 0x47
#define N_COLOR 0x4a
#define N_PIC 0x4b
#define N_GRADIENT 0x4c
#define N_QUAD 0x4e
#define N_GLCONFIG 0x50
extern float cg_xscale;
#define XSCALE cg_xscale
extern int cg_white;
#define WHITE_SHADER cg_white
extern void cg_crosshair(void);
#define CROSSHAIR cg_crosshair
extern int cg_ownerdraw(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
#define OWNER_DRAW cg_ownerdraw
extern char *cg_weapon;
#define WEAPON cg_weapon
#define N_COMMAND 0xf9
extern char **cg_weapons;
#define WEAPONS cg_weapons
extern unsigned char cg_entities[];
#define ENTITIES cg_entities
extern int cg_mounted;
#define MOUNTED cg_mounted
