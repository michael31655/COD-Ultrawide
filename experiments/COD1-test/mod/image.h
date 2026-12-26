/* image.c: full width pictures in their 4:3 shape. menu = 1 in the menu DLL, 0 in cgame. Heights are the bits of floats. */
void image_name(const char *name, int handle, int menu);
void image_color(const float *color);
int image_fits(int handle, int white, int menu);
void image_sides(int y, int h, int white, int pic, int set_color, int menu);
