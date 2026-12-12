#define SDL_MAIN_HANDLED
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#define IMG_SIZE 28

void write_letter(FILE *f, int label, TTF_Font *font, char letter)
{
    SDL_Color col = {0, 0, 0, 255};
    char str[2] = {letter, '\0'};
    SDL_Surface *text = TTF_RenderText_Solid(font, str, col);
    if (!text) return;

    SDL_Surface *img = SDL_CreateRGBSurfaceWithFormat(
        0, IMG_SIZE, IMG_SIZE, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_FillRect(img, NULL, SDL_MapRGBA(img->format, 255, 255, 255, 255));

    int ox = (rand() % 7) - 3;
    int oy = (rand() % 7) - 3;
    SDL_Rect dest = {
        (IMG_SIZE - text->w) / 2 + ox,
        (IMG_SIZE - text->h) / 2 + oy,
        text->w,
        text->h
    };
    SDL_BlitSurface(text, NULL, img, &dest);

    fprintf(f, "%d ", label);
    Uint32 *p = (Uint32 *)img->pixels;
    int pitch = img->pitch / 4;
    for (int y = 0; y < IMG_SIZE; y++) {
        for (int x = 0; x < IMG_SIZE; x++) {
            Uint8 r, g, b, a;
            SDL_GetRGBA(p[y * pitch + x], img->format, &r, &g, &b, &a);
            fprintf(f, "%f ", (double)r / 255.0);
        }
    }
    fprintf(f, "\n");
    SDL_FreeSurface(text);
    SDL_FreeSurface(img);
}

int main(void)
{
    SDL_Init(SDL_INIT_VIDEO);
    TTF_Init();
    srand(time(NULL));
    FILE *f = fopen("dataset.txt", "w");

    const char *fonts[] = {
        "C:\\Windows\\Fonts\\arial.ttf",
        "C:\\Windows\\Fonts\\times.ttf",
        "C:\\Windows\\Fonts\\verdana.ttf",
        "C:\\Windows\\Fonts\\consola.ttf",
        "C:\\Windows\\Fonts\\impact.ttf",
        "C:\\Windows\\Fonts\\tahoma.ttf",
        "C:\\Windows\\Fonts\\trebuc.ttf",
        "C:\\Windows\\Fonts\\comic.ttf"
    };
    int num_fonts = 8;

    int total = 0;
    for (int label = 0; label < 26; label++) {
        char letter = 'A' + label;
        for (int i = 0; i < num_fonts; i++) {
            for (int size = 14; size <= 24; size += 2) {
                TTF_Font *font = TTF_OpenFont(fonts[i], size);
                if (!font) continue;
                for (int v = 0; v < 5; v++) {
                    write_letter(f, label, font, letter);
                    total++;
                }
                TTF_CloseFont(font);
            }
        }
    }
    fclose(f);
    TTF_Quit();
    SDL_Quit();
    printf("Dataset genere : %d images (plus varie) !\n", total);
    return 0;
}


