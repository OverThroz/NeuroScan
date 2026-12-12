#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "image.h"
#include "preprocessing.h"
#include "segmentation.h"

// Resizes a given surface to 28x28 pixels (expected by the neural network)
SDL_Surface *resize_to_28(SDL_Surface *src) {
    SDL_Surface *res = SDL_CreateRGBSurfaceWithFormat(0, 28, 28, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_BlitScaled(src, NULL, res, NULL);
    return res;
}

// Processes one image: binarize, rotate, find grid, extract cells, and save them
void process_image(const char *path, int img_index) {
    SDL_Surface *img = image_load(path);
    if (!img) {
        printf("Error loading: %s\n", path);
        return;
    }

    // Apply preprocessing
    SDL_Surface *bw = binarize_image(img);
    SDL_Surface *clean = auto_rotate(bw);

    struct box grid;
    if (seg_find_grid(clean, &grid) != 0) {
        printf("Grid not found in: %s\n", path);
        SDL_FreeSurface(img); SDL_FreeSurface(bw); SDL_FreeSurface(clean);
        return;
    }

    int rows, cols;
    struct box *cells = seg_adaptive_cells(clean, grid, &rows, &cols);
    
    if (cells) {
        for (int i = 0; i < rows * cols; i++) {
            // Extract the cell from the clean image
            SDL_Surface *cell_img = SDL_CreateRGBSurfaceWithFormat(0, cells[i].w, cells[i].h, 32, SDL_PIXELFORMAT_ARGB8888);
            SDL_Rect r = {cells[i].x, cells[i].y, cells[i].w, cells[i].h};
            SDL_BlitSurface(clean, &r, cell_img, NULL);
            
            // Resize to 28x28 for the network
            SDL_Surface *small = resize_to_28(cell_img);
            
            // Save the cell
            char out_path[256];
            sprintf(out_path, "raw_cells/img%d_cell%d.png", img_index, i);
            image_save(small, out_path);
            
            SDL_FreeSurface(small);
            SDL_FreeSurface(cell_img);
        }
        free(cells);
    }

    SDL_FreeSurface(img); SDL_FreeSurface(bw); SDL_FreeSurface(clean);
}

int main(int argc, char *argv[]) { (void)argc; (void)argv;
    image_init();
    
    // CRUCIAL: Create the "raw_cells" folder manually in your file explorer before running this!

    // Process all 6 images using their exact filenames
    process_image("tests/demo_images/level_1_image_1.png", 1);
    process_image("tests/demo_images/level_1_image_2.png", 2);
    process_image("tests/demo_images/level_2_image_1.png", 3);
    process_image("tests/demo_images/level_2_image_2.png", 4);
    process_image("tests/demo_images/level_3_image_1.png", 5);
    process_image("tests/demo_images/level_3_image_2.png", 6);

    image_quit();
    return 0;
}
