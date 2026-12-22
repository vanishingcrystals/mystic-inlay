#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "stb_image.h"
unsigned char *img_load(const char *path, int *w, int *h, int ch) { int n; return stbi_load(path, w, h, &n, ch); }
void img_free(unsigned char *p) { stbi_image_free(p); }
