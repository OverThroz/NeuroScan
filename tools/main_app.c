#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "image.h"
#include "preprocessing.h"
#include "segmentation.h"
#include "neural_net.h"
#include "reconstruction.h"
#include "solver.h"
#include "render.h"

void load_letter_to_input(const char *img_path, double *input);
char **build_char_matrix(int rows, int cols);
int draw_and_save(SDL_Surface *image, WordResult *results, int count,
                  GridGeom geom, const char *out_path);

int main(int argc, char **argv)
{
    if (argc != 2) {
        printf("Usage: %s <image.png>\n", argv[0]);
        return 1;
    }

    printf("--- 1. Chargement de l'image ---\n");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    if (image_init() != 0) return 1;

    SDL_Surface *img = image_load(argv[1]);
    if (!img) return 1;

    printf("--- 2. Binarisation ---\n");
    SDL_Surface *bw = binarize_image(img);
    image_save(bw, "debug_bw.png");

    printf("--- 3. Segmentation de la grille ---\n");
    struct box grid_box;
    if (seg_find_grid(bw, &grid_box) != 0) {
        printf("Erreur: Grille non trouvee.\n");
        return 1;
    }

    int rows = 0;
    int cols = 0;
    struct box *cells = seg_grid_cells(bw, grid_box, &rows, &cols);
    if (!cells) {
        printf("Erreur: Impossible de decouper la grille.\n");
        return 1;
    }

    printf("Generation des images de lettres dans out/grid... (%dx%d)\n",
           rows, cols);
    mkdir("out", 0777);
    mkdir("out/grid", 0777);

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            char path[128];
            snprintf(path, sizeof(path), "out/grid/grid_%02d_%02d.png", r, c);
            seg_save_box(bw, cells[r * cols + c], path);
        }
    }
    free(cells);

    printf("--- 4. OCR (Reseau de neurones) ---\n");
    char **matrix = build_char_matrix(rows, cols);

    printf("--- 5. Reconstruction et Correction OCR ---\n");
    Grid *game_grid = recon_grid(matrix, rows, cols);
    recon_fix_ocr(game_grid);
    grid_print(game_grid);

    printf("--- 6. Resolution (Solver) ---\n");
    char *words[3] = { "IMAGINE", "RELAX", "COOL" };
    WordList *wl = recon_wordlist(words, 3);
    WordResult *results = solver_solve_all(game_grid, wl);

    printf("--- 7. Rendu et Sauvegarde ---\n");
    GridGeom geom = {
        grid_box.x, grid_box.y, grid_box.w / cols, grid_box.h / rows
    };
    draw_and_save(img, results, wl->count, geom, "resultat_final.png");
    printf("Image sauvegardee dans resultat_final.png !\n");

    free(results);
    wordlist_free(wl);
    grid_free(game_grid);
    for (int i = 0; i < rows; i++) free(matrix[i]);
    free(matrix);
    SDL_FreeSurface(bw);
    SDL_FreeSurface(img);
    image_quit();
    SDL_Quit();

    return 0;
}


