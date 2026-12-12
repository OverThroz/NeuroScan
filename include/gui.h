/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Louis
** Role   : GTK3 graphical user interface state and callbacks
*/

#ifndef GUI_H
#define GUI_H

#include <gtk/gtk.h>
#include <SDL2/SDL.h>
#include <string.h>

#include "SDL_surface.h"
#include "preprocessing.h"
#include "segmentation.h"
#include "neural_net.h"

#define WINDOW_WIDTH 1180
#define WINDOW_HEIGHT 780

#define IMAGE_MAX_WIDTH 800
#define IMAGE_MAX_HEIGHT 500

/*
** Pipeline visualization stages displayed in the GUI stepper.
*/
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

/*
** Segmentation and solving results stored for the active image.
*/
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

/*
** Surfaces and rotation state for the loaded puzzle image.
*/
struct image
{
    char *path;
    SDL_Surface *original;
    SDL_Surface *gray;
    SDL_Surface *bw;
    SDL_Surface *rotated;
    double angle;
};

/*
** GTK widgets composing the main processing workspace view.
*/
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

/*
** Final annotated output surface.
*/
struct solution
{
    SDL_Surface *result;
};

/*
** Global application state shared across all GTK callbacks.
*/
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

/*
** Initializes GTK and creates the top-level application window.
*/
void init_window(int *argc, char ***argv, GtkWidget **window);

/*
** Starts the GTK main loop, loads the neural network weights, and runs the UI.
** Returns the exit status code.
*/
int gui_run(int argc, char **argv);

/*
** Applies the custom CSS stylesheet to the GTK screen.
*/
void load_theme(void);

/*
** Builds and returns the initial welcome screen widget for image selection.
*/
GtkWidget *build_welcome(struct app *app);

/*
** Builds and returns the main pipeline inspection and solving workspace.
*/
GtkWidget *build_work(struct app *app);

/*
** Callback triggered when the user clicks the image import button.
*/
void on_import_clicked(GtkWidget *button, gpointer data);

#endif /* GUI_H */

