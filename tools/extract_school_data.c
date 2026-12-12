#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "image.h"
#include "preprocessing.h"
#include "segmentation.h"
#include "neural_net.h"

SDL_Surface *resize_to_28(SDL_Surface *src) {
    SDL_Surface *res = SDL_CreateRGBSurfaceWithFormat(0, 28, 28, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_BlitScaled(src, NULL, res, NULL);
    return res;
}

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
                if (x < min_x) min_x = x; if (x > max_x) max_x = x;
                if (y < min_y) min_y = y; if (y > max_y) max_y = y;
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

void process_grid(SDL_Surface *img, const char *img_name, NeuralNetwork *nn) {
    SDL_Surface *bw = binarize_image(img);
    SDL_Surface *clean = auto_rotate(bw);
    struct box grid;
    
    if (seg_find_grid(clean, &grid) != 0) { 
        printf("  [Grid not found]\n"); 
        if (clean != bw) SDL_FreeSurface(clean);
        SDL_FreeSurface(bw);
        return; 
    }

    int rows, cols;
    struct box *cells = seg_adaptive_cells(clean, grid, &rows, &cols);
    if (!cells) { 
        printf("  [Cells not found]\n");
        if (clean != bw) SDL_FreeSurface(clean);
        SDL_FreeSurface(bw);
        return; 
    }

    for (int i = 0; i < rows * cols; i++) {
        SDL_Surface *cell_img = SDL_CreateRGBSurfaceWithFormat(0, cells[i].w, cells[i].h, 32, SDL_PIXELFORMAT_ARGB8888);
        SDL_Rect r = {cells[i].x, cells[i].y, cells[i].w, cells[i].h};
        SDL_BlitSurface(clean, &r, cell_img, NULL);
        SDL_Surface *small = resize_to_28(cell_img);
        
        double input[INPUT_SIZE];
        surface_to_input(small, input);
        
        double confidence;
        char letter = nn_predict(nn, input, &confidence);
        
        if (confidence > 0.80 && letter >= 'A' && letter <= 'Z') {
            char path[256];
            sprintf(path, "raw_cells/%c/%s_cell%d.png", letter, img_name, i);
            image_save(small, path);
        }
        
        SDL_FreeSurface(small);
        SDL_FreeSurface(cell_img);
    }
    printf("  [Grid processed: %d cells saved/checked]\n", rows * cols);
    
    free(cells);
    if (clean != bw) SDL_FreeSurface(clean);
    SDL_FreeSurface(bw);
}

void process_wordlist(SDL_Surface *img, const char **words, int num_words, const char *img_name) {
    SDL_Surface *bw = binarize_image(img);
    SDL_Surface *clean = auto_rotate(bw);
    struct box grid;
    
    if (seg_find_grid(clean, &grid) != 0) {
        if (clean != bw) SDL_FreeSurface(clean);
        SDL_FreeSurface(bw);
        return;
    }
    
    struct box list_area;
    if (seg_find_list(clean, grid, &list_area) != 0) {
        printf("  [List area not found]\n");
        if (clean != bw) SDL_FreeSurface(clean);
        SDL_FreeSurface(bw);
        return;
    }

    size_t num_lines = 0;
    struct box *word_boxes = seg_split_rows(clean, list_area, &num_lines);
    
    printf("  [Wordlist] Found %zu lines (expected %d)\n", num_lines, num_words);

    for (size_t i = 0; i < num_lines && i < (size_t)num_words; i++) {
        size_t num_letters = 0;
        struct box *letter_boxes = seg_split_cols(clean, word_boxes[i], &num_letters);
        int expected_len = strlen(words[i]);
        
        if (num_letters != (size_t)expected_len) {
            printf("    [SKIP] '%s': found %zu letters, expected %d\n", words[i], num_letters, expected_len);
            free(letter_boxes);
            continue;
        }

        for (size_t j = 0; j < num_letters; j++) {
            char letter = words[i][j];
            if (letter < 'A' || letter > 'Z') continue; 

            SDL_Surface *cell_img = SDL_CreateRGBSurfaceWithFormat(0, letter_boxes[j].w, letter_boxes[j].h, 32, SDL_PIXELFORMAT_ARGB8888);
            SDL_Rect r = {letter_boxes[j].x, letter_boxes[j].y, letter_boxes[j].w, letter_boxes[j].h};
            SDL_BlitSurface(clean, &r, cell_img, NULL);
            SDL_Surface *small = resize_to_28(cell_img);

            char path[256];
            sprintf(path, "raw_cells_list/%c/word%zu_letter%zu.png", letter, i, j);
            image_save(small, path);

            SDL_FreeSurface(small);
            SDL_FreeSurface(cell_img);
        }
        printf("    [OK] Saved '%s'\n", words[i]);
        free(letter_boxes);
    }
    free(word_boxes);
    if (clean != bw) SDL_FreeSurface(clean);
    SDL_FreeSurface(bw);
}

int main(int argc, char *argv[]) {
    image_init();
    
    NeuralNetwork *nn = nn_load("weights.bin");
    if (!nn) { printf("Error loading weights.bin\n"); return 1; }
    
    const char *l1_1_w[] = {"IMAGINE", "RELAX", "COOL", "RESTING", "BREATHE", "EASY", "TENSION", "STRESS", "CALM"};
    const char *l1_2_w[] = {"CAMPAIGNS", "ULAA", "CRM", "ONE", "DESK", "SURVEY", "CREATOR", "BOOKS", "PEOPLE", "MAIL", "SALESIQ", "WORKDRIVE", "CLIQ"};
    const char *l2_1_w[] = {"TROPIC", "BEACH", "SUMMER", "HOLIDAY", "SAND", "BALL", "TAN", "RELAX", "SUN", "FUN"};
    const char *l2_2_w[] = {"HELLO", "WORLD", "RUST", "PHP", "JAVA", "ASSEMBLY", "PYTHON", "HTML", "MOJO", "BASIC"};
    const char *l3_1_w[] = {"TINTINNABULATION", "DISCOMBOBULATED", "OMPHALOSKEPSIS", "PROPRIOCEPTION", "TATTERDEMALION", "PUSILLANIMOUS", "CRYPTOMNESIA", "DEFENESTRATE", "PANGLOSSIAN", "ERYTHRISMAL", "PALINDROME", "ENERVATING", "PALIMPSEST", "SPELUNKING", "TERMAGANT", "SUSURRUS", "ESTIVATE", "SPANGHEW", "FRIPPET", "SYZYGY", "TMESIS"};
    const char *l3_2_w[] = {"FLAMINGO", "KIWI", "TURKEY", "CARDINAL", "PARROT", "TOUCAN", "PELICAN", "PEACOCK", "PIGEON", "SEAGULL", "SWAN", "EAGLE"};

    const char *files[] = {
        "tests/demo_images/level_1_image_1.png",
        "tests/demo_images/level_1_image_2.png"
    };
    
    const char **word_lists[] = {l1_1_w, l1_2_w};
    int word_counts[] = {9, 13};
    const char *names[] = {"l1_1", "l1_2"};

    for (int i = 0; i < 2; i++) { // On boucle que sur 2 images
        SDL_Surface *img = image_load(files[i]);
        if (img) {
            printf("\nProcessing %s...\n", files[i]);
            process_grid(img, names[i], nn);
            process_wordlist(img, word_lists[i], word_counts[i], names[i]);
            SDL_FreeSurface(img);
        }
    }
    }