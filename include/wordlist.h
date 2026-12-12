/*
** EPITA - SAE S3 - 2026
** Project NeuroScan
** Author : Maxime
** Role   : Structure to store the list of words to search
*/

#ifndef WORDLIST_H
#define WORDLIST_H

/*
** Dynamic list of target words with automatic capacity resizing.
*/
typedef struct {
    int    count;
    int    capacity;
    char **words;
} WordList;

/*
** Allocates an empty WordList with the given initial capacity (defaults to 1).
** Returns NULL on allocation failure.
*/
WordList *wordlist_create(int capacity);

/*
** Frees every stored word string and the WordList structure. Safe on NULL.
*/
void      wordlist_free(WordList *wl);

/*
** Appends a deep copy of 'word' to the list, expanding capacity if needed.
** Returns 0 on success, -1 on allocation failure.
*/
int       wordlist_add(WordList *wl, const char *word);

/*
** Returns a read-only pointer to the word at 'index', or NULL if out of range.
*/
const char *wordlist_get(const WordList *wl, int index);

#endif /* WORDLIST_H */



