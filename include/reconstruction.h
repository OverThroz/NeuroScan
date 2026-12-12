/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Maxime
** Role   : Bridge between OCR and Solver (Grid reconstruction)
*/

#ifndef RECONSTRUCTION_H
#define RECONSTRUCTION_H

#include "grid.h"
#include "wordlist.h"

/*
** Converts a raw 2D character matrix produced by OCR into a Grid structure.
** Returns NULL on invalid dimensions or allocation failure.
*/
Grid *recon_grid(char **matrix, int rows, int cols);

/*
** Converts an array of recognized word strings into a WordList structure.
** Returns NULL on allocation failure.
*/
WordList *recon_wordlist(char **strings, int n);

/*
** Post-processes the grid to fix common OCR digit-to-letter confusions
** ('0' -> 'O', '1' -> 'I', '5' -> 'S', '8' -> 'B'). Returns modified count.
*/
int recon_fix_ocr(Grid *g);

#endif /* RECONSTRUCTION_H */



