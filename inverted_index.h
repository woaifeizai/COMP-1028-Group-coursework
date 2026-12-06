#ifndef INVERTED_INDEX_H
#define INVERTED_INDEX_H

#define INDEX_TERM_SIZE 128

typedef struct Posting {
    int document_id;
    int term_frequency;
    struct Posting *next;
} Posting;

typedef struct IndexEntry {
    char term[INDEX_TERM_SIZE];
    Posting *postings;
    struct IndexEntry *next;
} IndexEntry;

typedef struct InvertedIndex {
    IndexEntry *head;
} InvertedIndex;

void inverted_index_init(InvertedIndex *index);

int inverted_index_add_token(
    InvertedIndex *index,
    int document_id,
    const char *token
);

void inverted_index_free(InvertedIndex *index);

#endif
