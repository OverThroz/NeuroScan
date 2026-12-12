/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Ibrahima
** Role   : Multi-Layer Perceptron (MLP) neural network for character OCR
*/

#ifndef NEURAL_NET_H
#define NEURAL_NET_H

#include <stddef.h>

#define INPUT_SIZE 784
#define HIDDEN_SIZE 512
#define OUTPUT_SIZE 26
#define LEARNING_RATE 0.005
#define MOMENTUM 0.9

/*
** Two-layer Multi-Layer Perceptron (784 -> 512 -> 26) with momentum buffers.
*/
typedef struct {
    int input_size;
    int hidden_size;
    int output_size;

    double **W1;
    double *b1;
    double **vW1;
    double *vb1;

    double **W2;
    double *b2;
    double **vW2;
    double *vb2;
} NeuralNetwork;

/*
** Allocates and initializes the MLP weights (He/Xavier) and momentum arrays.
** Returns a pointer to the allocated network, or NULL on failure.
*/
NeuralNetwork *nn_init(void);

/*
** Frees all weight matrices, bias vectors, momentum buffers, and the struct.
*/
void nn_free(NeuralNetwork *nn);

/*
** Performs one forward and backward propagation pass on a 784-pixel input
** vector and updates weights using SGD with momentum for target_label (0..25).
*/
void nn_train(NeuralNetwork *nn, double *input, int target_label);

/*
** Runs forward inference on a normalized 784-double input vector.
** Returns the predicted uppercase letter ('A'-'Z') and writes its softmax
** probability into *confidence if non-NULL.
*/
char nn_predict(NeuralNetwork *nn, double *input, double *confidence);

/*
** Serializes the network architecture, weights, and biases to a binary file.
** Returns 0 on success, -1 on I/O error.
*/
int nn_save(NeuralNetwork *nn, const char *filename);

/*
** Loads a previously saved NeuralNetwork from a binary file.
** Returns the loaded network pointer, or NULL on failure.
*/
NeuralNetwork *nn_load(const char *filename);

/*
** Loads a single character image from disk, normalizes it, and runs OCR
** inference using the default weights file. Returns the predicted char.
*/
char ocr_image(const char *img_path);

#endif /* NEURAL_NET_H */



