#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include "image.h"

int main(int argc, char *argv[]) { (void)argc; (void)argv;
    image_init(); 
    
    FILE *dataset = fopen("dataset.txt", "w");
    if (!dataset) return 1;

    char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    for (int label = 0; label < 26; label++) {
        char folder_path[256];
        sprintf(folder_path, "raw_cells/%c", alphabet[label]);

        DIR *dir = opendir(folder_path);
        if (!dir) continue;

        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            // Skip "." and ".." directories
            if (entry->d_name[0] == '.') continue; 

            char file_path[512];
            sprintf(file_path, "%s/%s", folder_path, entry->d_name);
            
            // Load the image using our custom wrapper
            SDL_Surface *img = image_load(file_path); 
            if (!img) continue;

            Uint32 *pixels = (Uint32 *)img->pixels;

            // Write the label (0 for A, 1 for B, etc.)
            fprintf(dataset, "%d ", label); 
            
            // Write the 784 pixels (28x28) normalized between 0.0 and 1.0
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

    fclose(dataset);
    image_quit();
    printf("Dataset generated successfully!\n");
    return 0;
}
