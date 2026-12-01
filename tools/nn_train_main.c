#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "neural_net.h"


/*void load_image_to_input(const char *path, double *input) {
    for (int i = 0; i < INPUT_SIZE; i++) {
        input[i] = (double)(rand() % 2); 
    }
}*/

int main(void) {
    srand(time(NULL));
    NeuralNetwork *nn = nn_init();
    
    printf("Début de l'entraînement...\n");
    
    // BOUCLE D'ENTRAÎNEMENT
    int epochs = 10;
    int num_samples = 1000; 
    
    for (int epoch = 0; epoch < epochs; epoch++) {
        for (int i = 0; i < num_samples; i++) {
            double input[INPUT_SIZE];
            int target_label = i % OUTPUT_SIZE; 
            
            // load_image_to_input("dataset/img.bmp", input);
            
            nn_train(nn, input, target_label);
        }
        printf("Epoch %d terminée.\n", epoch + 1);
    }

    // Sauvegarde des poids (crée un fichier weights.bin)
    if (nn_save(nn, "weights.bin")) {
        printf("Modèle sauvegardé avec succès !\n");
    }

    nn_free(nn);
    return 0;
}





/*int load_dataset(const char *filename, double *inputs, int *labels, int max_samples) {
    FILE *f = fopen(filename, "r");
    if (f == NULL) {
        return 0;
    }

    int samples = 0;
    while (samples < max_samples) {
        int label;
        if (fscanf(f, "%d", &label) != 1) {
            break;
        }
        labels[samples] = label;

        for (int i = 0; i < INPUT_SIZE; i++) {
            int pixel;
            if (fscanf(f, "%d", &pixel) != 1) {
                fclose(f);
                return samples;
            }
            inputs[samples * INPUT_SIZE + i] = (double)pixel / 255.0;
        }
        samples++;
    }
    fclose(f);
    return samples;
}

int main(void) {
    int max_samples = 10000;
    double *inputs = malloc(max_samples * INPUT_SIZE * sizeof(double));
    int *labels = malloc(max_samples * sizeof(int));

    if (inputs == NULL || labels == NULL) {
        return 1;
    }

    int num_samples = load_dataset("dataset.txt", inputs, labels, max_samples);

    if (num_samples == 0) {
        free(inputs);
        free(labels);
        return 1;
    }

    NeuralNetwork *nn = nn_init();
    int epochs = 10;

    for (int epoch = 0; epoch < epochs; epoch++) {
        for (int i = 0; i < num_samples; i++) {
            nn_train(nn, &inputs[i * INPUT_SIZE], labels[i]);
        }
    }

    nn_save(nn, "weights.bin");

    free(inputs);
    free(labels);
    nn_free(nn);

    return 0;
}*/

