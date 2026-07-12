#include "globals.h"

// ---- camera / view state ---------------------------------------------

double view_x=14.507903;
double view_y=8.300000;
double view_z=24.2;

double orient_x=0.0;
double orient_y=0.0;
double orient_z=5.0;

double o_x=0.0;
double o_y=0.0;
double o_z=0.0;

float rx=-770.000000;
float ry=197;
int mx0,my0;
int rotate=0;
float rx0=-770.0;
float ry0=197;

double mouse_x,mouse_y;

double ck=1;
double ck2=0.016/50;
double sf=1.0;

int show_fine=0;
int tex_num=0;
int tshift=20;

// ---- fine height map & source textures ---------------------------------

double z_map[NX+1][NY+1];

unsigned short c_map[5][NX+1][NY+1][3]; // texture slot, x, y, rgb

// ---- coarse (rotatable) domain grid --------------------------------------

double z_map_coarse[NX_C+1][NY_C+1];
double temp_coarse[NX_C+1][NY_C+1];
double z_centers_coarse[NX_C+1][NY_C+1];

int coarse_marker[NX_C+1][NY_C+1];
int conc_marker[NX_C+1][NY_C+1];
double conc_coarse[NX_C+1][NY_C+1];

double coarse_col[NX_C+1][NY_C+1][3];

double abc_map_coarse[NX_C+1][NY_C+1][8];
double abc_map_coarse2[NX_C+1][NY_C+1][8];

VEC3 vel_coarse[NX_C+1][NY_C+1];

int mark_num=4; // number of distinct thermal-area markers

// ---- domain placement (rotated rectangle over the fine map) --------------

double dx=50.0; // fine map resolution, meters/cell

double dx_c=100;
double dy_c=100;

double angle=1.44;
double x_city=dx*NX/2,y_city=dx*NY/2,city_alpha=0.5,city_beta=0.5;
double dx0,dy0,dx1,dy1;
double x0_0,y0_0,x0_1,y0_1,x1_0,y1_0,x1_1,y1_1;
