#include "gui_internal.h"
#include "image.h"
#include "preprocessing.h"
#include "reconstruction.h"
#include "render.h"
#include "solver.h"

#include <stdlib.h>
#include <string.h>

#define NB_COLORS 8

static const Uint8 COLORS[NB_COLORS][3] =
{
    {230, 40, 40},
    {37, 99, 235},
    {22, 163, 74},
    {234, 88, 12},
    {147, 51, 234},
    {219, 39, 119},
    {13, 148, 136},
    {161, 98, 7}
};

static const int DIR_X[8] = {1, -1, 0, 0, 1, 1, -1, -1};
static const int DIR_Y[8] = {0, 0, 1, -1, 1, -1, 1, -1};

static char **read_lines(GtkWidget *view)
{
    GtkTextBuffer *buffer;
    GtkTextIter start;
    GtkTextIter end;
    char *text;
    char **line;
    int n = 0;

    buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
    gtk_text_buffer_get_bounds(buffer, &start, &end);
    text = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);
    line = g_strsplit(text, "\n", -1);
    g_free(text);

    for (int i = 0; line[i] != NULL; i++)
    {
        g_strstrip(line[i]);
        if (line[i][0] == '\0')
        {
            g_free(line[i]);
        }
        else
        {
            for (int j = 0; line[i][j] != '\0'; j++)
            {
                line[i][j] = g_ascii_toupper(line[i][j]);
            }
            line[n++] = line[i];
        }
    }
    line[n] = NULL;
    return line;
}

static char *check_texts(struct app *app, char **grid, char **words)
{
    int row = g_strv_length(grid);
    int unknown = 0;

    if (row != app->det.rows)
        return g_strdup_printf(
            "La grille doit avoir %d lignes,elle en a %d.",
            app->det.rows, row);

    for (int i = 0; i < row; i++)
    {
        int len = (int)strlen(grid[i]);

        if (len != app->det.cols)
            return g_strdup_printf(
                "La ligne %d contient %d lettres au lieu de %d.",
                i + 1, len, app->det.cols);
        for (int j = 0; j < len; j++)
        {
            if (g_ascii_isalpha(grid[i][j]) == FALSE)
                unknown++;
        }
    }
    if (unknown > 0)
        return g_strdup_printf(
            "Il reste %d lettres inconnues dans la grille. "
            "Remplacez les ? par les bonnes lettres.", unknown);
    if (words[0] == NULL)
        return g_strdup("Ajoutez au moins un mot à chercher.");

    for (int i = 0; words[i] != NULL; i++)
    {
        for (int j = 0; words[i][j] != '\0'; j++)
        {
            if (g_ascii_isalpha(words[i][j]) == FALSE)
                return g_strdup_printf(
                    "Le mot %d contient un caractère "
                    "qui n'est pas une lettre.", i + 1);
        }
    }
    return NULL;
}

static int count_diff(Grid *g, const char *word, int row, int col, int d)
{
    int diff = 0;

    for (int k = 0; word[k] != '\0'; k++)
    {
        int r = row + k * DIR_Y[d];
        int c = col + k * DIR_X[d];

        if (r < 0 || c < 0 || r >= g->rows || c >= g->cols)
            return -1;
        if (g->cells[r][c] != word[k])
            diff++;
    }
    return diff;
}

static WordPosition find_close_word(Grid *g, const char *word)
{
    WordPosition p;
    int len = (int)strlen(word);

    p.found = 0;
    if (len < 3)
        return p;
    for (int r = 0; r < g->rows && p.found == 0; r++)
    {
        for (int c = 0; c < g->cols && p.found == 0; c++)
        {
            for (int d = 0; d < 8 && p.found == 0; d++)
            {
                if (count_diff(g, word, r, c, d) == 1)
                {
                    p.found = 1;
                    p.x0 = c;
                    p.y0 = r;
                    p.x1 = c + (len - 1) * DIR_X[d];
                    p.y1 = r + (len - 1) * DIR_Y[d];
                }
            }
        }
    }
    return p;
}

static int solve(struct app *app, char **grid, char **words,
    int nwords, char **legend)
{
    Grid *g = recon_grid(grid, app->det.rows, app->det.cols);
    WordList *wl = recon_wordlist(words, nwords);
    WordResult *res = solver_solve_all(g, wl);
    GridGeom geom;
    int found = 0;

    if (res == NULL)
    {
        grid_free(g);
        wordlist_free(wl);
        *legend = NULL;
        return -1;
    }
    SDL_FreeSurface(app->solu.result);
    app->solu.result = rotate_image(app->img.original, app->img.angle);
    if (app->solu.result == NULL)
    {
        free(res);
        grid_free(g);
        wordlist_free(wl);
        *legend = NULL;
        return -1;
    }

    geom.origin_x = app->det.grid.x;
    geom.origin_y = app->det.grid.y;
    geom.cell_w = (double)app->det.grid.w / app->det.cols;
    geom.cell_h = (double)app->det.grid.h / app->det.rows;
    *legend = g_strdup("");

    for (int i = 0; i < nwords; i++)
    {
        const Uint8 *c = COLORS[i % NB_COLORS];
        char *line;

        if (res[i].pos.found == 0)
            res[i].pos = find_close_word(g, words[i]);
        if (res[i].pos.found == 1)
        {
            WordPosition p = res[i].pos;
            double x0 = geom.origin_x + (p.x0 + 0.5) * geom.cell_w;
            double y0 = geom.origin_y + (p.y0 + 0.5) * geom.cell_h;
            double x1 = geom.origin_x + (p.x1 + 0.5) * geom.cell_w;
            double y1 = geom.origin_y + (p.y1 + 0.5) * geom.cell_h;
            Uint32 color = SDL_MapRGB(
                app->solu.result->format, c[0], c[1], c[2]);

            draw_capsule(app->solu.result, x0, y0, x1, y1,
                geom.cell_h * 0.55, color);
            found++;
            line = g_strdup_printf(
                "%s<span foreground=\"#%02x%02x%02x\">● %s</span>\n",
                *legend, c[0], c[1], c[2], words[i]);
        }
        else
        {
            line = g_strdup_printf(
                "%s<span foreground=\"#64748b\"><s>%s</s></span>\n",
                *legend, words[i]);
        }
        g_free(*legend);
        *legend = line;
    }

    free(res);
    wordlist_free(wl);
    grid_free(g);
    return found;
}

void on_solve_clicked(GtkWidget *button, gpointer data)
{
    struct app *app = data;
    char **grid = read_lines(app->work.grid_text);
    char **words = read_lines(app->work.words_text);
    char *message = check_texts(app, grid, words);

    (void)button;
    if (message == NULL)
    {
        int nwords = g_strv_length(words);
        char *legend;
        int found = solve(app, grid, words, nwords, &legend);

        if (found < 0)
            message = g_strdup(
                "Impossible de résoudre la grille (mémoire insuffisante).");
        else
        {
            char *msg_v2 = g_strdup_printf(
                "%d mots trouvés sur %d. \n\n%s", found, nwords, legend);

            gtk_label_set_markup(GTK_LABEL(app->work.status), msg_v2);
            show_surface(app, app->solu.result);
            g_free(msg_v2);
            g_free(legend);
            g_strfreev(grid);
            g_strfreev(words);
            gtk_widget_set_sensitive(app->work.save, TRUE);
            return;
        }
    }
    gtk_label_set_text(GTK_LABEL(app->work.status), message);
    g_free(message);
    g_strfreev(grid);
    g_strfreev(words);
}

void on_save_clicked(GtkWidget *button, gpointer data)
{
    struct app *app = data;
    GtkWidget *dialog;
    char *path;
    char *name;
    char *message;

    (void)button;
    dialog = gtk_file_chooser_dialog_new(
        "Enregistrer la grille résolue", GTK_WINDOW(app->window),
        GTK_FILE_CHOOSER_ACTION_SAVE, "_Annuler", GTK_RESPONSE_CANCEL,
        "_Enregistrer", GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(
        GTK_FILE_CHOOSER(dialog), TRUE);
    gtk_file_chooser_set_current_name(
        GTK_FILE_CHOOSER(dialog), "grille_resolue.png");

    if (gtk_dialog_run(GTK_DIALOG(dialog)) != GTK_RESPONSE_ACCEPT)
    {
        gtk_widget_destroy(dialog);
        return;
    }
    path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    gtk_widget_destroy(dialog);

    if (g_str_has_suffix(path, ".png") == FALSE)
    {
        char *with_ext = g_strconcat(path, ".png", NULL);

        g_free(path);
        path = with_ext;
    }
    if (image_save(app->solu.result, path) != 0)
        show_error(GTK_WINDOW(app->window),
            "Impossible d'enregistrer l'image à cet endroit.");
    else
    {
        name = g_path_get_basename(path);
        message = g_strdup_printf("Image enregistrée : %s", name);
        show_info(GTK_WINDOW(app->window), message);
        g_free(name);
        g_free(message);
    }
    g_free(path);
}


