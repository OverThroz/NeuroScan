#include "gui_internal.h"
#include "image.h"
#include "preprocessing.h"

#include <err.h>

static GtkFileFilter *build_image_filter(void)
{
    GtkFileFilter *filter = gtk_file_filter_new();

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
        path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    gtk_widget_destroy(dialog);
    return path;
}

static void on_angle_changed(GtkRange *range, gpointer data)
{
    struct app *app = data;
    double angle = gtk_range_get_value(range);
    SDL_Surface *rotated = rotate_image(app->img.bw, angle);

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
    double angle = detect_skew_angle(app->img.bw);

    (void)button;
    gtk_range_set_value(GTK_RANGE(app->work.rotate_scale), -angle);
}

void show_error(GtkWindow *parent, const char *message)
{
    GtkWidget *dialog = gtk_message_dialog_new(
        parent, GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR,
        GTK_BUTTONS_OK, "%s", message);

    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

void show_info(GtkWindow *parent, const char *message)
{
    GtkWidget *dialog = gtk_message_dialog_new(
        parent, GTK_DIALOG_MODAL, GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK, "%s", message);

    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

void on_clicked(GtkWidget *button, gpointer data)
{
    struct app *app = data;
    SDL_Surface *surface;
    SDL_Surface *gray;
    SDL_Surface *bw;
    SDL_Surface *rotated;
    char *path;
    char *name;
    char *text;

    (void)button;
    path = choose_image(GTK_WINDOW(app->window));
    if (path == NULL)
        return;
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

static void on_prev_clicked(GtkWidget *button, gpointer data)
{
    struct app *app = data;

    (void)button;
    if (app->step > STEP_ORIGINAL)
    {
        app->step = app->step - 1;
        update_step(app);
    }
}

static void on_next_clicked(GtkWidget *button, gpointer data)
{
    struct app *app = data;

    (void)button;
    if (app->step >= STEP_COUNT - 1)
        return;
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
            gtk_main_iteration();
        fill_texts(app);
        gtk_label_set_text(GTK_LABEL(app->work.status),
            "Vérifiez les lettres, puis cliquez sur Résoudre.");
    }
    app->step = app->step + 1;
    update_step(app);
}

GtkWidget *build_welcome(struct app *app)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    GError *error = NULL;
    GdkPixbuf *pixbuf;
    GtkWidget *text;
    GtkWidget *button;

    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
    pixbuf = gdk_pixbuf_new_from_file_at_scale(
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

    text = gtk_label_new("Résolvez une grille de mots cachés "
        "à partir d'une simple image");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(text), "welcome-text");
    gtk_container_add(GTK_CONTAINER(box), text);

    button = gtk_button_new_with_label("Importer une image");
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
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    GtkWidget *label = gtk_label_new(title);
    GtkWidget *scroll;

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

static void build_rotate_row(struct app *app, GtkWidget *box)
{
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    GtkWidget *auto_rotate;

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
}

static void build_nav_bar(struct app *app, GtkWidget *box)
{
    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    GtkWidget *change = gtk_button_new_with_label("Changer d'image");

    gtk_widget_set_halign(bar, GTK_ALIGN_CENTER);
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
}

GtkWidget *build_work(struct app *app)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    GtkWidget *middle = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    GtkWidget *solve = gtk_button_new_with_label("Résoudre");

    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
    app->work.title = gtk_label_new("");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(app->work.title), "step-title");
    gtk_container_add(GTK_CONTAINER(box), app->work.title);

    gtk_widget_set_halign(middle, GTK_ALIGN_CENTER);
    app->work.view = gtk_image_new();
    gtk_container_add(GTK_CONTAINER(middle), app->work.view);

    app->work.panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_add(GTK_CONTAINER(app->work.panel),
        build_text_area("Grille", &app->work.grid_text, 260));
    gtk_container_add(GTK_CONTAINER(app->work.panel),
        build_text_area("Mots", &app->work.words_text, 180));
    gtk_container_add(GTK_CONTAINER(middle), app->work.panel);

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

    build_rotate_row(app, box);
    build_nav_bar(app, box);
    return box;
}


