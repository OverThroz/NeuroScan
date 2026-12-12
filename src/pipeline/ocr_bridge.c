#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "neural_net.h"
#include "reconstruction.h"

void load_letter_to_input(const char *img_path, double *input) {
    SDL_Surface *img = IMG_Load(img_path);
    if (!img) {
        for (int i = 0; i < INPUT_SIZE; i++) input[i] = 0.0;
        return;
    }

    SDL_Surface *resized = SDL_CreateRGBSurfaceWithFormat(
        0, 28, 28, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_BlitScaled(img, NULL, resized, NULL);

    Uint32 *pixels = (Uint32 *)resized->pixels;
    for (int i = 0; i < INPUT_SIZE; i++) {
        Uint8 r, g, b, a;
        SDL_GetRGBA(pixels[i], resized->format, &r, &g, &b, &a);
        input[i] = (r < 128) ? 1.0 : 0.0;
    }

    SDL_FreeSurface(resized);
    SDL_FreeSurface(img);
}

char **build_char_matrix(int rows, int cols) {
    char **matrix = malloc(rows * sizeof(char *));
    for (int r = 0; r < rows; r++) {
        matrix[r] = malloc((cols + 1) * sizeof(char));
    }

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            char path[256];
            snprintf(path, sizeof(path), "out/grid/grid_%02d_%02d.png", r, c);

            char letter = ocr_image(path);
            matrix[r][c] = letter;
        }
        matrix[r][cols] = '\0';
    }
    return matrix;
}


