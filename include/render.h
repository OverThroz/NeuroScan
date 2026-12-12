/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Maxime
** Role   : Bridge between Solver and GUI (Rendering calculation)
*/

#ifndef RENDER_H
#define RENDER_H

#include <SDL2/SDL.h>

#include "wordposition.h"

/*
** Bounding Box used by the GUI to draw ellipses.
** Uses doubles for precision. Angle is in radians (0 = horizontal).
*/
typedef struct {
    double x, y;       /* Top-left corner */
    double w, h;       /* Box width and height */
    double angle;      /* Rotation in radians */
} BBox;

/*
** Represents the grid position and cell dimensions in the source image.
*/
typedef struct {
    double origin_x;   /* X coordinate of the grid's top-left corner */
    double origin_y;   /* Y coordinate of the grid's top-left corner */
    double cell_w;     /* Width of a cell in pixels */
    double cell_h;     /* Height of a cell in pixels */
} GridGeom;

/*
** Calculates the pixel bounding box for a found word.
** Computes the word center, letter span, and atan2() rotation angle.
*/
BBox calc_word_box(WordPosition pos, GridGeom geom);

/*
** Draws the outline of the ellipse inscribed in 'box' on 'image',
** rotated by box.angle around its center (3-pixel thick line).
*/
void draw_word_ellipse(SDL_Surface *image, BBox box, Uint32 color);

/*
** Draws a capsule (two parallel lines joined by two half-circles)
** around a word between centers (x0, y0) and (x1, y1) with radius r.
*/
void draw_capsule(SDL_Surface *img, double x0, double y0,
                  double x1, double y1, double r, Uint32 color);

#endif /* RENDER_H */


