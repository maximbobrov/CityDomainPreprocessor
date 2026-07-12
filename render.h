#ifndef RENDER_H
#define RENDER_H

#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>

// GLUT display callback: draws the 3D scene (terrain, domain box, axes)
// followed by a 2D HUD overlay (status, controls, colour legend).
void display(void);

#endif
