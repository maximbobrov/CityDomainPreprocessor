#ifndef GLOBALS_H
#define GLOBALS_H

// Fine height-map resolution (from in/zzz.asc) and coarse domain-grid
// resolution (the rotatable sub-region carved out of the fine map).
#define NX 828
#define NY 1465

#define NX_C 170
#define NY_C 320

#define W_WIDTH 1200
#define W_HEIGHT 1000

typedef struct{double x;double y; double z;} VEC3;

// ---- camera / view state ---------------------------------------------

extern double view_x;
extern double view_y;
extern double view_z;

extern double orient_x;
extern double orient_y;
extern double orient_z;

extern double o_x;
extern double o_y;
extern double o_z;

extern float rx;   // yaw drag state
extern float ry;   // pitch drag state
extern int mx0,my0;
extern int rotate;
extern float rx0;
extern float ry0;

extern double mouse_x,mouse_y;

extern double ck;   // height exaggeration factor ([ ] keys)
extern double ck2;  // world -> view scale factor
extern double sf;   // overall scene scale (mirrors X)

extern int show_fine; // whether the full-resolution relief mesh is drawn (r key)
extern int tex_num;   // which source image textures the fine mesh (1/2 keys)
extern int tshift;    // rows shifted at the domain inlet in init()'s height fixup

// ---- fine height map & source textures ---------------------------------

extern double z_map[NX+1][NY+1];

extern unsigned short c_map[5][NX+1][NY+1][3]; // texture slot, x, y, rgb

// ---- coarse (rotatable) domain grid --------------------------------------

extern double z_map_coarse[NX_C+1][NY_C+1];
extern double temp_coarse[NX_C+1][NY_C+1];
extern double z_centers_coarse[NX_C+1][NY_C+1];

extern int coarse_marker[NX_C+1][NY_C+1];  // thermal-area index per coarse cell
extern int conc_marker[NX_C+1][NY_C+1];
extern double conc_coarse[NX_C+1][NY_C+1];

extern double coarse_col[NX_C+1][NY_C+1][3]; // resampled source-image colour, 0..1

extern double abc_map_coarse[NX_C+1][NY_C+1][8];  // one-hot marker fields (export_z_map)
extern double abc_map_coarse2[NX_C+1][NY_C+1][8]; // smoothing scratch buffer

extern VEC3 vel_coarse[NX_C+1][NY_C+1]; // river velocity field (export_z_map)

extern int mark_num; // number of distinct thermal-area markers

// ---- domain placement (rotated rectangle over the fine map) --------------

extern double dx;    // fine map resolution, meters/cell
extern double dx_c;  // coarse grid spacing, meters/cell (domain X)
extern double dy_c;  // coarse grid spacing, meters/cell (domain Y)

extern double angle;                              // domain rotation, radians
extern double x_city,y_city,city_alpha,city_beta;  // domain anchor point/fractions
extern double dx0,dy0,dx1,dy1;                     // domain edge vectors (derived)
extern double x0_0,y0_0,x0_1,y0_1,x1_0,y1_0,x1_1,y1_1; // domain corners (derived)

#endif
