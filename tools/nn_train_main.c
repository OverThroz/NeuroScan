#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "neural_net.h"

int load_dataset(const char *filename, double *inputs, int *labels, int max_samples) {
    FILE *f = fopen(filename, "r"); if (f == NULL) return 0;
    int samples = 0;
    while (samples < max_samples && fscanf(f, "%d", &labels[samples]) == 1) {
        for (int i = 0; i < INPUT_SIZE; i++) {
            if (fscanf(f, "%lf", &inputs[samples * INPUT_SIZE + i]) != 1) { fclose(f); return samples; }
        }
        samples++;
    }
    fclose(f); return samples;
}

void shuffle_dataset(double *inputs, int *labels, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tl = labels[i]; labels[i] = labels[j]; labels[j] = tl;
        for (int k = 0; k < INPUT_SIZE; k++) {
            double tv = inputs[i * INPUT_SIZE + k];
            inputs[i * INPUT_SIZE + k] = inputs[j * INPUT_SIZE + k];
            inputs[j * INPUT_SIZE + k] = tv;
        }
    }
}

int main(void) {
    srand(time(NULL));
    // On augmente max_samples pour charger les ~10400 images
    int max_samples = 10000; 
    double *inputs = malloc(max_samples * INPUT_SIZE * sizeof(double));
    int *labels = malloc(max_samples * sizeof(int));

    printf("Chargement du dataset...\n");
    int num_samples = load_dataset("dataset.txt", inputs, labels, max_samples);
    if (num_samples == 0) { printf("Erreur dataset\n"); return 1; }
    
    printf("Debut entrainement sur %d images...\n", num_samples);
    NeuralNetwork *nn = nn_init();
    
    // On augmente le nombre d'epochs pour qu'il apprenne mieux
    int epochs = 150; 

    for (int epoch = 0; epoch < epochs; epoch++) {
        shuffle_dataset(inputs, labels, num_samples);
        for (int i = 0; i < num_samples; i++) {
            nn_train(nn, &inputs[i * INPUT_SIZE], labels[i]);
        }
        printf("Epoch %d / %d terminee.\n", epoch + 1, epochs);
    }

    nn_save(nn, "weights.bin");
    printf("Modele sauvegarde !\n");
    
    free(inputs); free(labels); nn_free(nn);
    return 0;
}

