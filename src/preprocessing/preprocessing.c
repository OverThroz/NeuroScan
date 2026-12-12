#include "preprocessing.h"
#include <stdlib.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

SDL_Surface *convert_to_grayscale(SDL_Surface *image)
{
    if (image == NULL) return NULL;

    SDL_Surface *result = SDL_ConvertSurfaceFormat(image,
                            SDL_PIXELFORMAT_ARGB8888, 0);
    if (result == NULL) return NULL;

    Uint32 *pixels = (Uint32 *)result->pixels;
    int width = result->w;
    int height = result->h;

    for (int i = 0; i < width * height; i++) {
        Uint8 r, g, b, a;
        SDL_GetRGBA(pixels[i], result->format, &r, &g, &b, &a);

        Uint8 gray = (Uint8)(0.299 * r + 0.587 * g + 0.114 * b);
        pixels[i] = SDL_MapRGBA(result->format, gray, gray, gray, a);
    }
    return result;
}

SDL_Surface *binarize_image(SDL_Surface *image)
{
    if (image == NULL) return NULL;

    SDL_Surface *gray = convert_to_grayscale(image);
    if (gray == NULL) return NULL;

    Uint32 *pixels = (Uint32 *)gray->pixels;
    int total_pixels = gray->w * gray->h;
    if (total_pixels == 0) return gray;

    int histogram[256] = {0};
    for (int i = 0; i < total_pixels; i++) {
        Uint8 r, g, b, a;
        SDL_GetRGBA(pixels[i], gray->format, &r, &g, &b, &a);
        histogram[r]++;
    }

    float sum = 0;
    for (int i = 0; i < 256; i++) sum += i * histogram[i];

    float sumB = 0, varMax = 0;
    int wB = 0, threshold = 0;

    for (int t = 0; t < 256; t++) {
        wB += histogram[t];
        if (wB == 0) continue;
        int wF = total_pixels - wB;
        if (wF == 0) break;

        sumB += (float)(t * histogram[t]);
        float mB = sumB / wB;
        float mF = (sum - sumB) / wF;
        float varBetween = (float)wB * (float)wF * (mB - mF) * (mB - mF);

        if (varBetween > varMax) {
            varMax = varBetween;
            threshold = t;
        }
    }

    if (threshold < 180) {
        threshold = 180;
    }

    for (int i = 0; i < total_pixels; i++) {
        Uint8 r, g, b, a;
        SDL_GetRGBA(pixels[i], gray->format, &r, &g, &b, &a);

        Uint8 val = (r > threshold) ? 255 : 0;
        pixels[i] = SDL_MapRGBA(gray->format, val, val, val, a);
    }

    return gray;
}

SDL_Surface *rotate_image(SDL_Surface *image, double angle_degrees)
{
    if (image == NULL) return NULL;

    double angle = angle_degrees * M_PI / 180.0;
    double cos_a = cos(angle);
    double sin_a = sin(angle);

    int w = image->w;
    int h = image->h;

    int new_w = (int)(fabs(w * cos_a) + fabs(h * sin_a));
    int new_h = (int)(fabs(w * sin_a) + fabs(h * cos_a));

    SDL_Surface *result = SDL_CreateRGBSurfaceWithFormat(0, new_w, new_h,
                                32, SDL_PIXELFORMAT_ARGB8888);
    if (result == NULL) return NULL;

    Uint32 *src_pixels = (Uint32 *)image->pixels;
    Uint32 *dst_pixels = (Uint32 *)result->pixels;

    double cx_src = w / 2.0;
    double cy_src = h / 2.0;
    double cx_dst = new_w / 2.0;
    double cy_dst = new_h / 2.0;

    SDL_FillRect(result, NULL, SDL_MapRGBA(result->format,
                 255, 255, 255, 255));

    for (int y = 0; y < new_h; y++) {
        for (int x = 0; x < new_w; x++) {
            double dx = x - cx_dst;
            double dy = y - cy_dst;

            double src_x = cos_a * dx + sin_a * dy + cx_src;
            double src_y = -sin_a * dx + cos_a * dy + cy_src;

            if (src_x >= 0 && src_x < w && src_y >= 0 && src_y < h) {
                int sx = (int)src_x;
                int sy = (int)src_y;
                dst_pixels[y * new_w + x] = src_pixels[sy * w + sx];
            }
        }
    }
    return result;
}

SDL_Surface *histogram_equalization(SDL_Surface *image)
{
    if (image == NULL) return NULL;
    SDL_Surface *gray = convert_to_grayscale(image);
    if (gray == NULL) return NULL;

    int histogram[256] = {0};
    int total_pixels = gray->w * gray->h;
    Uint32 *pixels = (Uint32 *)gray->pixels;

    for (int i = 0; i < total_pixels; i++) {
        Uint8 r, g, b, a;
        SDL_GetRGBA(pixels[i], gray->format, &r, &g, &b, &a);
        histogram[r]++;
    }

    int cdf[256] = {0};
    int cumul = 0;
    for (int i = 0; i < 256; i++) {
        cumul += histogram[i];
        cdf[i] = cumul;
    }

    int cdf_min = 0;
    for (int i = 0; i < 256; i++) {
        if (cdf[i] > 0) {
            cdf_min = cdf[i];
            break;
        }
    }

    Uint8 lookup[256];
    int denom = total_pixels - cdf_min;
    for (int i = 0; i < 256; i++) {
        if (denom == 0) {
            lookup[i] = i;
        } else {
            lookup[i] = (Uint8)(((cdf[i] - cdf_min) * 255) / denom);
        }
    }

    for (int i = 0; i < total_pixels; i++) {
        Uint8 r, g, b, a;
        SDL_GetRGBA(pixels[i], gray->format, &r, &g, &b, &a);
        Uint8 val = lookup[r];
        pixels[i] = SDL_MapRGBA(gray->format, val, val, val, a);
    }

    return gray;
}

SDL_Surface *median_filter(SDL_Surface *image, int radius)
{
    if (image == NULL) return NULL;
    SDL_Surface *result = SDL_ConvertSurfaceFormat(image,
                            SDL_PIXELFORMAT_ARGB8888, 0);
    if (result == NULL) return NULL;

    int w = image->w;
    int h = image->h;
    Uint32 *src_pixels = (Uint32 *)image->pixels;
    Uint32 *dst_pixels = (Uint32 *)result->pixels;
    int window_size = (2 * radius + 1) * (2 * radius + 1);
    Uint8 *values = malloc(window_size * sizeof(Uint8));

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int count = 0;
            for (int dy = -radius; dy <= radius; dy++) {
                for (int dx = -radius; dx <= radius; dx++) {
                    int nx = x + dx;
                    int ny = y + dy;
                    if (nx >= 0 && nx < w && ny >= 0 && ny < h) {
                        Uint8 r, g, b, a;
                        SDL_GetRGBA(src_pixels[ny * w + nx],
                                    image->format, &r, &g, &b, &a);
                        values[count++] = r;
                    }
                }
            }
            for (int i = 0; i < count - 1; i++) {
                for (int j = i + 1; j < count; j++) {
                    if (values[i] > values[j]) {
                        Uint8 temp = values[i];
                        values[i] = values[j];
                        values[j] = temp;
                    }
                }
            }
            Uint8 median = values[count / 2];
            dst_pixels[y * w + x] = SDL_MapRGBA(result->format,
                                                median, median, median, 255);
        }
    }
    free(values);
    return result;
}

double detect_skew_angle(SDL_Surface *bw)
{
    double best_angle = 0.0;
    double max_variance = -1.0;
    int w = bw->w;
    int h = bw->h;
    Uint32 *pixels = (Uint32 *)bw->pixels;
    int pitch = bw->pitch / 4;

    for (double angle = -45.0; angle <= 45.0; angle += 1.0) {
        double rad = angle * M_PI / 180.0;
        double cos_a = cos(rad);
        double sin_a = sin(rad);
        
        int *row_sums = calloc(h, sizeof(int));
        if (!row_sums) continue;

        for (int y = 0; y < h; y += 2) {
            for (int x = 0; x < w; x += 2) {
                Uint8 r, g, b, a;
                SDL_GetRGBA(pixels[y * pitch + x], bw->format, &r, &g, &b, &a);
                if (r == 0) { 
                    double ny = -sin_a * (x - w / 2.0) + cos_a * (y - h / 2.0) + h / 2.0;
                    int iy = (int)ny;
                    if (iy >= 0 && iy < h) {
                        row_sums[iy]++;
                    }
                }
            }
        }

        double mean = 0.0;
        for (int i = 0; i < h; i++) mean += row_sums[i];
        mean /= h;
        
        double variance = 0.0;
        for (int i = 0; i < h; i++) {
            double diff = row_sums[i] - mean;
            variance += diff * diff;
        }
        variance /= h;

        if (variance > max_variance) {
            max_variance = variance;
            best_angle = angle;
        }
        free(row_sums);
    }
    
    return best_angle;
}

SDL_Surface *auto_rotate(SDL_Surface *image)
{
    double angle = detect_skew_angle(image);
    if (fabs(angle) < 0.1) return image;
    return rotate_image(image, -angle);
}


