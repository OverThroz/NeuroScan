/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Maxime
** Role   : Word search engine (8-direction algorithm)
*/

#ifndef SOLVER_H
#define SOLVER_H

#include "grid.h"
#include "wordlist.h"
#include "wordposition.h"

/*
** Searches for a single word across all 8 directions in the grid.
** Returns a WordPosition with start/end coordinates, or found = 0 if absent.
*/
WordPosition solver_find_word(const Grid *g, const char *word);

/*
** Searches for every word in 'wl' inside the grid.
** Returns a dynamically allocated array of WordResult (caller must free).
*/
WordResult *solver_solve_all(const Grid *g, const WordList *wl);

/*
** Prints a word result in "(x0,y0)(x1,y1)" or "Not found" format.
** Prefixes with the word label when quiet == 0.
*/
void solver_print_result(const WordResult *r, int quiet);

#endif /* SOLVER_H */



