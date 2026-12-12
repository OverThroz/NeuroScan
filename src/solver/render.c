#include "render.h"
#include "SDL_rect.h"
#include "SDL_surface.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

BBox calc_word_box(WordPosition pos, GridGeom geom)
{
    BBox box = {0, 0, 0, 0, 0};

    double x0 = geom.origin_x + (pos.x0 + 0.5) * geom.cell_w;
    double y0 = geom.origin_y + (pos.y0 + 0.5) * geom.cell_h;
    double x1 = geom.origin_x + (pos.x1 + 0.5) * geom.cell_w;
    double y1 = geom.origin_y + (pos.y1 + 0.5) * geom.cell_h;

    double dx = x1 - x0;
    double dy = y1 - y0;
    double length = sqrt(dx * dx + dy * dy);

    double cx = (x0 + x1) / 2.0;
    double cy = (y0 + y1) / 2.0;

    box.w = length + geom.cell_w;
    box.h = geom.cell_h * 0.8;

    box.angle = atan2(dy, dx);

    box.x = cx - (box.w / 2.0);
    box.y = cy - (box.h / 2.0);

    return box;
}

void draw_word_ellipse(SDL_Surface *image, BBox box, Uint32 color)
{
    double cx;
    double cy;
    double a;
    double b;
    double cos_a;
    double sin_a;
    int steps;

    if (image == NULL)
    {
        return;
    }

    cx = box.x + box.w / 2.0;
    cy = box.y + box.h / 2.0;

    a = box.w / 2.0;
    b = box.h / 2.0;

    cos_a = cos(box.angle);
    sin_a = sin(box.angle);
    double rad = a;
    if (b > a)
    {
        rad = b;
    }

    double double_steps = (4.0 * M_PI * rad) + 1;
    steps = double_steps;

    for (int i = 0; i < steps; i++)
    {
        double t = 2.0 * M_PI * i / steps;
        double px = a * cos(t);
        double py = b * sin(t);
        SDL_Rect dot;

        double double_dot_x = (cx + px * cos_a - py * sin_a) - 1;
        double double_dot_y = (cy + px * sin_a + py * cos_a) - 1;
        dot.x = double_dot_x;
        dot.y = double_dot_y;
        dot.w = 3;
        dot.h = 3;

        SDL_FillRect(image, &dot, color);
    }
}


