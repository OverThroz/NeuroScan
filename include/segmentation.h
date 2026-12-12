#ifndef SEGMENTATION_H
#define SEGMENTATION_H

#include <SDL2/SDL.h>

struct box {
    int x;
    int y;
    int w;
    int h;
};

int seg_find_grid(SDL_Surface *bw, struct box *grid);
struct box *seg_grid_cells(SDL_Surface *bw, struct box grid, int *rows, int *cols);
int seg_save_box(SDL_Surface *src, struct box b, const char *path);
int seg_find_list(SDL_Surface *bw, struct box grid, struct box *list);

struct box *seg_find_word_columns(SDL_Surface *bw, struct box list_area, size_t *count);
struct box *seg_adaptive_cells(SDL_Surface *bw, struct box grid, int *rows, int *cols);

struct box *seg_split_rows(SDL_Surface *bw, struct box area, size_t *count);
struct box *seg_split_cols(SDL_Surface *bw, struct box area, size_t *count);

#endif // SEGMENTATION_H
