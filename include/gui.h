#ifndef GUI_H
#define GUI_H

#include <gtk/gtk.h>
#include <SDL2/SDL.h>
#include <string.h>

#include "SDL_surface.h"
#include "preprocessing.h"
#include "segmentation.h"
#include "segmentation.h"
#include "neural_net.h"



#define WINDOW_WIDTH 1180
#define WINDOW_HEIGHT 780

#define IMAGE_MAX_WIDTH 800
#define IMAGE_MAX_HEIGHT 500



enum step
{
    STEP_ORIGINAL,
    STEP_GRAY,
    STEP_BW,
    STEP_ROTATE,
    STEP_DETECT,
    STEP_SOLVE,
    STEP_COUNT
};

struct detection
{
    struct box grid;
    struct box list;
    struct box *cells;
    int rows;
    int cols;
    struct box *words;
    size_t nwords;
    SDL_Surface *result;
};


/* Images and data of the current picture. */
struct image
{
    char *path;
    SDL_Surface *original;
    SDL_Surface *gray;
    SDL_Surface *bw;
    SDL_Surface *rotated;
    double angle;
};

struct work
{
    GtkWidget *title;
    GtkWidget *info;
    GtkWidget *view;
    GtkWidget *rotate_scale;
    GtkWidget *prev;
    GtkWidget *next;
    GtkWidget *panel;
    GtkWidget *grid_text;
    GtkWidget *words_text;
    GtkWidget *status;
    GtkWidget *rotate_row;

    GtkWidget *save;
};

struct solution
{
    SDL_Surface *result;
};

/* Widgets and data shared by every callback. */
struct app
{
    GtkWidget *window;
    GtkWidget *stack;
    int step;
    struct work work;
    struct image img;
    struct detection det;
    struct solution solu;
    NeuralNetwork *nn;
};

void init_window(int *argc, char ***argv, GtkWidget **window);
int gui_run(int argc, char **argv);
void load_theme(void);
GtkWidget *build_welcome(struct app *app);
GtkWidget *build_work(struct app *app);
void on_import_clicked(GtkWidget *button, gpointer data);

#endif /* GUI_H */
