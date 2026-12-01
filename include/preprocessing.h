/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Ibrahim
** Role   : Image preprocessing (Grayscale, Binarization, Rotation)
*/

#ifndef PREPROCESSING_H
#define PREPROCESSING_H

#include <SDL2/SDL.h>

SDL_Surface *convert_to_grayscale(SDL_Surface *image);
SDL_Surface *binarize_image(SDL_Surface *image);
SDL_Surface *rotate_image(SDL_Surface *image, double angle_degrees);

SDL_Surface *histogram_equalization(SDL_Surface *image);
SDL_Surface *median_filter(SDL_Surface *image, int radius);
double detect_skew_angle(SDL_Surface *bw);
SDL_Surface *auto_rotate(SDL_Surface *image);

#endif // PREPROCESSING_H

