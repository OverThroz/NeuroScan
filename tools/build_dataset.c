#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include "image.h"

int main(int argc, char *argv[]) {
    image_init(); 
    FILE *dataset = fopen("dataset.txt", "a");
    if (!dataset) return 1;

    char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    const char *folders[] = {"raw_cells", "raw_cells_list"};

    for (int f = 0; f < 2; f++) {
        for (int label = 0; label < 26; label++) {
            char folder_path[256];
            sprintf(folder_path, "%s/%c", folders[f], alphabet[label]);

            DIR *dir = opendir(folder_path);
            if (!dir) continue;

            struct dirent *entry;
            while ((entry = readdir(dir)) != NULL) {
                if (entry->d_name[0] == '.') continue; 

                char file_path[512];
                sprintf(file_path, "%s/%s", folder_path, entry->d_name);
                
                SDL_Surface *img = image_load(file_path); 
                if (!img) continue;

                Uint32 *pixels = (Uint32 *)img->pixels;
                fprintf(dataset, "%d ", label); 
                
                for (int i = 0; i < 28 * 28; i++) {
                    Uint8 r, g, b, a;
                    SDL_GetRGBA(pixels[i], img->format, &r, &g, &b, &a);
                    double val = (double)r / 255.0;
                    fprintf(dataset, "%f ", val);
                }
                fprintf(dataset, "\n");
                SDL_FreeSurface(img);
            }
            closedir(dir);
        }
    }

    fclose(dataset);
    image_quit();
    printf("Dataset updated!\n");
    return 0;
}