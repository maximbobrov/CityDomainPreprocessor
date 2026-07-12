// CityDomainPreprocessor
//
// Interactive preprocessor that creates input data for a downstream
// atmospheric boundary layer (ABL) / urban microclimate CFD solver.
// Loads a fine-resolution height map plus two source images
// (satellite photo and a thermal-area image), and lets the user position a
// rotated rectangular computational domain over the terrain. Pressing
// Space exports the domain's heights and thermal-area colours/markers to
// boundary.dat, which the solver reads as its boundary conditions.
// See README.md for controls and file formats.

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <sys/time.h>
#include <png.h>

#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>

#include "globals.h"
#include "domain_mesh.h"
#include "file_io.h"
#include "render.h"

// GLUT motion callback: while the mouse button is held, dragging updates
// the yaw/pitch (rx,ry) used by the camera in render.cpp's display().
void m_m(int x,int y)
{
  if (rotate==1)
    {
      rx=rx0+0.5*(x-mx0);
      ry=ry0+0.5*(y-my0);
    }

  glutPostRedisplay();
}

// GLUT mouse-button callback: starts/stops the drag-to-rotate gesture and
// tracks the normalized cursor position (mouse_x,mouse_y).
void m_d(int button, int state,int x, int y)
{
  if (state==GLUT_UP)
    {
      rotate=0;
      rx0=rx;
      ry0=ry;
    }
  if (state==GLUT_DOWN)
    {
      rotate=1;
      mx0=x;
      my0=y;
    }

  mouse_x=(1.0*x)/W_WIDTH;
  mouse_y=(W_HEIGHT-(1.0*y))/W_HEIGHT;

  glutPostRedisplay();
}

// Writes the current coarse domain grid (position, size, and per-point
// height + colour) to `filename`. Triggered by the Space key.
void save_file(char*filename)
{
  FILE* file;
  file=fopen(filename,"w");

  fprintf(file,"%e %e %e !the angle between new and true axes and the center of new domain in old coords \n",angle,x_city,y_city);
  fprintf(file,"%d %d %e %e ! nx ny dx dy\n",NX_C,NY_C, dx_c,dy_c);
  fprintf(file,"x y z c1 c2 c3  \n");

  double dx0=cos(angle)*dx_c*(NX_C-1);
  double dy0=sin(angle)*dy_c*(NX_C-1);

  double dx1=sin(angle)*dx_c*(NY_C-1);
  double dy1=-cos(angle)*dy_c*(NY_C-1);

  double x0_0=x_city-dx0*(1.0-city_alpha)-dx1*(1.0-city_beta);
  double y0_0=y_city-dy0*(1.0-city_alpha)-dy1*(1.0-city_beta);

  get_coarse_mesh();

  int i0,i,j;
  double xtt,ytt;

  for (i0=0;i0<NX_C;i0++)
    for (j=0;j<=NY_C;j++)
      {
        i=i0;
        xtt=x0_0 + dx0*(i*1.0/(NX_C-1))+dx1*(j*1.0/(NY_C-1));
        ytt=y0_0 + dy0*(i*1.0/(NX_C-1))+dy1*(j*1.0/(NY_C-1));

        fprintf(file,"%e %e %e %e %e %e \n",xtt,ytt,z_map_coarse[i][j],coarse_col[i][j][0],coarse_col[i][j][1],coarse_col[i][j][2]);
      }

  fclose(file);
}

// GLUT keyboard callback. See README.md / the on-screen HUD for the full
// key list.
void kb(unsigned char key, int x, int y)
{
  double l2;

  if (key==' ')
    save_file("boundary.dat");

  if (key=='1')
    tex_num=0;

  if (key=='2')
    tex_num=1;

  if (key=='r')
    show_fine = show_fine ? 0 : 1;

  if (key=='.')
    angle+=0.01;

  if (key==',')
    angle-=0.01;

  if (key==']')
    ck*=1.1;

  if (key=='[')
    ck/=1.1;

  if (key=='w')
    {
      view_x+=(o_x)*0.1;
      view_z+=(o_z)*0.1;
    }

  if (key=='s')
    {
      view_x-=(o_x)*0.1;
      view_z-=(o_z)*0.1;
    }

  if (key=='q')
    view_y+=0.1;

  if (key=='e')
    view_y-=0.1;

  if (key=='a')
    {
      l2=sqrt(o_z*o_z+o_x*o_x);
      view_x-=(o_z)*0.1/l2;
      view_z-=-(o_x)*0.1/l2;
    }

  if (key=='d')
    {
      l2=sqrt(o_z*o_z+o_x*o_x);
      view_x+=(o_z)*0.1/l2;
      view_z+=-(o_x)*0.1/l2;
    }

  glutPostRedisplay();
}

// One-time setup: sets the projection, loads the height map and source
// images, then fills small holes in the coarse height map, rescales `ck`
// so the terrain fits a fixed vertical extent, smooths it once, and shifts
// the first `tshift` rows to flatten the inlet edge of the domain.
void init()
{
  int i,j,k;

  glClearColor (0.0, 0.0, 0.0, 0.0);
  glColor3f(1.0, 1.0, 1.0);

  glMatrixMode (GL_PROJECTION);
  glLoadIdentity ();
  gluPerspective(45.0f, W_WIDTH*1.0/W_HEIGHT, 0.1f, 250.0f);
  glMatrixMode (GL_MODELVIEW);
  glEnable(GL_DEPTH_TEST);

  load_map("in/zzz.asc");

  int ierr;
  int wid,hght;
  wid=NX-1;
  hght=NY-1;

  ierr=png_texture_load("in/sat.png",&wid,&hght,0);
  ierr=png_texture_load("in/temp.png",&wid,&hght,1);

  printf ("loading textures, ierr=%d \n",ierr);

  get_coarse_mesh();

  // Fill missing samples (negative placeholder) with a neighbour average,
  // iterating a few times so holes larger than one cell get filled too.
  for (k=0;k<10;k++)
    for (i=1;i<NX_C-1;i++)
      for (j=1;j<NY_C-1;j++)
        if (z_map_coarse[i][j]<0.0)
          z_map_coarse[i][j]=1/8.0*(z_map_coarse[i+1][j]+z_map_coarse[i+1][j+1]+z_map_coarse[i+1][j-1]+
                      z_map_coarse[i][j+1]+z_map_coarse[i][j-1]+
                      z_map_coarse[i-1][j]+z_map_coarse[i-1][j+1]+z_map_coarse[i-1][j-1]);

  double max_height=0;
  double min_height=1000000000;
  for (i=1;i<NX_C-1;i++)
    for (j=1;j<NY_C-1;j++)
      {
        if(max_height<(z_map_coarse[i][j])) max_height=z_map_coarse[i][j];
        if(min_height>(z_map_coarse[i][j])) min_height=z_map_coarse[i][j];
      }

  // Rescale the height exaggeration factor so the tallest point renders at
  // a fixed height regardless of the source map's actual elevation range.
  ck=1500.0/max_height;
  printf("max_height=%f min_height=%f \n",max_height,min_height);

  filter();

  max_height=0;
  min_height=100000000;
  for (i=1;i<NX_C-1;i++)
    for (j=1;j<NY_C-1;j++)
      {
        if(max_height<(z_map_coarse[i][j])) max_height=z_map_coarse[i][j];
        if(min_height>(z_map_coarse[i][j])) min_height=z_map_coarse[i][j];
      }

  printf("max_height_after=%f min_height_after=%f \n",max_height,min_height);

  // Flatten the inlet edge (first `tshift` rows) by shifting the map so it
  // starts from a uniform height, then blend the seam.
  double z_tmp[NX_C+1][NY_C+1];
  tshift=20;

  for (j=0;j<NY_C;j++)
    for (i=0;i<NX_C;i++)
      z_tmp[i][j]=z_map_coarse[i][j];

  for (j=0;j<tshift;j++)
    for (i=0;i<NX_C;i++)
      z_map_coarse[i][j]=z_tmp[i][0];

  for (j=tshift;j<NY_C;j++)
    for (i=0;i<NX_C;i++)
      z_map_coarse[i][j]=z_tmp[i][j-tshift];

  j=tshift;
  for (i=0;i<NX_C;i++)
    z_map_coarse[i][j]=(z_map_coarse[i][j]+z_map_coarse[i][j+1]+z_map_coarse[i][j-1])/3.0;
}

int main(int argc, char** argv)
{
  srand(time(NULL));
  glutInit(&argc,argv);
  glutInitDisplayMode (GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
  glutInitWindowSize(W_WIDTH,W_HEIGHT);
  glutInitWindowPosition(0,0);
  glutCreateWindow("City Domain Preprocessor");
  glutDisplayFunc(display);
  glutMotionFunc(m_m);
  glutMouseFunc(m_d);
  glutKeyboardFunc(kb);
  init();

  glutMainLoop();
}
