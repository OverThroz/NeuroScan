/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Louis
** Role   : Grid, word list, and character cell segmentation
*/

#ifndef SEGMENTATION_H
#define SEGMENTATION_H

#include <SDL2/SDL.h>

/*
** Axis-aligned bounding box in pixel coordinates.
*/
struct box {
    int x;
    int y;
    int w;
    int h;
};

/*
** Locates the main letter grid bounding box on a binarized surface.
** Returns 0 on success and fills *grid, or -1 if no grid is detected.
*/
int seg_find_grid(SDL_Surface *bw, struct box *grid);

/*
** Subdivides a detected grid bounding box into a uniform rows x cols matrix
** of cell boxes. Returns a dynamically allocated array of (rows * cols) boxes.
*/
struct box *seg_grid_cells(SDL_Surface *bw, struct box grid,
                           int *rows, int *cols);

/*
** Crops the region defined by box b from src and saves it as a PNG file.
** Returns 0 on success, -1 on failure.
*/
int seg_save_box(SDL_Surface *src, struct box b, const char *path);

/*
** Locates the word list region relative to the detected grid bounding box.
** Returns 0 on success and fills *list, or -1 if not found.
*/
int seg_find_list(SDL_Surface *bw, struct box grid, struct box *list);

/*
** Removes the noise around the grid: every black blob outside the grid
** that is not letter-sized (too small or too tall), or that starts right
** next to the grid (pieces of lines), is painted white.
** Returns 0, or -1 if memory allocation fails.
*/
int seg_clean_list(SDL_Surface *bw, struct box grid, int cell_h);

/*
** Splits the word list area into vertical columns of words.
** Returns a newly allocated array of column boxes and sets *count.
*/
struct box *seg_find_word_columns(SDL_Surface *bw, struct box list_area,
                                  size_t *count);

/*
** Detects grid cells using projection profiles to handle irregular spacing.
** Returns a dynamically allocated array of cell boxes and sets *rows and *cols.
*/
struct box *seg_adaptive_cells(SDL_Surface *bw, struct box grid,
                               int *rows, int *cols);

/*
** Splits a region horizontally into individual text line boxes.
** Returns a dynamically allocated array of row boxes and sets *count.
*/
struct box *seg_split_rows(SDL_Surface *bw, struct box area, size_t *count);



/*
** Splits a text line box vertically into individual character boxes.
** Returns a dynamically allocated array of character boxes and sets *count.
*/
struct box *seg_split_cols(SDL_Surface *bw, struct box area, size_t *count);

#endif /* SEGMENTATION_H */



