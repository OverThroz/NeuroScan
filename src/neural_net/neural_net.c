#include "neural_net.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <string.h>

static NeuralNetwork *global_nn = NULL;

#define LR 0.001

static double random_weight(void)
{
    return ((double)rand() / RAND_MAX) * 0.1 - 0.05;
}

static double relu(double x)
{
    return x > 0 ? x : 0;
}

static double relu_derivative(double x)
{
    return x > 0 ? 1.0 : 0.0;
}

static void softmax(double *input, double *output, int size)
{
    double max = input[0];
    for (int i = 1; i < size; i++) {
        if (input[i] > max) max = input[i];
    }
    double sum = 0.0;
    for (int i = 0; i < size; i++) {
        output[i] = exp(input[i] - max);
        sum += output[i];
    }
    for (int i = 0; i < size; i++) {
        output[i] /= sum;
    }
}

NeuralNetwork *nn_init(void)
{
    NeuralNetwork *nn = malloc(sizeof(NeuralNetwork));
    nn->input_size = INPUT_SIZE;
    nn->hidden_size = HIDDEN_SIZE;
    nn->output_size = OUTPUT_SIZE;

    nn->W1 = malloc(INPUT_SIZE * sizeof(double *));
    for (int i = 0; i < INPUT_SIZE; i++) {
        nn->W1[i] = malloc(HIDDEN_SIZE * sizeof(double));
        for (int j = 0; j < HIDDEN_SIZE; j++) {
            nn->W1[i][j] = random_weight();
        }
    }
    nn->b1 = calloc(HIDDEN_SIZE, sizeof(double));

    nn->W2 = malloc(HIDDEN_SIZE * sizeof(double *));
    for (int i = 0; i < HIDDEN_SIZE; i++) {
        nn->W2[i] = malloc(OUTPUT_SIZE * sizeof(double));
        for (int j = 0; j < OUTPUT_SIZE; j++) {
            nn->W2[i][j] = random_weight();
        }
    }
    nn->b2 = calloc(OUTPUT_SIZE, sizeof(double));
    return nn;
}

void nn_free(NeuralNetwork *nn)
{
    if (!nn) return;
    for (int i = 0; i < INPUT_SIZE; i++) free(nn->W1[i]);
    free(nn->W1);
    free(nn->b1);
    for (int i = 0; i < HIDDEN_SIZE; i++) free(nn->W2[i]);
    free(nn->W2);
    free(nn->b2);
    free(nn);
}

static void forward(NeuralNetwork *nn, double *input,
                    double *hidden, double *output)
{
    for (int j = 0; j < HIDDEN_SIZE; j++) {
        double sum = nn->b1[j];
        for (int i = 0; i < INPUT_SIZE; i++) {
            sum += input[i] * nn->W1[i][j];
        }
        hidden[j] = relu(sum);
    }
    double *raw = malloc(OUTPUT_SIZE * sizeof(double));
    for (int k = 0; k < OUTPUT_SIZE; k++) {
        double sum = nn->b2[k];
        for (int j = 0; j < HIDDEN_SIZE; j++) {
            sum += hidden[j] * nn->W2[j][k];
        }
        raw[k] = sum;
    }
    softmax(raw, output, OUTPUT_SIZE);
    free(raw);
}

void nn_train(NeuralNetwork *nn, double *input, int target_label)
{
    double hidden[HIDDEN_SIZE];
    double output[OUTPUT_SIZE];
    forward(nn, input, hidden, output);

    double delta_output[OUTPUT_SIZE];
    for (int i = 0; i < OUTPUT_SIZE; i++) {
        double target = (i == target_label) ? 1.0 : 0.0;
        delta_output[i] = output[i] - target;
    }

    double delta_hidden[HIDDEN_SIZE] = {0};
    for (int j = 0; j < HIDDEN_SIZE; j++) {
        double error = 0.0;
        for (int k = 0; k < OUTPUT_SIZE; k++) {
            error += delta_output[k] * nn->W2[j][k];
            nn->W2[j][k] -= LR * delta_output[k] * hidden[j];
        }
        delta_hidden[j] = error * relu_derivative(hidden[j]);
    }

    for (int i = 0; i < INPUT_SIZE; i++) {
        for (int j = 0; j < HIDDEN_SIZE; j++) {
            nn->W1[i][j] -= LR * delta_hidden[j] * input[i];
        }
    }

    for (int k = 0; k < OUTPUT_SIZE; k++) nn->b2[k] -= LR * delta_output[k];
    for (int j = 0; j < HIDDEN_SIZE; j++) nn->b1[j] -= LR * delta_hidden[j];
}

char nn_predict(NeuralNetwork *nn, double *input, double *confidence)
{
    double hidden[HIDDEN_SIZE];
    double output[OUTPUT_SIZE];
    forward(nn, input, hidden, output);
    int best = 0;
    double max_prob = output[0];
    for (int i = 1; i < OUTPUT_SIZE; i++) {
        if (output[i] > max_prob) {
            max_prob = output[i];
            best = i;
        }
    }
    if (confidence) *confidence = max_prob;
    return (char)('A' + best);
}

int nn_save(NeuralNetwork *nn, const char *filename)
{
    FILE *f = fopen(filename, "wb");
    if (!f) return 0;
    for (int i = 0; i < INPUT_SIZE; i++) {
        fwrite(nn->W1[i], sizeof(double), HIDDEN_SIZE, f);
    }
    fwrite(nn->b1, sizeof(double), HIDDEN_SIZE, f);
    for (int i = 0; i < HIDDEN_SIZE; i++) {
        fwrite(nn->W2[i], sizeof(double), OUTPUT_SIZE, f);
    }
    fwrite(nn->b2, sizeof(double), OUTPUT_SIZE, f);
    fclose(f);
    return 1;
}

NeuralNetwork *nn_load(const char *filename)
{
    FILE *f = fopen(filename, "rb");
    if (!f) return NULL;
    NeuralNetwork *nn = nn_init();
    size_t n = 0;
    for (int i = 0; i < INPUT_SIZE; i++) {
        n += fread(nn->W1[i], sizeof(double), HIDDEN_SIZE, f);
    }
    n += fread(nn->b1, sizeof(double), HIDDEN_SIZE, f);
    for (int i = 0; i < HIDDEN_SIZE; i++) {
        n += fread(nn->W2[i], sizeof(double), OUTPUT_SIZE, f);
    }
    n += fread(nn->b2, sizeof(double), OUTPUT_SIZE, f);
    fclose(f);
    size_t expected = (size_t)INPUT_SIZE * HIDDEN_SIZE + HIDDEN_SIZE
                      + (size_t)HIDDEN_SIZE * OUTPUT_SIZE + OUTPUT_SIZE;
    if (n != expected) {
        nn_free(nn);
        return NULL;
    }
    return nn;
}

char ocr_image(const char *img_path)
{
    if (global_nn == NULL) {
        global_nn = nn_load("weights.bin");
        if (global_nn == NULL) return '?';
    }

    SDL_Surface *img = IMG_Load(img_path);
    if (!img) return '?';

    SDL_Surface *conv = SDL_ConvertSurfaceFormat(img,
                            SDL_PIXELFORMAT_ARGB8888, 0);
    Uint32 *pixels = (Uint32 *)conv->pixels;
    int pitch = conv->pitch / 4;

    double input[INPUT_SIZE];

    int min_x = 28, max_x = 0, min_y = 28, max_y = 0;
    for (int y = 0; y < 28; y++) {
        for (int x = 0; x < 28; x++) {
            Uint8 r, g, b, a;
            SDL_GetRGBA(pixels[y * pitch + x], conv->format, &r, &g, &b, &a);
            if (r < 128) {
                if (x < min_x) min_x = x;
                if (x > max_x) max_x = x;
                if (y < min_y) min_y = y;
                if (y > max_y) max_y = y;
            }
        }
    }

    if (max_x < min_x || max_y < min_y) {
        for (int i = 0; i < INPUT_SIZE; i++) input[i] = 1.0;
    } else {
        int shift_x = 14 - (min_x + max_x) / 2;
        int shift_y = 14 - (min_y + max_y) / 2;

        for (int y = 0; y < 28; y++) {
            for (int x = 0; x < 28; x++) {
                int nx = x - shift_x;
                int ny = y - shift_y;
                if (nx >= 0 && nx < 28 && ny >= 0 && ny < 28) {
                    Uint8 r, g, b, a;
                    SDL_GetRGBA(pixels[ny * pitch + nx],
                                conv->format, &r, &g, &b, &a);
                    input[y * 28 + x] = (double)r / 255.0;
                } else {
                    input[y * 28 + x] = 1.0;
                }
            }
        }
    }
    SDL_FreeSurface(conv);
    SDL_FreeSurface(img);

    double confidence;
    char letter = nn_predict(global_nn, input, &confidence);
    return letter;
}

