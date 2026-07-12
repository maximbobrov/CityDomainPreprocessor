#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "globals.h"
#include "render.h"
#include "domain_mesh.h"

// ---- HUD (2D overlay: status, controls, colour legend) --------------------

static void hud_text(float x, float y, void *font, const char *s)
{
  glRasterPos2f(x, y);
  for (; *s; ++s)
    glutBitmapCharacter(font, *s);
}

// Same binary-coded RGB palette used in domain_mesh.cpp's get_coarse_mesh()
// to classify thermal-area markers from the source image's colour.
static void marker_colour(int k, float *r, float *g, float *b)
{
  *r = (k & 1) ? 1.0f : 0.0f;
  *g = (k & 2) ? 1.0f : 0.0f;
  *b = (k & 4) ? 1.0f : 0.0f;
}

static void draw_hud(void)
{
  void *H = GLUT_BITMAP_9_BY_15;   // headers
  void *B = GLUT_BITMAP_8_BY_13;   // body
  char buf[256];

  // Switch to a pixel-space 2D projection (origin at top-left, y grows down)
  // to draw HUD text/shapes on top of the 3D scene.
  glDisable(GL_DEPTH_TEST);
  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  gluOrtho2D(0, W_WIDTH, W_HEIGHT, 0);
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();

  const float LH = 17.0f;   // line height
  float x, y;

  // ---- STATUS & DISPLAYED FIELDS (top-left) ----
  x = 12.0f; y = 22.0f;
  glColor3f(0.35f, 0.75f, 1.0f);
  hud_text(x, y, H, "STATUS & DISPLAYED FIELDS");
  glColor3f(1.0f, 1.0f, 1.0f);

  y += LH;
  hud_text(x, y, B, "MAIN SURFACE   thermal-area source image (in/temp.png), true colour");

  y += LH;
  snprintf(buf, sizeof(buf), "FINE OVERLAY   %s   |   source: %s   |   r toggles overlay",
           show_fine ? "ON" : "off",
           tex_num == 0 ? "in/sat.png (satellite)" : "in/temp.png (thermal areas)");
  hud_text(x, y, B, buf);

  y += LH;
  snprintf(buf, sizeof(buf), "DOMAIN    rotation angle = %.3f rad, height gain ck = %.3f",
           angle, ck);
  hud_text(x, y, B, buf);

  y += LH;
  snprintf(buf, sizeof(buf), "CAMERA    eye = (%.1f, %.1f, %.1f)   yaw=%.0f pitch=%.0f",
           view_x, view_y, view_z, rx, ry);
  hud_text(x, y, B, buf);

  // ---- KEYBOARD & MOUSE (top-right) ----
  x = 660.0f; y = 22.0f;
  glColor3f(1.0f, 0.82f, 0.0f);
  hud_text(x, y, H, "KEYBOARD & MOUSE");
  glColor3f(1.0f, 1.0f, 1.0f);

  y += LH; hud_text(x, y, B, "OVERLAY   1 satellite   2 thermal areas   r toggle fine overlay");
  y += LH; hud_text(x, y, B, "HEIGHT    ] taller   [ flatter");
  y += LH; hud_text(x, y, B, "DOMAIN    . rotate +   , rotate -");
  y += LH; hud_text(x, y, B, "CAMERA    W/S forward/back   A/D strafe   Q/E up/down");
  y += LH; hud_text(x, y, B, "MOUSE     drag: orbit view");
  y += LH; hud_text(x, y, B, "FILES     Space: save boundary.dat");

  // ---- LEGEND (right side) ----
  // The visible terrain colour comes straight from a source PNG, so a
  // continuous low->high colour ramp would not mean anything here. Instead
  // show the discrete thermal-area markers get_coarse_mesh() decodes from
  // that image (see domain_mesh.cpp), since those are what boundary
  // conditions are actually keyed off downstream.
  float bx = 980.0f, ly = 190.0f;

  glColor3f(0.35f, 0.75f, 1.0f);
  hud_text(bx, ly, B, "AREA MARKERS (from in/temp.png)");
  ly += LH + 4.0f;

  for (int k = 0; k < mark_num; ++k)
    {
      float r,g,b;
      marker_colour(k, &r, &g, &b);

      glColor3f(r, g, b);
      glBegin(GL_QUADS);
      glVertex2f(bx, ly - 11.0f); glVertex2f(bx + 22.0f, ly - 11.0f);
      glVertex2f(bx + 22.0f, ly + 2.0f); glVertex2f(bx, ly + 2.0f);
      glEnd();

      glColor3f(1.0f, 1.0f, 1.0f);
      snprintf(buf, sizeof(buf), "marker %d", k);
      hud_text(bx + 30.0f, ly, B, buf);

      ly += LH + 4.0f;
    }

  ly += 10.0f;
  glColor3f(1.0f, 0.0f, 0.0f);
  glBegin(GL_LINE_LOOP);
  glVertex2f(bx, ly - 9.0f);      glVertex2f(bx + 22.0f, ly - 9.0f);
  glVertex2f(bx + 22.0f, ly);     glVertex2f(bx, ly);
  glEnd();
  glColor3f(1.0f, 1.0f, 1.0f);
  hud_text(bx + 30.0f, ly, B, "domain box");

  ly += LH + 4.0f;
  glColor3f(1.0f, 0.0f, 0.0f);
  glBegin(GL_LINES); glVertex2f(bx, ly - 4.0f); glVertex2f(bx + 22.0f, ly - 4.0f); glEnd();
  glColor3f(1.0f, 1.0f, 1.0f);
  hud_text(bx + 30.0f, ly, B, "domain X axis");

  ly += LH + 4.0f;
  glColor3f(0.0f, 1.0f, 0.0f);
  glBegin(GL_LINES); glVertex2f(bx, ly - 4.0f); glVertex2f(bx + 22.0f, ly - 4.0f); glEnd();
  glColor3f(1.0f, 1.0f, 1.0f);
  hud_text(bx + 30.0f, ly, B, "domain Y axis");

  // Restore the 3D projection/modelview state.
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
  glPopMatrix();
  glEnable(GL_DEPTH_TEST);
}

// GLUT display callback. Draws, in order: an optional fine-resolution
// textured relief mesh (show_fine, full NX x NY heightmap), the rotated
// domain box with its local axes, the coarse domain surface (always
// coloured from the thermal-area source image), and finally the 2D HUD.
void display(void)
{
  int i,j,i0;
  double xtt,ytt,ztt;

  glEnable(GL_DEPTH_TEST);
  glClearColor(0.0, 0.0, 0.0, 0.0);
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

  glLoadIdentity();
  glLineWidth(1);
  glScalef(-sf,sf,sf);

  // Camera look direction from yaw/pitch (rx,ry), driven by mouse drag.
  o_x=cos(-ry/300)*sin(rx/300);
  o_y=sin(-ry/300);
  o_z=cos(-ry/300)*cos(rx/300);

  orient_x=view_x+o_x;
  orient_y=view_y+o_y;
  orient_z=view_z+o_z;

  gluLookAt(view_x,view_y,view_z,orient_x,orient_y,orient_z,0,1,0);

  glPointSize(21);
  glDisable(GL_POINT_SMOOTH);
  glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);

  // Optional full-resolution relief mesh, textured with whichever source
  // image is currently selected (tex_num, keys 1/2).
  if (show_fine==1)
    {
      for (i=0;i<NX-1;i++)
        {
          glBegin(GL_TRIANGLE_STRIP);
          for (j=0;j<NY-1;j++)
            {
              glColor3f(c_map[tex_num][i][j][0]/255.0,c_map[tex_num][i][j][1]/255.0,c_map[tex_num][i][j][2]/255.0);
              glVertex3f(ck2*dx*i,10.0*ck2*z_map[i][j],ck2*dx*j);

              glColor3f(c_map[tex_num][i+1][j][0]/255.0,c_map[tex_num][i+1][j][1]/255.0,c_map[tex_num][i+1][j][2]/255.0);
              glVertex3f(ck2*dx*(i+1),10.0*ck2*z_map[i+1][j],ck2*dx*j);
            }
          glEnd();
        }
    }

  // Resample the coarse domain mesh for the current position/rotation; this
  // also refreshes x0_0..y1_1 (domain corners) used for the box below.
  get_coarse_mesh();

  // Rotated domain boundary box (in world space, at a fixed display height).
  glColor3f(1,0,0);
  glBegin(GL_LINE_LOOP);
  glVertex3f(ck2*x0_0,ck2*8000,ck2*y0_0);
  glVertex3f(ck2*x0_1,ck2*8000,ck2*y0_1);
  glVertex3f(ck2*(x0_1+x1_1-x1_0),ck2*8000,ck2*(y0_1+y1_1-y1_0));
  glVertex3f(ck2*(x1_1),ck2*8000,ck2*(y1_1));
  glVertex3f(ck2*(x1_0),ck2*8000,ck2*(y1_0));
  glEnd();

  // City anchor point and its local X (red) / Y (green) axes.
  glPointSize(5.0);
  glBegin(GL_POINTS);
  glVertex3f(ck2*x_city,ck2*8000,ck2*y_city);
  glEnd();

  glBegin(GL_LINES);
  glColor3f(1,0,0);
  glVertex3f(ck2*x_city,ck2*8000,ck2*y_city);
  glColor3f(0,0,0);
  glVertex3f(ck2*x_city+2.0,ck2*8000,ck2*y_city);

  glColor3f(0,1,0);
  glVertex3f(ck2*x_city,ck2*8000,ck2*y_city);
  glColor3f(0,0,0);
  glVertex3f(ck2*x_city,ck2*8000,ck2*y_city+2.0);
  glEnd();

  // Main coarse domain surface, coloured from the resampled source image.
  glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
  for (i0=0;i0<NX_C-1;i0++)
    {
      glBegin(GL_TRIANGLE_STRIP);
      for (j=0;j<=NY_C;j++)
        {
          i=i0;
          xtt=x0_0 + dx0*(i*1.0/(NX_C-1))+dx1*(j*1.0/(NY_C-1));
          ytt=y0_0 + dy0*(i*1.0/(NX_C-1))+dy1*(j*1.0/(NY_C-1));
          ztt=z_map_coarse[i][j]+1;
          glColor3f(coarse_col[i][j][0],coarse_col[i][j][1],coarse_col[i][j][2]);
          glVertex3f(ck2*xtt,ck2*10.0*ztt,ck2*ytt);

          i=i0+1;
          xtt=x0_0 + dx0*(i*1.0/(NX_C-1))+dx1*(j*1.0/(NY_C-1));
          ytt=y0_0 + dy0*(i*1.0/(NX_C-1))+dy1*(j*1.0/(NY_C-1));
          ztt=z_map_coarse[i][j]+1;
          glColor3f(coarse_col[i][j][0],coarse_col[i][j][1],coarse_col[i][j][2]);
          glVertex3f(ck2*xtt,ck2*10.0*ztt,ck2*ytt);
        }
      glEnd();
    }

  glLineWidth(1.0);
  draw_hud();
  glutSwapBuffers();
}
