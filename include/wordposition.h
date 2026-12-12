/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Maxime
** Role   : Structures for search results
*/

#ifndef WORDPOSITION_H
#define WORDPOSITION_H

/*
** Coordinates of a located word in the grid (0-indexed: x = col, y = row).
** 'found' is 1 if the word was located, 0 otherwise.
*/
typedef struct {
    int x0, y0;
    int x1, y1;
    int found;
} WordPosition;

/*
** Associates a word string with its search result coordinates in the grid.
*/
typedef struct {
    const char   *word;
    WordPosition  pos;
} WordResult;

#endif /* WORDPOSITION_H */


