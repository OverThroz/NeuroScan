#include <math.h>
#include <SDL2/SDL.h>
#include "render.h"
#include "wordposition.h"
#include "image.h"

/* Draw a rotated ellipse pixel by pixel */
void draw_rotated_ellipse(SDL_Surface *surface, BBox box, Uint32 color) {
    double cx = box.x + box.w / 2.0;
    double cy = box.y + box.h / 2.0;
    double a = box.w / 2.0;
    double b = box.h / 2.0;
    double cos_a = cos(box.angle);
    double sin_a = sin(box.angle);

    int min_x = (int)(cx - a - 5); int max_x = (int)(cx + a + 5);
    int min_y = (int)(cy - b - 5); int max_y = (int)(cy + b + 5);

    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x >= surface->w) max_x = surface->w - 1;
    if (max_y >= surface->h) max_y = surface->h - 1;

    Uint32 *pixels = (Uint32 *)surface->pixels;

    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            double dx = x - cx;
            double dy = y - cy;
            double rx = cos_a * dx + sin_a * dy;
            double ry = -sin_a * dx + cos_a * dy;
            double eq = (rx * rx) / (a * a) + (ry * ry) / (b * b);

            if (eq >= 0.85 && eq <= 1.15) {
                pixels[y * (surface->pitch / 4) + x] = color;
            }
        }
    }
}

/* Main function for Louis: draws results and saves the image */
int draw_and_save(SDL_Surface *image, WordResult *results, int count, GridGeom geom, const char *out_path) {
    if (!image || !results) return -1;
    Uint32 red = SDL_MapRGB(image->format, 255, 0, 0);

    for (int i = 0; i < count; i++) {
        if (results[i].pos.found) {
            BBox box = calc_word_box(results[i].pos, geom);
            draw_rotated_ellipse(image, box, red);
        }
    }
    return image_save(image, out_path);
}
