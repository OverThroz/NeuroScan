#ifndef NEURAL_NET_H
#define NEURAL_NET_H

#include <stddef.h>

#define INPUT_SIZE 784
#define HIDDEN_SIZE 512    // Passage à 512 neurones
#define OUTPUT_SIZE 26
#define LEARNING_RATE 0.005
#define MOMENTUM 0.9       // Ajout du Momentum

typedef struct {
    int input_size;
    int hidden_size;
    int output_size;
    
    double **W1; 
    double *b1;
    double **vW1; // Vitesse pour Momentum
    double *vb1;
    
    double **W2;
    double *b2;
    double **vW2;
    double *vb2;
} NeuralNetwork;

NeuralNetwork *nn_init(void);
void nn_free(NeuralNetwork *nn);
void nn_train(NeuralNetwork *nn, double *input, int target_label);
char nn_predict(NeuralNetwork *nn, double *input, double *confidence);
int nn_save(NeuralNetwork *nn, const char *filename);
NeuralNetwork *nn_load(const char *filename);
char ocr_image(const char *img_path);

#endif
