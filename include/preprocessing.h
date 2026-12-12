/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Ibrahima
** Role   : Image preprocessing (Grayscale, Binarization, Rotation, Filtering)
*/

#ifndef PREPROCESSING_H
#define PREPROCESSING_H

#include <SDL2/SDL.h>

/*
** Converts an RGB/ARGB SDL_Surface into an 8-bit luminance grayscale surface.
** Returns a newly allocated SDL_Surface, or NULL on error.
*/
SDL_Surface *convert_to_grayscale(SDL_Surface *image);

/*
** Binarizes a grayscale surface using Otsu's global thresholding method.
** Returns a new black-and-white SDL_Surface, or NULL on error.
*/
SDL_Surface *binarize_image(SDL_Surface *image);

/*
** Rotates an image clockwise by angle_degrees around its center using
** bilinear interpolation. Returns a new SDL_Surface, or NULL on error.
*/
SDL_Surface *rotate_image(SDL_Surface *image, double angle_degrees);

/*
** Enhances image contrast by equalizing the cumulative pixel intensity
** histogram. Returns a newly allocated SDL_Surface, or NULL on error.
*/
SDL_Surface *histogram_equalization(SDL_Surface *image);

/*
** Applies a 2D median filter of given pixel radius to remove salt-and-pepper
** noise while preserving edges. Returns a new SDL_Surface, or NULL on error.
*/
SDL_Surface *median_filter(SDL_Surface *image, int radius);

/*
** Estimates the document skew angle (in degrees) from a binary surface
** using projection profile variance maximization.
*/
double detect_skew_angle(SDL_Surface *bw);

/*
** Automatically detects the skew angle of an image and returns a deskewed
** copy. Returns NULL on error.
*/
SDL_Surface *auto_rotate(SDL_Surface *image);

#endif /* PREPROCESSING_H */


