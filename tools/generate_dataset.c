#define SDL_MAIN_HANDLED
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#define IMG_SIZE 28

void write_letter(FILE *f, int label, TTF_Font *font, char letter) {
    SDL_Color col = {0, 0, 0, 255}; 
    char str[2] = {letter, '\0'};
    SDL_Surface *text = TTF_RenderText_Solid(font, str, col);
    if (!text) return;

    SDL_Surface *img = SDL_CreateRGBSurfaceWithFormat(0, IMG_SIZE, IMG_SIZE, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_FillRect(img, NULL, SDL_MapRGBA(img->format, 255, 255, 255, 255)); // Fond blanc

    // Décalage aléatoire léger (-3 à +3 pixels) pour rendre le réseau tolérant
    int ox = (rand() % 7) - 3; 
    int oy = (rand() % 7) - 3;
    SDL_Rect dest = {(IMG_SIZE - text->w)/2 + ox, (IMG_SIZE - text->h)/2 + oy, text->w, text->h};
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

int main() {
    SDL_Init(SDL_INIT_VIDEO); TTF_Init(); srand(time(NULL));
    FILE *f = fopen("dataset.txt", "w");
    
    // Un mélange de polices avec et sans empattement (serif/sans-serif)
    const char *fonts[] = {
        "C:\\Windows\\Fonts\\arial.ttf",     // Standard
        "C:\\Windows\\Fonts\\times.ttf",     // Avec empattement (serif)
        "C:\\Windows\\Fonts\\verdana.ttf",   // Très lisible
        "C:\\Windows\\Fonts\\consola.ttf",   // Police à chasse fixe (très droite)
        "C:\\Windows\\Fonts\\impact.ttf",    // Très épaisse
        "C:\\Windows\\Fonts\\tahoma.ttf",    
        "C:\\Windows\\Fonts\\trebuc.ttf",    
        "C:\\Windows\\Fonts\\comic.ttf"      // Un peu plus "manuscrite"
    };
    int num_fonts = 8;
    
    int total = 0;
    // Pour chaque lettre (A à Z)
    for (int label = 0; label < 26; label++) {
        char letter = 'A' + label;
        for (int i = 0; i < num_fonts; i++) {
            // On varie la taille de la police (de 14 à 24 pixels)
            for (int size = 14; size <= 24; size += 2) {
                TTF_Font *font = TTF_OpenFont(fonts[i], size);
                if (!font) continue;
                // On génère 5 versions (avec décalages aléatoires différents)
                for (int v = 0; v < 5; v++) { 
                    write_letter(f, label, font, letter); 
                    total++;
                }
                TTF_CloseFont(font);
            }
        }
    }
    fclose(f); TTF_Quit(); SDL_Quit();
    printf("Dataset genere : %d images (plus varie) !\n", total);
    return 0;
}
