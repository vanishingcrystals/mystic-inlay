/* MYSTIC INLAY -- lattice kernel (C99). Three lattices share one cell type. */
#ifndef LATTICE_H
#define LATTICE_H
#ifdef __cplusplus
extern "C" {
#endif
enum { LAT_TRI = 0, LAT_SQR = 1, LAT_RND = 2 };
enum { LAT_SPAN = 80, LAT_OFF = 40, LAT_MAXCELLS = 8, LAT_MAXPTS = 96 };
typedef struct { short a, b, k; } LatCell;
typedef struct { const char *name; int mat; int n; LatCell c[LAT_MAXCELLS]; } ShapeDef;
/* one board: 0 = not part of the panel, 1 = empty, 2.. = stone id + 2 */
typedef struct { int lat, sectors; short g[LAT_SPAN][LAT_SPAN][2]; int cells, empty; } LatBoard;
const ShapeDef *lat_shape(int lat, int id);
int  lat_orient(int lat, int id, int rot, int mirror, LatCell *out);      /* returns n */
void lat_center(int lat, const LatCell *c, int n, float *a, float *b);    /* centre in lattice axes */
void lat_unit(int lat, int sectors, float a, float b, float *x, float *y);/* lattice axes -> unit plane (y down) */
void lat_axes(int lat, int sectors, float x, float y, float *a, float *b);/* unit plane -> lattice axes */
int  lat_poly(int lat, int sectors, LatCell c, float *xy);                /* corner points of a cell, returns count */
int  lat_outline(int lat, int sectors, const LatCell *c, int n, float *xy, int maxpts); /* single outer loop */
void lat_board_init(LatBoard *b, int lat, int sectors);
void lat_board_add(LatBoard *b, const short *abk, int n);
short *lat_at(LatBoard *b, int a, int bb, int k);
int  lat_fits(LatBoard *b, const LatCell *c, int n, int da, int db);
void lat_put(LatBoard *b, const LatCell *c, int n, int da, int db, int v);
int  lat_neighbours(int lat, int sectors, LatCell c, LatCell *out);
int  lat_snap(LatBoard *b, const LatCell *c, int n, float x, float y, float maxd, int *da, int *db);
int  lat_empties(LatBoard *b, LatCell *out, int max);
#ifdef __cplusplus
}
#endif
#endif
