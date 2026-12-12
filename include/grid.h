/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Maxime
** Role   : Core data structures (the Grid)
*/

#ifndef GRID_H
#define GRID_H

/*
** Structure representing the word search grid.
** Uses a dynamically allocated 2D array indexed as cells[row][col].
*/
typedef struct {
    int   rows;
    int   cols;
    char **cells;
} Grid;

/*
** Allocates a rows x cols grid and initializes all cells to '\0'.
** Returns NULL if dimensions are invalid (<= 0) or on allocation failure.
*/
Grid *grid_create(int rows, int cols);

/*
** Frees each row of the grid and then the main structure. Safe on NULL.
*/
void  grid_free(Grid *g);

/*
** Safe getter: returns the character at (row, col), or '\0' if out of bounds.
*/
char  grid_get(const Grid *g, int row, int col);

/*
** Safe setter: writes character c at (row, col) if coordinates are in bounds.
*/
void  grid_set(Grid *g, int row, int col, char c);

/*
** Loads a grid from a text file ("rows cols" header followed by letter rows).
** Returns NULL if the file cannot be opened or is malformed.
*/
Grid *grid_load(const char *path);

/*
** Prints the grid dimensions and formatted letter matrix to stdout.
*/
void  grid_print(const Grid *g);

#endif /* GRID_H */


