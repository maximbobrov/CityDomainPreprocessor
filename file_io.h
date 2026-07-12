// Loading the input height map / textures, and exporting the domain
// (currently unused, kept for a future downstream CFD export format).

#ifndef FILE_IO_H
#define FILE_IO_H
#include <GL/glut.h>

// Reads an NX x NY ASCII height map (6-line header, then one value per
// point) into z_map[][], flipping the X axis.
void load_map(char * name);

// Loads a PNG file into c_map[c_num][][][], resizing *width/*height to the
// image dimensions. Returns 1 on success, 0 on failure.
GLuint png_texture_load(const char * file_name,int * width, int * height, int c_num);

// Writes the coarse domain (thermal areas, river/city markers, normalized
// heights) to out/GROUND and out/ZCASE1-1.CSV for a downstream solver.
// Not currently called from main() — the export format predates the
// present marker scheme and needs revisiting before reuse.
void export_z_map();
#endif
