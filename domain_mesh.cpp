#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "domain_mesh.h"

// Resamples the fine height map and satellite texture onto the rotated
// coarse domain grid (NX_C x NY_C), and derives a thermal-area marker per
// coarse cell from the satellite colour (used later to set boundary
// temperatures). The domain is a rectangle of size dx_c*(NX_C-1) x
// dy_c*(NY_C-1), centered/anchored at (x_city,y_city) via city_alpha/
// city_beta, rotated by `angle` in the fine map's coordinate frame.
void get_coarse_mesh(void)
{
  int mark_type[8][3];
  int i,j,k;
  double xtt,ytt,a_x,a_y,col[3];
  int a_i,a_j;

  // Domain edge vectors: (dx0,dy0) is the domain's local X axis, (dx1,dy1)
  // is its local Y axis, both expressed in the fine map's coordinate frame.
  dx0=cos(angle)*dx_c*(NX_C-1);
  dy0=sin(angle)*dy_c*(NX_C-1);

  dx1=sin(angle)*dx_c*(NY_C-1);
  dy1=-cos(angle)*dy_c*(NY_C-1);

  // Corners of the domain rectangle, anchored so that (x_city,y_city) sits
  // at the city_alpha/city_beta fraction along each edge.
  x0_0=x_city-dx0*(1.0-city_alpha)-dx1*(1.0-city_beta);
  x0_1=x_city+dx0*city_alpha-dx1*(1.0-city_beta);

  y0_0=y_city-dy0*(1.0-city_alpha)-dy1*(1.0-city_beta);
  y0_1=y_city+dy0*city_alpha-dy1*(1.0-city_beta);

  x1_0=x_city-dx1*(1.0-city_beta)-dx0*(1.0-city_alpha);
  x1_1=x_city+dx1*city_beta-dx0*(1.0-city_alpha);

  y1_0=y_city-dy1*(1.0-city_beta)-dy0*(1.0-city_alpha);
  y1_1=y_city+dy1*city_beta-dy0*(1.0-city_alpha);

  // Bilinearly resample the fine height map onto the coarse domain grid.
  for (i=0;i<NX_C;i++)
    {
      for (j=0;j<=NY_C;j++)
        {
          xtt=x0_0 + dx0*(i*1.0/(NX_C-1))+dx1*(j*1.0/(NY_C-1));
          ytt=y0_0 + dy0*(i*1.0/(NX_C-1))+dy1*(j*1.0/(NY_C-1));

          a_x=xtt/dx;
          a_i=(int)a_x;
          a_x-=a_i;

          a_y=ytt/dx;
          a_j=(int)a_y;
          a_y-=a_j;

          z_map_coarse[i][j]=(z_map[a_i][a_j]*(1.0-a_x)+z_map[a_i+1][a_j]*(a_x))*(1.0-a_y)+
                             (z_map[a_i][a_j+1]*(1.0-a_x)+z_map[a_i+1][a_j+1]*(a_x))*(a_y);
        }
    }

  // Resample the satellite texture (c_map[1]) onto the same grid for the
  // coloured surface, and classify each cell's thermal-area marker by
  // matching its colour against a fixed 8-colour binary-coded palette.
  for (i=0;i<NX_C-1;i++)
    {
      for (j=0;j<NY_C-1;j++)
        {
          coarse_marker[i][j]=0;
          xtt=x0_0 + dx0*(i*1.0/(NX_C-1))+dx1*(j*1.0/(NY_C-1));
          ytt=y0_0 + dy0*(i*1.0/(NX_C-1))+dy1*(j*1.0/(NY_C-1));

          a_x=xtt/dx;
          a_i=(int)a_x;
          a_x-=a_i;

          a_y=ytt/dx;
          a_j=(int)a_y;
          a_y-=a_j;

          col[0]=(c_map[1][a_i][a_j][0]*(1.0-a_x)+c_map[1][a_i+1][a_j][0]*(a_x))*(1.0-a_y)+
                 (c_map[1][a_i][a_j+1][0]*(1.0-a_x)+c_map[1][a_i+1][a_j+1][0]*(a_x))*(a_y);

          col[1]=(c_map[1][a_i][a_j][1]*(1.0-a_x)+c_map[1][a_i+1][a_j][1]*(a_x))*(1.0-a_y)+
                 (c_map[1][a_i][a_j+1][1]*(1.0-a_x)+c_map[1][a_i+1][a_j+1][1]*(a_x))*(a_y);

          col[2]=(c_map[1][a_i][a_j][2]*(1.0-a_x)+c_map[1][a_i+1][a_j][2]*(a_x))*(1.0-a_y)+
                 (c_map[1][a_i][a_j+1][2]*(1.0-a_x)+c_map[1][a_i+1][a_j+1][2]*(a_x))*(a_y);

          coarse_col[i][j][0]=col[0]/255.0;
          coarse_col[i][j][1]=col[1]/255.0;
          coarse_col[i][j][2]=col[2]/255.0;

          // Binary-coded RGB palette: marker k has R/G/B bit k&1, (k>>1)&1, (k>>2)&1.
          mark_type[0][0]=0;     mark_type[0][1]=0;      mark_type[0][2]=0;
          mark_type[1][0]=1;     mark_type[1][1]=0;      mark_type[1][2]=0;
          mark_type[2][0]=0;     mark_type[2][1]=1;      mark_type[2][2]=0;
          mark_type[3][0]=1;     mark_type[3][1]=1;      mark_type[3][2]=0;
          mark_type[4][0]=0;     mark_type[4][1]=0;      mark_type[4][2]=1;
          mark_type[5][0]=1;     mark_type[5][1]=0;      mark_type[5][2]=1;
          mark_type[6][0]=0;     mark_type[6][1]=1;      mark_type[6][2]=1;
          mark_type[7][0]=1;     mark_type[7][1]=1;      mark_type[7][2]=1;

          double norm;
          for (k=0;k<mark_num;k++)
            {
              norm=abs(c_map[1][a_i][a_j][0]-mark_type[k][0]*255)+
                   abs(c_map[1][a_i][a_j][1]-mark_type[k][1]*255)+
                   abs(c_map[1][a_i][a_j][2]-mark_type[k][2]*255);

              if (norm < 20) coarse_marker[i][j]=k;
            }
        }
    }

  // Extend markers to the outer edge row/column (no data sampled there).
  for (i=0;i<NX_C-1;i++)
    coarse_marker[i][0]=coarse_marker[i][1];

  for (j=0;j<NY_C-1;j++)
    coarse_marker[0][j]=coarse_marker[1][j];
}

VEC3 cross(VEC3 a, VEC3 b)
{
  VEC3 tv;

  tv.x=a.y*b.z -a.z*b.y;
  tv.y=a.z*b.x -a.x*b.z;
  tv.z=a.x*b.y -a.y*b.x;

  return tv;
}

// One smoothing pass over z_map_coarse: averages each interior point with
// its 8 neighbours, and each edge point with its 2 in-edge neighbours.
// Runs on a temporary copy so results don't depend on iteration order.
void filter(void)
{
  int i,j;
  double z_map_tmp[NX_C][NY_C];

  for (i=0;i<NX_C;i++)
    for (j=0;j<NY_C;j++)
      z_map_tmp[i][j]=z_map_coarse[i][j];

  for (j=1;j<NY_C-1;j++)
    {
      i=0;
      z_map_tmp[i][j]=(z_map_coarse[i][j]+z_map_coarse[i][j-1]+z_map_coarse[i][j+1])/3;

      i=NX_C-1;
      z_map_tmp[i][j]=(z_map_coarse[i][j]+z_map_coarse[i][j-1]+z_map_coarse[i][j+1])/3;
    }

  for (i=1;i<NX_C-1;i++)
    {
      j=0;
      z_map_tmp[i][j]=(z_map_coarse[i][j]+z_map_coarse[i+1][j]+z_map_coarse[i-1][j])/3;

      j=NY_C-1;
      z_map_tmp[i][j]=(z_map_coarse[i][j]+z_map_coarse[i+1][j]+z_map_coarse[i-1][j])/3;
    }

  for (i=1;i<NX_C-1;i++)
    for (j=1;j<NY_C-1;j++)
      z_map_tmp[i][j]=(z_map_coarse[i][j]+ z_map_coarse[i-1][j]+z_map_coarse[i+1][j] +
                       z_map_coarse[i][j+1]+ z_map_coarse[i-1][j+1]+z_map_coarse[i+1][j+1]+
                       z_map_coarse[i][j-1]+ z_map_coarse[i-1][j-1]+z_map_coarse[i+1][j-1])/9.0;

  for (j=1;j<NY_C-1;j++)
    {
      i=0;
      z_map_coarse[i][j]=(z_map_tmp[i][j]+z_map_tmp[i][j-1]+z_map_tmp[i][j+1])/3;

      i=NX_C-1;
      z_map_coarse[i][j]=(z_map_tmp[i][j]+z_map_tmp[i][j-1]+z_map_tmp[i][j+1])/3;
    }

  for (i=1;i<NX_C-1;i++)
    {
      j=0;
      z_map_coarse[i][j]=(z_map_tmp[i][j]+z_map_tmp[i+1][j]+z_map_tmp[i-1][j])/3;

      j=NY_C-1;
      z_map_coarse[i][j]=(z_map_tmp[i][j]+z_map_tmp[i+1][j]+z_map_tmp[i-1][j])/3;
    }

  for (i=1;i<NX_C-1;i++)
    for (j=1;j<NY_C-1;j++)
      z_map_coarse[i][j]=(z_map_tmp[i][j]+ z_map_tmp[i-1][j]+z_map_tmp[i+1][j] +
                          z_map_tmp[i][j+1]+ z_map_tmp[i-1][j+1]+z_map_tmp[i+1][j+1]+
                          z_map_tmp[i][j-1]+ z_map_tmp[i-1][j-1]+z_map_tmp[i+1][j-1])/9.0;
}
