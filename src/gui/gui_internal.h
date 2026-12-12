#ifndef GUI_INTERNAL_H
#define GUI_INTERNAL_H

#include "gui.h"

void show_surface(struct app *app, SDL_Surface *surface);
void free_image(struct image *img);
void free_detection(struct detection *det);
void free_solution(struct solution *solu);
void update_step(struct app *app);

int detect(struct app *app);
void fill_texts(struct app *app);

void on_solve_clicked(GtkWidget *button, gpointer data);
void on_save_clicked(GtkWidget *button, gpointer data);

void show_error(GtkWindow *parent, const char *message);
void show_info(GtkWindow *parent, const char *message);
void on_clicked(GtkWidget *button, gpointer data);
GtkWidget *build_welcome(struct app *app);
GtkWidget *build_work(struct app *app);

#endif /* GUI_INTERNAL_H */

