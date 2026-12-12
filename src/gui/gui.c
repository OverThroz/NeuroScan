#include "gui_internal.h"
#include "image.h"

#include <err.h>
#include <stdlib.h>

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
    ".import-button:active { background-color: #1a46c4; box-shadow: none; }"
    ".step-title { font-size: 22px; font-weight: bold; }"
    ".nav-button { padding: 10px 28px; font-size: 16px;}"
    ".solve-button {background-image: none; background-color: #2f7df6;"
    " color: #ffffff; border: none; box-shadow: none; text-shadow: none;"
    " border-radius: 10px; padding: 10px; font-size: 16px;"
    " font-weight: bold; }"
    ".solve-button:hover {background-color: #5a9cff;}"
    ".status-text { color: #94a3b8;}";

static const char *STEP_NAMES[STEP_COUNT] =
{
    "Image importée",
    "Niveaux de gris",
    "Noir et blanc",
    "Rotation",
    "Détection",
    "Résolution"
};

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

void show_surface(struct app *app, SDL_Surface *surface)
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
    width = (int)(surface->w * scale);
    height = (int)(surface->h * scale);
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

void free_image(struct image *img)
{
    SDL_FreeSurface(img->original);
    SDL_FreeSurface(img->gray);
    SDL_FreeSurface(img->bw);
    SDL_FreeSurface(img->rotated);
    g_free(img->path);
}

void free_detection(struct detection *det)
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

void free_solution(struct solution *solu)
{
    SDL_FreeSurface(solu->result);
    solu->result = NULL;
}

void update_step(struct app *app)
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

void load_theme(void)
{
    GtkCssProvider *provider;
    GError *error = NULL;

    g_object_set(gtk_settings_get_default(),
        "gtk-application-prefer-dark-theme", TRUE, NULL);
    provider = gtk_css_provider_new();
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

static void center_on_primary(GtkWindow *window)
{
    GdkDisplay *display = gdk_display_get_default();
    GdkMonitor *monitor = NULL;
    GdkRectangle area;
    int x;
    int y;

    if (display != NULL)
    {
        monitor = gdk_display_get_primary_monitor(display);
        if (monitor == NULL)
        {
            monitor = gdk_display_get_monitor(display, 0);
        }
    }
    if (monitor != NULL)
    {
        gdk_monitor_get_workarea(monitor, &area);
        x = area.x + (area.width - WINDOW_WIDTH) / 2;
        y = area.y + (area.height - WINDOW_HEIGHT) / 2;
        if (x < area.x)
        {
            x = area.x;
        }
        if (y < area.y)
        {
            y = area.y;
        }
        gtk_window_move(window, x, y);
    }
    else
    {
        gtk_window_set_position(window, GTK_WIN_POS_CENTER);
    }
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
    center_on_primary(GTK_WINDOW(*window));
    g_signal_connect(*window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
}

int gui_run(int argc, char **argv)
{
    struct app app = {0};

    app.step = STEP_ORIGINAL;
    app.nn = nn_load("weights.bin");
    init_window(&argc, &argv, &app.window);
    if (image_init() != 0)
    {
        errx(EXIT_FAILURE, "gui_run: cannot initialize SDL_image");
    }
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
    center_on_primary(GTK_WINDOW(app.window));
    gtk_main();

    nn_free(app.nn);
    free_image(&app.img);
    free_detection(&app.det);
    free_solution(&app.solu);
    image_quit();
    return EXIT_SUCCESS;
}


