/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Louis
** Role   : Image loading and saving utilities (SDL_image wrapper)
*/

#ifndef IMAGE_H
#define IMAGE_H

#include <SDL2/SDL.h>

/*
** Initializes SDL_image with PNG and JPG format support.
** Returns 0 on success, -1 on failure.
*/
int image_init(void);

/*
** Loads an image from 'path' and converts it to SDL_PIXELFORMAT_ARGB8888.
** Returns a newly allocated SDL_Surface (caller must free), or NULL on error.
*/
SDL_Surface *image_load(const char *path);

/*
** Saves 'surface' as a PNG image at 'path'.
** Returns 0 on success, -1 on failure.
*/
int image_save(SDL_Surface *surface, const char *path);

/*
** Shuts down the SDL_image subsystem and releases internal resources.
*/
void image_quit(void);

#endif /* IMAGE_H */


