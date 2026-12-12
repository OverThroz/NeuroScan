#include "gui.h"
#include "SDL_pixels.h"
#include "SDL_rect.h"
#include "SDL_stdinc.h"
#include "SDL_surface.h"
#include "gdk-pixbuf/gdk-pixbuf.h"
#include "glib-object.h"
#include "glib.h"
#include "glibconfig.h"
#include "gtk/gtkcssprovider.h"
#include "image.h"
#include "preprocessing.h"
#include "segmentation.h"

#include "reconstruction.h"
#include "render.h"
#include "solver.h"

#include <err.h>
#include <gtk/gtk.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static const char *THEME_CSS =
        "window { background-color: #0b1a33; color: #e6edf7; }"
        "headerbar { background-image: none; background-color: #11284d;"
        " border: none; box-shadow: none; }"
        "headerbar button { color: #e6edf7; }"
        ".welcome-text { font-size: 20px; color: #94a3b8; }"
        ".import-button { background-image: none; background-color: #2f7df6;"
        " color: #ffffff; border: none; box-shadow: none; text-shadow: none;"
        " border-radius: 14px; padding: 22px 70px; margin-top: 40px;"
        " font-size: 22px; font-weight: bold; }"
        ".import-button:hover { background-color: #5a9cff;"
        " box-shadow: 0 6px 16px rgba(0, 0, 0, 0.6); }"
        ".import-button:active { background-color: #1a46c4;"
                        " box-shadow: none; }"
    ".step-title { font-size: 22px; font-weight: bold; }"
    ".nav-button { padding: 10px 28px; font-size: 16px;}"
    ".solve-button {background-image: none; background-color: #2f7df6;"
    " color: #ffffff; border: none; box-shadow: none; text-shadow: none;"
        " border-radius: 10px; padding: 10px; font-size: 16px;"
        " font-weight: bold; }"
    ".solve-button:hover {background-color: #5a9cff;}"
    ".status-text { color: #94a3b8;}";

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

static const char *STEP_NAMES[STEP_COUNT] =
{
    "Image importée",
    "Niveaux de gris",
    "Noir et blanc",
    "Rotation",
    "Détection",
    "Résolution"
};

static const int DIR_X[8] = {1, -1, 0, 0, 1, 1, -1, -1};
static const int DIR_Y[8] = {0, 0, 1, -1, 1, -1, 1, -1};

static GdkPixbuf *surface_to_pixbuf(SDL_Surface *surface)
{
    SDL_Surface *rgba;
    GdkPixbuf *view;
    GdkPixbuf *pixbuf;

    rgba = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);
    if (rgba == NULL)
    {
        return NULL;
    }
    view = gdk_pixbuf_new_from_data(rgba->pixels, GDK_COLORSPACE_RGB,
                TRUE, 8, rgba->w, rgba->h, rgba->pitch, NULL, NULL);
    pixbuf = gdk_pixbuf_copy(view);
    g_object_unref(view);
    SDL_FreeSurface(rgba);
    return pixbuf;
}

static void show_surface(struct app *app, SDL_Surface *surface)
{
    GdkPixbuf *full;
    GdkPixbuf *scaled;
    double scale;
    double scale_h;
    int width;
    int height;

    full = surface_to_pixbuf(surface);
    if (full == NULL)
    {
        warnx("show_surface: %s", SDL_GetError());
        return;
    }

    scale = (double)IMAGE_MAX_WIDTH / surface->w;
    scale_h = (double)IMAGE_MAX_HEIGHT / surface->h;
    if (scale_h < scale)
    {
        scale = scale_h;
    }
    int int_surface_W = (surface->w * scale);
    int int_surface_H = (surface->h * scale);
    width = int_surface_W;
    height = int_surface_H;

    if (width < 1 || height < 1)
    {
        width = 1;
        height = 1;
    }
    scaled = gdk_pixbuf_scale_simple(full, width, height,
                    GDK_INTERP_BILINEAR);
    g_object_unref(full);
    gtk_image_set_from_pixbuf(GTK_IMAGE(app->work.view), scaled);
    g_object_unref(scaled);
}

static SDL_Surface *step_surface(struct app *app)
{
    if (app->step == STEP_GRAY)
    {
        return app->img.gray;
    }

    if (app->step == STEP_BW)
    {
        return app->img.bw;
    }

    if (app->step == STEP_ROTATE)
    {
        return app->img.rotated;
    }

    if (app->step == STEP_DETECT)
    {
        return app->det.result;
    }

    if (app->step == STEP_SOLVE)
    {
        if (app->solu.result != NULL)
        {
            return app->solu.result;
        }
        return app->det.result;
    }

    return app->img.original;
}

static void free_image(struct image *img)
{
    SDL_FreeSurface(img->original);
    SDL_FreeSurface(img->gray);
    SDL_FreeSurface(img->bw);
    SDL_FreeSurface(img->rotated);
    g_free(img->path);
}

static void draw_box(SDL_Surface *image, struct box b, Uint32 color)
{
    SDL_Rect side;
    if (image == NULL)
    {
        return;
    }

    side.x = b.x;
    side.w = b.w;
    side.h = 2;
    side.y = b.y;
    SDL_FillRect(image, &side, color);
    side.y = b.y + b.h - 2;
    SDL_FillRect(image, &side, color);

    side.y = b.y;
    side.w = 2;
    side.h = b.h;
    side.x = b.x;
    SDL_FillRect(image, &side, color);
    side.x = b.x + b.w - 2;
    SDL_FillRect(image, &side, color);
}

static void free_detection(struct detection *det)
{
    free(det->cells);
    free(det->words);
    SDL_FreeSurface(det->result);
    det->cells = NULL;
    det->rows = 0;
    det->cols = 0;
    det->words = NULL;
    det->nwords = 0;
    det->result = NULL;
}

static void free_solution(struct solution *solu)
{
    SDL_FreeSurface(solu->result);
    solu->result = NULL;
}

static int detect(struct app *app)
{
    struct detection *det = &app->det;
    SDL_Surface *bw = app->img.rotated;
    Uint32 red;
    Uint32 blue;
    Uint32 orange;
    Uint32 green;

    free_detection(det);

    if (seg_find_grid(bw, &det->grid) != 0)
    {
        return -1;
    }
    det->cells = seg_grid_cells(bw, det->grid, &det->rows, &det->cols);
    if (det->cells == NULL)
    {
        free_detection(det);
        return -1;
    }

    if (seg_clean_list(bw, det->grid, det->grid.h / det->rows) != 0)
    {
        warnx("Not enough memory to clean the word list");
    }
    int val = seg_find_list(bw, det->grid, &det->list);
    if (det->cells == NULL || val != 0)
    {
        free_detection(det);
        return -1;
    }
    det->words = seg_split_rows(bw, det->list, &det->nwords);
    det->result = SDL_DuplicateSurface(bw);

    if (det->words == NULL || det->result == NULL)
    {
        free_detection(det);
        return -1;
    }

    red = SDL_MapRGB(det->result->format, 230, 40, 40);
    green = SDL_MapRGB(det->result->format, 40, 180, 80);
    blue = SDL_MapRGB(det->result->format, 47, 125, 245);
    orange = SDL_MapRGB(det->result->format, 245, 150, 30);

    for (int i = 0; i < det->rows * det->cols; i++)
    {
        draw_box(det->result, det->cells[i], green);
    }
    draw_box(det->result, det->grid, red);
    draw_box(det->result, det->list, blue);
    for (size_t i = 0; i < det->nwords; i++)
    {
        struct box frame = det->words[i];

        frame.x -= 2;
        frame.y -= 2;
        frame.w += 4;
        frame.h += 4;
        draw_box(det->result, frame, orange);
    }
    return 0;
}

static void letter_to_input(SDL_Surface *small, double *input)
{
    Uint32 *pixels = small->pixels;
    int min_x = 28;
    int max_x = -1;
    int min_y = 28;
    int max_y = -1;
    int shift_x;
    int shift_y;
    Uint8 r;
    Uint8 g;
    Uint8 b;

    for (int y = 0; y < 28; y++)
    {
        for (int x = 0; x < 28; x++)
        {
            SDL_GetRGB(pixels[y * 28 + x], small->format, &r, &g, &b);
            if (r < 128)
            {
                if (x < min_x)
                {
                    min_x = x;
                }
                if (x > max_x)
                {
                    max_x = x;
                }
                if (y < min_y)
                {
                    min_y = y;
                }
                if (y > max_y)
                {
                    max_y = y;
                }
            }
        }
    }

    if (max_x < 0)
    {
        for (int i = 0; i < INPUT_SIZE; i++)
        {
            input[i] = 1.0;
        }
        return;
    }

    shift_x = 14 - (min_x + max_x) / 2;
    shift_y = 14 - (min_y + max_y) / 2;
    for (int y = 0; y < 28; y++)
    {
        for (int x = 0; x < 28; x++)
        {
            int old_x = x - shift_x;
            int old_y = y - shift_y;

            input[y * 28 + x] = 1.0;
            if (old_x >= 0 && old_x < 28 && old_y >= 0 && old_y < 28)
            {
                SDL_GetRGB(pixels[old_y * 28 + old_x],
                           small->format, &r, &g, &b);
                input[y * 28 + x] = r / 255.0;
            }
        }
    }
}

static void shrink_letter(SDL_Surface *cell, SDL_Surface *small)
{
    Uint32 *in = cell->pixels;
    Uint32 *out = small->pixels;
    Uint32 black = SDL_MapRGB(small->format, 0, 0, 0);
    Uint32 white = SDL_MapRGB(small->format, 255, 255, 255);
    Uint8 r;
    Uint8 g;
    Uint8 b;

    for (int y = 0; y < 28; y++)
    {
        for (int x = 0; x < 28; x++)
        {
            int x0 = x * cell->w / 28;
            int x1 = (x + 1) * cell->w / 28;
            int y0 = y * cell->h / 28;
            int y1 = (y + 1) * cell->h / 28;

            if (x1 == x0)
            {
                x1 = x0 + 1;
            }
            if (y1 == y0)
            {
                y1 = y0 + 1;
            }
            out[y * 28 + x] = white;
            for (int yy = y0; yy < y1; yy++)
            {
                for (int xx = x0; xx < x1; xx++)
                {
                    SDL_GetRGB(in[yy * cell->w + xx], cell->format,
                        &r, &g, &b);
                    if (r < 128)
                    {
                        out[y * 28 + x] = black;
                    }
                }
            }
        }
    }
}

static char read_letter(struct app *app, struct box b, int square,
                        double ratio, double *confidence)
{
    SDL_Surface *cell;
    SDL_Surface *small;

    SDL_Rect from;
    SDL_Rect to;

    from.x = b.x;
    from.y = b.y;
    from.w = b.w;
    from.h = b.h;

    to.x = 0;
    to.y = 0;
    to.w = b.w;
    to.h = b.h;

    int w = b.w;
    int h = b.h;
    double input[INPUT_SIZE];
    char letter;

    if (app->nn == NULL)
    {
        return '?';
    }
    if (square == 1)
    {
        int side = b.w;

        if (b.h > side)
        {
            side = b.h;
        }
        side = (int)(side * ratio);
        w = side;
        h = side;
        to.x = (side - b.w) / 2;
        to.y = (side - b.h) / 2;
    }

    cell = SDL_CreateRGBSurfaceWithFormat(
        0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    small = SDL_CreateRGBSurfaceWithFormat(
        0, 28, 28, 32, SDL_PIXELFORMAT_ARGB8888);
    if (cell == NULL || small == NULL)
    {
        SDL_FreeSurface(cell);
        SDL_FreeSurface(small);
        return '?';
    }

    SDL_FillRect(cell, NULL, SDL_MapRGB(cell->format, 255, 255, 255));
    SDL_BlitSurface(app->img.rotated, &from, cell, &to);
    if (square == 1)
    {
        shrink_letter(cell, small);
    }
    else
    {
        SDL_BlitScaled(cell, NULL, small, NULL);
    }
    letter_to_input(small, input);
    letter = nn_predict(app->nn, input, confidence);

    SDL_FreeSurface(cell);
    SDL_FreeSurface(small);
    return letter;
}

static char vote_letter(struct app *app, struct box b, int square)
{
    static const int MOVES[9][4] =
    {
        {0, 0, 0, 0}, {-1, -1, 2, 2}, {1, 1, -2, -2},
        {-2, -2, 4, 4}, {2, 2, -4, -4}, {1, 0, 0, 0},
        {-1, 0, 0, 0}, {0, 1, 0, 0}, {0, -1, 0, 0}
    };

    static const double RATIOS[8] =
    {
        1.3, 1.4, 1.5, 1.6, 1.7, 1.8, 1.9, 2.0
    };
    double score[26] = {0};
    double confidence;
    char letter;
    int best = 0;

    if (app->nn == NULL)
    {
        return '?';
    }
    for (int v = 0; v < 9; v++)
    {
        if (square == 0)
        {
            struct box moved = b;

            moved.x += MOVES[v][0];
            moved.y += MOVES[v][1];
            moved.w += MOVES[v][2];
            moved.h += MOVES[v][3];
            letter = read_letter(app, moved, 0, 1.0, &confidence);
        }
        else if (v < 8)
        {
            letter = read_letter(app, b, 1, RATIOS[v], &confidence);
        }
        else
        {
            continue;
        }

        if (v == 0 && letter >= 'A' && letter <= 'Z' && confidence >= 0.95)
        {
            return letter;
        }

        if (letter >= 'A' && letter <= 'Z')
        {
            score[letter - 'A'] += confidence;
        }
    }

    for (int i = 1; i < 26; i++)
    {
        if (score[i] > score[best])
        {
            best = i;
        }
    }
    return 'A' + best;
}

static int compare_int(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

static int letter_width(struct app *app)
{
    int widths[1024];
    int n = 0;

    for (size_t k = 0; k < app->det.nwords; k++)
    {
        size_t count = 0;
        struct box *letters = seg_split_cols(
            app->img.rotated, app->det.words[k], &count);

        for (size_t l = 0; l < count && n < 1024; l++)
        {
            if (letters[l].w >= 3)
            {
                widths[n] = letters[l].w;
                n++;
            }
        }
        free(letters);
    }
    if (n == 0)
    {
        return 0;
    }
    qsort(widths, n, sizeof(int), compare_int);
    return widths[n / 2];
}

static void fill_texts(struct app *app)
{
    GtkTextBuffer *grid;
    GtkTextBuffer *words;
    int median;

    grid = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->work.grid_text));
    words = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->work.words_text));

    gtk_text_buffer_set_text(grid, "", -1);
    gtk_text_buffer_set_text(words, "", -1);

    for (int i = 0; i < app->det.rows; i++)
    {
        for (int j = 0; j < app->det.cols; j++)
        {
            char letter[2];
            letter[0] = 0;
            letter[1] = 0;

            letter[0] = vote_letter(
                app, app->det.cells[i * app->det.cols + j], 0);
            gtk_text_buffer_insert_at_cursor(grid, letter, -1);
        }
        gtk_text_buffer_insert_at_cursor(grid, "\n", -1);
    }

    median = letter_width(app);
    for (size_t k = 0; k < app->det.nwords; k++)
    {
        size_t count = 0;
        struct box *letters = seg_split_cols(
            app->img.rotated, app->det.words[k], &count);

        if (letters == NULL || count > 30)
        {
            gtk_text_buffer_insert_at_cursor(words, "?", -1);
        }
        else
        {
            for (size_t l = 0; l < count; l++)
            {
                int parts = 1;

                if (median >= 5 && letters[l].w > 1.8 * median)
                {
                    parts = (letters[l].w + median / 2) / median;
                }
                if (parts > 3)
                {
                    parts = 3;
                }

                for (int q = 0; q < parts && letters[l].w >= 3; q++)
                {
                    struct box piece = letters[l];
                    char letter[2];
                    letter[0] = 0;
                    letter[1] = 0;

                    piece.x = letters[l].x + q * letters[l].w / parts;
                    piece.w = letters[l].w / parts;
                    letter[0] = vote_letter(app, piece, 1);
                    gtk_text_buffer_insert_at_cursor(words, letter, -1);
                }
            }
            free(letters);
            gtk_text_buffer_insert_at_cursor(words, "\n", -1);
        }
    }
}

static void update_step(struct app *app)
{
    char *text;

    text = g_strdup_printf("Étape %d / %d : %s", app->step + 1,
        STEP_COUNT, STEP_NAMES[app->step]);
    gtk_label_set_text(GTK_LABEL(app->work.title), text);
    g_free(text);
    show_surface(app, step_surface(app));
    gtk_widget_set_visible(app->work.panel, app->step == STEP_SOLVE);
    gtk_widget_set_visible(app->work.rotate_row, app->step == STEP_ROTATE);
    gtk_widget_set_sensitive(app->work.prev, app->step > STEP_ORIGINAL);
    gtk_widget_set_sensitive(app->work.next, app->step < STEP_COUNT - 1);
    gtk_widget_set_sensitive(app->work.save, app->solu.result != NULL);
}

static GtkFileFilter *build_image_filter(void)
{
    GtkFileFilter *filter;

    filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "Images (PNG, JPEG, BMP)");
    gtk_file_filter_add_mime_type(filter, "image/png");
    gtk_file_filter_add_mime_type(filter, "image/jpeg");
    gtk_file_filter_add_mime_type(filter, "image/bmp");
    return filter;
}

static char *choose_image(GtkWindow *parent)
{
    GtkWidget *dialog;
    char *path = NULL;

    dialog = gtk_file_chooser_dialog_new(
        "Choisir une image", parent, GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Annuler", GTK_RESPONSE_CANCEL, "_Ouvrir", GTK_RESPONSE_ACCEPT, NULL);

    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), build_image_filter());
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), "tests");

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT)
    {
        path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    }
    gtk_widget_destroy(dialog);
    return path;
}

static void on_angle_changed(GtkRange *range, gpointer data)
{
    struct app *app = data;
    SDL_Surface *rotated;
    double angle;

    angle = gtk_range_get_value(range);
    rotated = rotate_image(app->img.bw, angle);
    if (rotated == NULL)
    {
        warnx("can not rotate the image");
        return;
    }
    SDL_FreeSurface(app->img.rotated);
    app->img.rotated = rotated;
    app->img.angle = angle;
    show_surface(app, app->img.rotated);
}

static void on_auto_rotate_clicked(GtkWidget *button, gpointer data)
{
    struct app *app = data;
    double angle;

    (void)button;
    angle = detect_skew_angle(app->img.bw);
    gtk_range_set_value(GTK_RANGE(app->work.rotate_scale), -angle);
}

static void show_error(GtkWindow *parent, const char *message)
{
    GtkWidget *dialog;

    dialog = gtk_message_dialog_new(
        parent, GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR,
        GTK_BUTTONS_OK, "%s", message);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static void show_info(GtkWindow *parent, const char *message)
{
    GtkWidget *dialog;

    dialog = gtk_message_dialog_new(
        parent, GTK_DIALOG_MODAL, GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK, "%s", message);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

void on_clicked(GtkWidget *button, gpointer data)
{
    struct app *app = data;
    SDL_Surface *surface;
    char *path;
    char *name;
    char *text;
    SDL_Surface *gray;
    SDL_Surface *bw;
    SDL_Surface *rotated;

    (void)button;
    path = choose_image(GTK_WINDOW(app->window));
    if (path == NULL)
    {
        return;
    }
    surface = image_load(path);
    if (surface == NULL)
    {
        show_error(GTK_WINDOW(app->window),
            "Ce fichier n'est pas une image lisible");
        g_free(path);
        return;
    }

    gray = convert_to_grayscale(surface);
    bw = binarize_image(surface);
    rotated = rotate_image(bw, 0.0);
    if (gray == NULL || bw == NULL || rotated == NULL)
    {
        show_error(GTK_WINDOW(app->window),
            "Mémoire insuffisante pour traiter cette image.");
        SDL_FreeSurface(surface);
        SDL_FreeSurface(gray);
        SDL_FreeSurface(rotated);
        g_free(path);
        return;
    }
    free_image(&app->img);
    free_detection(&app->det);
    free_solution(&app->solu);
    app->img.path = path;
    app->img.original = surface;
    app->img.gray = gray;
    app->img.bw = bw;
    app->img.rotated = rotated;
    app->img.angle = 0.0;

    gtk_range_set_value(GTK_RANGE(app->work.rotate_scale), 0.0);
    app->step = STEP_ORIGINAL;
    update_step(app);

    name = g_path_get_basename(path);
    text = g_strdup_printf("%s\n%d x %d pixels", name, surface->w, surface->h);
    gtk_label_set_text(GTK_LABEL(app->work.info), text);
    g_free(name);
    g_free(text);

    gtk_stack_set_visible_child_name(GTK_STACK(app->stack), "work");
}

static void on_prev_clicked(GtkWidget *boutton, gpointer data)
{
    struct app *app = data;

    (void)boutton;
    if (app->step > STEP_ORIGINAL)
    {
        app->step = app->step - 1;
        update_step(app);
    }
}

static void on_next_clicked(GtkWidget *boutton, gpointer data)
{
    struct app *app = data;
    (void)boutton;

    if (app->step >= STEP_COUNT - 1)
    {
        return;
    }
    if (app->step == STEP_ROTATE)
    {
        if (detect(app) != 0)
        {
            show_error(GTK_WINDOW(app->window),
                "Grille ou liste de mots introuvable. "
                "Redressez l'image avec le curseur, puis reessayer");
            return;
        }
        free_solution(&app->solu);
        gtk_label_set_text(GTK_LABEL(app->work.title),
            "Lecture des lettres...");
        while (gtk_events_pending())
        {
            gtk_main_iteration();
        }
        fill_texts(app);
        gtk_label_set_text(GTK_LABEL(app->work.status),
            "Vérifiez les lettres, puis cliquez sur Résoudre.");
    }
    app->step = app->step + 1;
    update_step(app);
    return;
}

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
            line[n] = line[i];
            n++;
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
    {
        return g_strdup_printf(
            "La grille doit avoir %d lignes,elle en a %d.",
            app->det.rows, row);
    }

    for (int i = 0; i < row; i++)
    {
        int len = strlen(grid[i]);

        if (len != app->det.cols)
        {
            return g_strdup_printf(
                "La ligne %d contient %d lettres au lieu de %d.",
                i + 1, len, app->det.cols);
        }
        for (int j = 0; j < len; j++)
        {
            if (g_ascii_isalpha(grid[i][j]) == FALSE)
            {
                unknown++;
            }
        }
    }

    if (unknown > 0)
    {
        return g_strdup_printf(
            "Il reste %d lettres inconnues dans la grille. "
            "Remplacez les ? par les bonnes lettres.", unknown);
    }

    if (words[0] == NULL)
    {
        return g_strdup("Ajoutez au moins un mot à chercher.");
    }

    for (int i = 0; words[i] != NULL; i++)
    {
        for (int j = 0; words[i][j] != '\0'; j++)
        {
            if (g_ascii_isalpha(words[i][j]) == FALSE)
            {
                return g_strdup_printf(
                    "Le mot %d contient un caractère "
                    "qui n'est pas une lettre.", i + 1);
            }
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
        {
            return -1;
        }
        if (g->cells[r][c] != word[k])
        {
            diff++;
        }
    }
    return diff;
}

static WordPosition find_close_word(Grid *g, char *word)
{
    WordPosition p;
    int len = (int)strlen(word);

    p.found = 0;
    if (len < 5)
    {
        return p;
    }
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
                    for (int k = 0; k < len; k++)
                    {
                        int rr = r + k * DIR_Y[d];
                        int cc = c + k * DIR_X[d];

                        word[k] = g->cells[rr][cc];
                    }
                }
            }
        }
    }
    return p;
}

static int solve(struct app *app, char **grid, char **words,
                 int nwords, char **legend)
{
    Grid *g;
    WordList *wl;
    WordResult *res;
    GridGeom geom;
    int found = 0;

    g = recon_grid(grid, app->det.rows, app->det.cols);
    wl = recon_wordlist(words, nwords);
    res = solver_solve_all(g, wl);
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
        {
            res[i].pos = find_close_word(g, words[i]);
        }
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

static void on_solve_clicked(GtkWidget *button, gpointer data)
{
    struct app *app = data;
    char **grid;
    char **words;
    char *message;
    (void)button;
    grid = read_lines(app->work.grid_text);
    words = read_lines(app->work.words_text);

    message = check_texts(app, grid, words);
    if (message == NULL)
    {
        int nwords = g_strv_length(words);
        char *legend;
        int found = solve(app, grid, words, nwords, &legend);
        if (found < 0)
        {
            message = g_strdup(
                "Impossible de résoudre la grille (mémoire insuffisante).");
        }
        else
        {
            char *message_V2 = g_strdup_printf(
                "%d mots trouvés sur %d. \n\n%s", found, nwords, legend);
            gtk_label_set_markup(GTK_LABEL(app->work.status), message_V2);
            show_surface(app, app->solu.result);
            g_free(message_V2);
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

static void on_save_clicked(GtkWidget *button, gpointer data)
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
    {
        show_error(GTK_WINDOW(app->window),
            "Impossible d'enregistrer l'image à cet endroit.");
    }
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

GtkWidget *build_welcome(struct app *app)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    GError *error = NULL;
    GdkPixbuf *pixbuf = gdk_pixbuf_new_from_file_at_scale(
        "src/gui/data.png", 400, -1, TRUE, &error);
    if (pixbuf == NULL)
    {
        warnx("logo: %s", error->message);
        g_error_free(error);
    }
    else
    {
        GtkWidget *logo = gtk_image_new_from_pixbuf(pixbuf);
        gtk_container_add(GTK_CONTAINER(box), logo);
        g_object_unref(pixbuf);
    }

    GtkWidget *text = gtk_label_new("Résolvez une grille de mots cachés "
                                    "à partir d'une simple image");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(text), "welcome-text");
    gtk_container_add(GTK_CONTAINER(box), text);

    GtkWidget *button = gtk_button_new_with_label("Importer une image");
    g_signal_connect(button, "clicked", G_CALLBACK(on_clicked), app);
    gtk_style_context_add_class(
        gtk_widget_get_style_context(button), "import-button");
    gtk_widget_set_halign(button, GTK_ALIGN_CENTER);
    gtk_container_add(GTK_CONTAINER(box), button);

    return box;
}

static GtkWidget *build_text_area(const char *title,
                                  GtkWidget **text_view, int height)
{
    GtkWidget *box;
    GtkWidget *label;
    GtkWidget *scroll;

    box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);

    label = gtk_label_new(title);
    gtk_widget_set_halign(label, GTK_ALIGN_START);
    gtk_container_add(GTK_CONTAINER(box), label);

    *text_view = gtk_text_view_new();
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(*text_view), TRUE);

    scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(scroll, 280, height);
    gtk_container_add(GTK_CONTAINER(scroll), *text_view);
    gtk_container_add(GTK_CONTAINER(box), scroll);

    return box;
}

GtkWidget *build_work(struct app *app)
{
    GtkWidget *box;
    GtkWidget *bar;
    GtkWidget *change;
    GtkWidget *solve;
    GtkWidget *row;
    GtkWidget *auto_rotate;
    GtkWidget *middle;
    GtkWidget *area;

    box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    app->work.title = gtk_label_new("");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(app->work.title), "step-title");
    gtk_container_add(GTK_CONTAINER(box), app->work.title);

    middle = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_widget_set_halign(middle, GTK_ALIGN_CENTER);

    app->work.view = gtk_image_new();
    gtk_container_add(GTK_CONTAINER(middle), app->work.view);

    app->work.panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    area = build_text_area("Grille", &app->work.grid_text, 260);
    gtk_container_add(GTK_CONTAINER(app->work.panel), area);
    area = build_text_area("Mots", &app->work.words_text, 180);
    gtk_container_add(GTK_CONTAINER(app->work.panel), area);
    gtk_container_add(GTK_CONTAINER(middle), app->work.panel);

    solve = gtk_button_new_with_label("Résoudre");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(solve), "solve-button");
    g_signal_connect(solve, "clicked", G_CALLBACK(on_solve_clicked), app);
    gtk_container_add(GTK_CONTAINER(app->work.panel), solve);

    app->work.save = gtk_button_new_with_label("Enregistrer l'image");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(app->work.save), "nav-button");
    g_signal_connect(app->work.save, "clicked",
                     G_CALLBACK(on_save_clicked), app);
    gtk_container_add(GTK_CONTAINER(app->work.panel), app->work.save);

    app->work.status = gtk_label_new(
        "Vérifiez les lettres, puis cliquez sur résoudre");
    gtk_label_set_line_wrap(GTK_LABEL(app->work.status), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(app->work.status), 30);
    gtk_style_context_add_class(
        gtk_widget_get_style_context(app->work.status), "status-text");
    gtk_container_add(GTK_CONTAINER(app->work.panel), app->work.status);

    gtk_container_add(GTK_CONTAINER(box), middle);

    app->work.info = gtk_label_new("Aucune image");
    gtk_label_set_justify(GTK_LABEL(app->work.info), GTK_JUSTIFY_CENTER);
    gtk_container_add(GTK_CONTAINER(box), app->work.info);

    row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_halign(row, GTK_ALIGN_CENTER);

    app->work.rotate_scale = gtk_scale_new_with_range(
        GTK_ORIENTATION_HORIZONTAL, -45.0, 45.0, 1.0);
    gtk_scale_set_digits(GTK_SCALE(app->work.rotate_scale), 1);
    gtk_range_set_value(GTK_RANGE(app->work.rotate_scale), 0.0);
    gtk_widget_set_size_request(app->work.rotate_scale, 400, -1);
    g_signal_connect(app->work.rotate_scale, "value-changed",
                     G_CALLBACK(on_angle_changed), app);
    gtk_container_add(GTK_CONTAINER(row), app->work.rotate_scale);

    auto_rotate = gtk_button_new_with_label("Redresser automatiquement");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(auto_rotate), "nav-button");
    g_signal_connect(auto_rotate, "clicked",
                     G_CALLBACK(on_auto_rotate_clicked), app);
    gtk_container_add(GTK_CONTAINER(row), auto_rotate);

    gtk_widget_show(app->work.rotate_scale);
    gtk_widget_show(auto_rotate);
    gtk_widget_set_no_show_all(row, TRUE);
    app->work.rotate_row = row;
    gtk_container_add(GTK_CONTAINER(box), row);

    bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_halign(bar, GTK_ALIGN_CENTER);

    change = gtk_button_new_with_label("Changer d'image");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(change), "nav-button");
    g_signal_connect(change, "clicked", G_CALLBACK(on_clicked), app);
    gtk_container_add(GTK_CONTAINER(bar), change);

    app->work.prev = gtk_button_new_with_label("Précédent");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(app->work.prev), "nav-button");
    g_signal_connect(app->work.prev, "clicked",
                     G_CALLBACK(on_prev_clicked), app);
    gtk_container_add(GTK_CONTAINER(bar), app->work.prev);

    app->work.next = gtk_button_new_with_label("Suivant");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(app->work.next), "nav-button");
    g_signal_connect(app->work.next, "clicked",
                     G_CALLBACK(on_next_clicked), app);
    gtk_container_add(GTK_CONTAINER(bar), app->work.next);

    gtk_container_add(GTK_CONTAINER(box), bar);

    return box;
}

void load_theme(void)
{
    g_object_set(gtk_settings_get_default(),
                 "gtk-application-prefer-dark-theme", TRUE, NULL);
    GtkCssProvider *provider = gtk_css_provider_new();
    GError *error = NULL;

    if (gtk_css_provider_load_from_data(provider, THEME_CSS, -1, &error)
        == FALSE)
    {
        errx(EXIT_FAILURE, "load-theme: %s", error->message);
    }

    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(), GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    g_object_unref(provider);
}

void init_window(int *argc, char ***argv, GtkWidget **window)
{
    if (gtk_init_check(argc, argv) == FALSE)
    {
        errx(EXIT_FAILURE, "gtk_init: cannot open the display");
    }

    *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    if (*window == NULL)
    {
        errx(EXIT_FAILURE, "gtk_window_new: cannot create the window");
    }

    gtk_window_set_title(GTK_WINDOW(*window), "NeuroScan");
    gtk_window_set_default_size(GTK_WINDOW(*window), WINDOW_WIDTH,
                                WINDOW_HEIGHT);
    g_signal_connect(*window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
}

int gui_run(int argc, char **argv)
{
    struct app app;
    app.window = NULL;
    app.stack = NULL;
    app.step = STEP_ORIGINAL;
    app.work.title = NULL;
    app.work.view = NULL;
    app.work.info = NULL;
    app.work.prev = NULL;
    app.work.next = NULL;
    app.img.path = NULL;
    app.img.original = NULL;

    app.work.rotate_row = NULL;
    app.work.rotate_scale = NULL;
    app.img.gray = NULL;
    app.img.bw = NULL;
    app.img.rotated = NULL;
    app.img.angle = 0.0;

    app.det.cells = NULL;
    app.det.rows = 0;
    app.det.cols = 0;
    app.det.words = NULL;
    app.det.nwords = 0;
    app.det.result = NULL;

    app.work.panel = NULL;
    app.work.grid_text = NULL;
    app.work.words_text = NULL;

    app.work.status = NULL;
    app.solu.result = NULL;
    app.work.save = NULL;

    app.nn = nn_load("weights.bin");

    init_window(&argc, &argv, &app.window);
    if (image_init() != 0)
    {
        errx(EXIT_FAILURE, "gui_run: cannot initialize SDL_image");
    }
    app.img.path = NULL;
    load_theme();

    app.stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(app.stack),
                                  GTK_STACK_TRANSITION_TYPE_SLIDE_UP);
    gtk_stack_set_transition_duration(GTK_STACK(app.stack), 300);

    gtk_stack_add_named(GTK_STACK(app.stack), build_welcome(&app),
                        "welcome");
    gtk_stack_add_named(GTK_STACK(app.stack), build_work(&app), "work");

    gtk_container_add(GTK_CONTAINER(app.window), app.stack);
    gtk_widget_show_all(app.window);
    gtk_main();

    nn_free(app.nn);
    free_image(&app.img);
    free_detection(&app.det);
    free_solution(&app.solu);
    image_quit();
    return EXIT_SUCCESS;
}

