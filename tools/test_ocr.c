#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "image.h"
#include "neural_net.h"
#include <SDL2/SDL.h>

void surface_to_input(SDL_Surface *img, double *input) {
    SDL_Surface *conv = SDL_ConvertSurfaceFormat(img, SDL_PIXELFORMAT_ARGB8888, 0);
    Uint32 *pixels = (Uint32 *)conv->pixels;
    int pitch = conv->pitch / 4;

    int min_x = 28, max_x = 0, min_y = 28, max_y = 0;
    for (int y = 0; y < 28; y++) {
        for (int x = 0; x < 28; x++) {
            Uint8 r, g, b, a;
            SDL_GetRGBA(pixels[y * pitch + x], conv->format, &r, &g, &b, &a);
            if (r < 128) {
                if (x < min_x) min_x = x;
                if (x > max_x) max_x = x;
                if (y < min_y) min_y = y;
                if (y > max_y) max_y = y;
            }
        }
    }

    if (max_x < min_x || max_y < min_y) {
        for(int i=0; i<784; i++) input[i] = 1.0;
        SDL_FreeSurface(conv);
        return;
    }

    int shift_x = 14 - (min_x + max_x) / 2;
    int shift_y = 14 - (min_y + max_y) / 2;

    for (int y = 0; y < 28; y++) {
        for (int x = 0; x < 28; x++) {
            int nx = x - shift_x;
            int ny = y - shift_y;
            if (nx >= 0 && nx < 28 && ny >= 0 && ny < 28) {
                Uint8 r, g, b, a;
                SDL_GetRGBA(pixels[ny * pitch + nx], conv->format, &r, &g, &b, &a);
                input[y * 28 + x] = (double)r / 255.0;
            } else {
                input[y * 28 + x] = 1.0;
            }
        }
    }
    SDL_FreeSurface(conv);
}

int main(int argc, char *argv[]) { (void)argc; (void)argv;
    if (argc != 2) { printf("Usage: %s <image>\n", argv[0]); return 1; }
    image_init();

    NeuralNetwork *nn = nn_load("weights.bin");
    if (!nn) { printf("Error loading weights.bin\n"); return 1; }

    SDL_Surface *img = image_load(argv[1]);
    if (!img) { printf("Error loading image\n"); return 1; }

    double input[INPUT_SIZE];
    surface_to_input(img, input);

    // AFFICHAGE ASCII POUR VÉRIFIER CE QUE LE RÉSEAU VOIT
    printf("\n--- WHAT THE NETWORK SEES ---\n");
    for (int y = 0; y < 28; y++) {
        for (int x = 0; x < 28; x++) {
            double v = input[y * 28 + x];
            if (v < 0.3) printf("#");      // Pixel très noir
            else if (v < 0.7) printf("+"); // Pixel gris (bruit)
            else printf(".");              // Fond blanc
        }
        printf("\n");
    }
    printf("----------------------------\n");

    double confidence;
    char pred = nn_predict(nn, input, &confidence);

    printf("Predicted Letter : %c (Confidence: %.2f%%)\n", pred, confidence * 100.0);

    SDL_FreeSurface(img); nn_free(nn); image_quit();
    return 0;
}
