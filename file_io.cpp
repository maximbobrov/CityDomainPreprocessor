#include <stdio.h>
#include <stdlib.h>
#include <png.h>
#include <math.h>

#include "globals.h"
#include "file_io.h"

void load_map(char* name)
{
  int i,j;
  FILE *file;
  char mystring[100];

  file=fopen(name,"r");

  // Skip the fixed 6-line text header.
  for (i=0;i<6;i++)
    fgets(mystring, 100, file);

  for (i=0;i<NX;i++)
    for (j=0;j<NY;j++)
      fscanf(file,"%lf \n",&(z_map[NX-1-i][j]));

  fclose(file);
}

void export_z_map()
{
  int i,ii,j,k;
  FILE *file;
  double max_height,vel_scale=0.0;

  double t[8];

  // One-hot encode each coarse cell's thermal-area marker, then smooth the
  // resulting per-marker indicator fields with a couple of weighted-average
  // passes (bb = corner weight of a 3x3 stencil normalized to a von Neumann
  // + diagonal neighbourhood) so area boundaries aren't perfectly sharp.
  for(i=0;i<=NX_C;i++)
    for (j=0;j<=NY_C;j++)
      for(k=0;k<mark_num;k++)
        abc_map_coarse[i][j][k] = (coarse_marker[i][j]==k) ? 1.0 : 0.0;

  double bb=1.0-sqrt(2.0)*0.5;

  for(i=1;i<=NX_C-1;i++)
    for (j=1;j<=NY_C-1;j++)
      for (ii=0;ii<mark_num;ii++)
        abc_map_coarse2[i][j][ii]=(1.0/(1+4.0*0.5+4.0*bb))*
          (bb *abc_map_coarse[i-1][j+1][ii]+0.5*abc_map_coarse[i][j+1][ii]+ bb*abc_map_coarse[i+1][j+1][ii]+
           0.5*abc_map_coarse[i-1][j  ][ii]+    abc_map_coarse[i][j  ][ii]+0.5*abc_map_coarse[i+1][j  ][ii]+
           bb* abc_map_coarse[i-1][j-1][ii]+0.5*abc_map_coarse[i][j-1][ii]+ bb*abc_map_coarse[i+1][j-1][ii]);

  for(i=1;i<=NX_C-1;i++)
    for (j=1;j<=NY_C-1;j++)
      for (ii=0;ii<mark_num;ii++)
        abc_map_coarse[i][j][ii]=(1.0/(1+4.0*0.5+4.0*bb))*
          (bb *abc_map_coarse2[i-1][j+1][ii]+0.5*abc_map_coarse2[i][j+1][ii]+ bb*abc_map_coarse2[i+1][j+1][ii]+
           0.5*abc_map_coarse2[i-1][j  ][ii]+    abc_map_coarse2[i][j  ][ii]+0.5*abc_map_coarse2[i+1][j  ][ii]+
           bb* abc_map_coarse2[i-1][j-1][ii]+0.5*abc_map_coarse2[i][j-1][ii]+ bb*abc_map_coarse2[i+1][j-1][ii]);

  // Reference surface temperature per marker (deg C), used only to build
  // temp_coarse for inspection; the actual per-marker BC values are written
  // out separately below (currently all zero, filled in by hand downstream).
  t[0]=0; t[1]=10; t[2]=20; t[3]=30;

  for(i=1;i<=NX_C-1;i++)
    for (j=1;j<=NY_C-1;j++)
      {
        temp_coarse[i][j]=0.0;
        for (ii=0;ii<mark_num;ii++)
          temp_coarse[i][j]+=abc_map_coarse[i][j][ii]*t[ii];
      }

  // Domain/boundary-condition file for the downstream solver.
  file=fopen("out/GROUND","w");

  fprintf(file," %f %f %f %f |river velocity   city_roughness river_rough ground_rough \n", 0.0,0.001,0.001,0.001);
  fprintf(file," %d  |quantity of thermal areas \n", mark_num );

  for (i=0;i<mark_num;i++)
    fprintf(file," %d %lf %lf  | bc_type temp vartemp of area number %d   \n", 41,0.0,0.0,i);

  fprintf(file," %f %f %f |conc on factory plants streets \n", 0.0,0.0,0.0);
  fprintf(file," %f %f %f |con_fluct amplitude of factory plants streets \n", 0.0,0.0,0.0);
  fprintf(file," %f |time between sunrize and sunset in simulation time units \n", 100.0);
  fprintf(file," %d |number of points in temp_z_profile \n", 5);
  fprintf(file,"    %f %f \n  %f %f \n %f %f \n %f %f \n  %f %f   |z coordinates for profile |temperatures for profile \n"
          ,0.0,5.0,0.5,5.0,0.75,8.0,1.0,8.0,100.0,8.0);
  fprintf(file," %d |number of points in day time temp veriation profile \n", 5);
  fprintf(file,"    %f %f \n  %f %f \n %f %f \n %f %f \n  %f %f   |z coordinates for profile |temperatures for profile \n"
          ,-10.0, 0.0,  0.0, 0.0,  0.5, 1.0,  1.0, 0.0, 100.0 ,0.0);

  for(i=2;i<=NX_C-1;i++)
    for (j=2;j<=NY_C-1;j++)
      {
        fprintf(file,"     %E   %E   %E  %d" , vel_scale*vel_coarse[i][j].x,vel_scale*vel_coarse[i][j].y,vel_scale*vel_coarse[i][j].z,coarse_marker[i][j]);
        for (k=0;k<mark_num;k++)
          fprintf(file," %E",abc_map_coarse[i][j][k]);
        fprintf(file,"  %E   %d     | I= %d J= %d \n", conc_coarse[i][j],conc_marker[i][j],i,j);
      }

  fclose(file);

  // Normalized coarse height map for the same downstream solver.
  max_height=4000.0; // vertical extent of the domain in meters
  file=fopen("out/ZCASE1-1.CSV","w");

  for (j=0;j<NY_C-1;j++)
    for (i=0;i<NX_C-1;i++)
      fprintf(file,"%f\n",z_map_coarse[i][j]*120.0/max_height);

  fclose(file);
}

GLuint png_texture_load(const char * file_name, int * width, int * height, int c_num)
{
    png_byte header[8];

    FILE *fp = fopen(file_name, "rb");
    if (fp == 0)
    {
        perror(file_name);
        return 0;
    }

    // read the header
    fread(header, 1, 8, fp);

    if (png_sig_cmp(header, 0, 8))
    {
        fprintf(stderr, "error: %s is not a PNG.\n", file_name);
        fclose(fp);
        return 0;
    }

    png_structp png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png_ptr)
    {
        fprintf(stderr, "error: png_create_read_struct returned 0.\n");
        fclose(fp);
        return 0;
    }

    // create png info struct
    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr)
    {
        fprintf(stderr, "error: png_create_info_struct returned 0.\n");
        png_destroy_read_struct(&png_ptr, (png_infopp)NULL, (png_infopp)NULL);
        fclose(fp);
        return 0;
    }

    // create png info struct
    png_infop end_info = png_create_info_struct(png_ptr);
    if (!end_info)
    {
        fprintf(stderr, "error: png_create_info_struct returned 0.\n");
        png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp) NULL);
        fclose(fp);
        return 0;
    }

    // the code in this if statement gets called if libpng encounters an error
    if (setjmp(png_jmpbuf(png_ptr))) {
        fprintf(stderr, "error from libpng\n");
        png_destroy_read_struct(&png_ptr, &info_ptr, &end_info);
        fclose(fp);
        return 0;
    }

    // init png reading
    png_init_io(png_ptr, fp);

    // let libpng know you already read the first 8 bytes
    png_set_sig_bytes(png_ptr, 8);

    // read all the info up to the image data
    png_read_info(png_ptr, info_ptr);

    // variables to pass to get info
    int bit_depth, color_type;
    png_uint_32 temp_width, temp_height;

    // get info about png
    png_get_IHDR(png_ptr, info_ptr, &temp_width, &temp_height, &bit_depth, &color_type,
        NULL, NULL, NULL);

    if (width){ *width = temp_width; }
    if (height){ *height = temp_height; }

    // Update the png info struct.
    png_read_update_info(png_ptr, info_ptr);

    // Row size in bytes, rounded up to a 4-byte boundary as glTexImage2D expects.
    int rowbytes = png_get_rowbytes(png_ptr, info_ptr);
    rowbytes += 3 - ((rowbytes-1) % 4);

    // Allocate the image as one big block for libpng to fill in.
    png_byte * image_data;
    image_data = (png_byte*) (malloc(rowbytes * temp_height * sizeof(png_byte)+15));
    if (image_data == NULL)
    {
        fprintf(stderr, "error: could not allocate memory for PNG image data\n");
        png_destroy_read_struct(&png_ptr, &info_ptr, &end_info);
        fclose(fp);
        return 0;
    }

    // row_pointers points libpng at each row's offset within image_data,
    // reading rows bottom-to-top so the result matches OpenGL's convention.
    png_bytep * row_pointers = (png_bytep*) (malloc(temp_height * sizeof(png_bytep)));
    if (row_pointers == NULL)
    {
        fprintf(stderr, "error: could not allocate memory for PNG row pointers\n");
        png_destroy_read_struct(&png_ptr, &info_ptr, &end_info);
        free(image_data);
        fclose(fp);
        return 0;
    }

    int i,j;
    for (i = 0; i < temp_height; i++)
    {
        row_pointers[temp_height - 1 - i] = image_data + i * rowbytes;
    }

    png_read_image(png_ptr, row_pointers);

    for (i=0;i<*width;i++)
      for(j=0;j<*height;j++)
        {
          c_map[c_num][j][i][0]=image_data[(j*(*width)+i)*3    ];
          c_map[c_num][j][i][1]=image_data[(j*(*width)+i)*3 + 1];
          c_map[c_num][j][i][2]=image_data[(j*(*width)+i)*3 + 2];
        }

    png_destroy_read_struct(&png_ptr, &info_ptr, &end_info);
    free(image_data);
    free(row_pointers);
    fclose(fp);
    return 1;
}
