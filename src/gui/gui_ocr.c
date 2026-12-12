#include "gui_internal.h"
#include "segmentation.h"

#include <err.h>
#include <stdlib.h>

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

int detect(struct app *app)
{
    struct detection *det = &app->det;
    SDL_Surface *bw = app->img.rotated;
    Uint32 red;
    Uint32 blue;
    Uint32 orange;
    Uint32 green;
    int val;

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
    val = seg_find_list(bw, det->grid, &det->list);
    if (val != 0)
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
                    min_x = x;
                if (x > max_x)
                    max_x = x;
                if (y < min_y)
                    min_y = y;
                if (y > max_y)
                    max_y = y;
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
                x1 = x0 + 1;
            if (y1 == y0)
                y1 = y0 + 1;
            out[y * 28 + x] = white;
            for (int yy = y0; yy < y1; yy++)
            {
                for (int xx = x0; xx < x1; xx++)
                {
                    SDL_GetRGB(in[yy * cell->w + xx], cell->format,
                        &r, &g, &b);
                    if (r < 128)
                        out[y * 28 + x] = black;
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
    SDL_Rect from = {b.x, b.y, b.w, b.h};
    SDL_Rect to = {0, 0, b.w, b.h};
    int w = b.w;
    int h = b.h;
    double input[INPUT_SIZE];
    char letter;

    if (app->nn == NULL)
        return '?';
    if (square == 1)
    {
        int side = b.h > b.w ? b.h : b.w;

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
        shrink_letter(cell, small);
    else
        SDL_BlitScaled(cell, NULL, small, NULL);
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
        return '?';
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
            letter = read_letter(app, b, 1, RATIOS[v], &confidence);
        else
            continue;

        if (v == 0 && letter >= 'A' && letter <= 'Z' && confidence >= 0.95)
            return letter;
        if (letter >= 'A' && letter <= 'Z')
            score[letter - 'A'] += confidence;
    }

    for (int i = 1; i < 26; i++)
    {
        if (score[i] > score[best])
            best = i;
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
                widths[n++] = letters[l].w;
        }
        free(letters);
    }
    if (n == 0)
        return 0;
    qsort(widths, n, sizeof(int), compare_int);
    return widths[n / 2];
}

void fill_texts(struct app *app)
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
            char letter[2] = {0, 0};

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

        if (letters == NULL || count == 0 || count > 30)
        {
            free(letters);
            continue;
        }
        for (size_t l = 0; l < count; l++)
        {
            int parts = 1;

            if (median >= 5 && letters[l].w > 1.8 * median)
                parts = (letters[l].w + median / 2) / median;
            if (parts > 3)
                parts = 3;
            for (int q = 0; q < parts && letters[l].w >= 3; q++)
            {
                struct box piece = letters[l];
                char letter[2] = {0, 0};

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


