#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "neural_net.h"

// Loads the entire dataset into memory
int load_dataset(const char *filename, double *inputs, int *labels, int max_samples) {
    FILE *f = fopen(filename, "r"); 
    if (f == NULL) return 0;
    int samples = 0;
    while (samples < max_samples && fscanf(f, "%d", &labels[samples]) == 1) {
        for (int i = 0; i < INPUT_SIZE; i++) {
            if (fscanf(f, "%lf", &inputs[samples * INPUT_SIZE + i]) != 1) { fclose(f); return samples; }
        }
        samples++;
    }
    fclose(f); 
    return samples;
}

// Calculates the accuracy percentage for a specific letter
double get_accuracy_for_letter(NeuralNetwork *nn, double *inputs, int *labels, int total_samples, int target_label) {
    int correct = 0;
    int total = 0;
    for (int i = 0; i < total_samples; i++) {
        if (labels[i] == target_label) {
            double conf;
            char pred = nn_predict(nn, &inputs[i * INPUT_SIZE], &conf);
            if ((pred - 'A') == target_label) correct++;
            total++;
        }
    }
    if (total == 0) return 0.0;
    return (double)correct / total;
}

int main() {
    srand(time(NULL));
    int max_samples = 10000; 
    double *inputs = malloc(max_samples * INPUT_SIZE * sizeof(double));
    int *labels = malloc(max_samples * sizeof(int));

    printf("Loading dataset...\n");
    int num_samples = load_dataset("dataset.txt", inputs, labels, max_samples);
    if (num_samples == 0) { printf("Dataset error\n"); return 1; }
    
    NeuralNetwork *nn = nn_init();
    
    // We will learn letters from A (0) to Z (25)
    int current_letter = 0;
    int total_epochs = 0;

    printf("Starting targeted learning on %d images...\n", num_samples);

    while (current_letter < 26) {
        char letter_char = 'A' + current_letter;
        
        // 1. Check the current accuracy for this letter
        double acc = get_accuracy_for_letter(nn, inputs, labels, num_samples, current_letter);
        
        if (acc >= 0.80) {
            printf("✅ Letter %c mastered (%.2f%%). Moving to the next letter!\n", letter_char, acc * 100);
            current_letter++;
            continue; // Move directly to the next letter check
        }

        // 2. If we are not at 80%, we train
        // Do a full "epoch", but target the current letter + a bit of review
        for (int i = 0; i < num_samples; i++) {
            int idx = rand() % num_samples; // Pick randomly
            
            // If it's the current letter, train on it 100%
            // If it's a previously learned letter, train on it 20% (to prevent forgetting)
            // If it's a future letter, ignore it
            if (labels[idx] == current_letter) {
                nn_train(nn, &inputs[idx * INPUT_SIZE], labels[idx]);
            } else if (labels[idx] < current_letter) {
                if (rand() % 100 < 20) { 
                    nn_train(nn, &inputs[idx * INPUT_SIZE], labels[idx]);
                }
            }
        }
        
        total_epochs++;
        if (total_epochs % 10 == 0) {
            printf("... Epoch %d finished. Currently learning letter %c (Current accuracy: %.1f%%)\n", 
                   total_epochs, letter_char, get_accuracy_for_letter(nn, inputs, labels, num_samples, current_letter) * 100);
        }
    }

    printf("🎉 ALL LETTERS HAVE BEEN LEARNED! Saving...\n");
    nn_save(nn, "weights.bin");
    
    free(inputs); free(labels); nn_free(nn);
    return 0;
}
