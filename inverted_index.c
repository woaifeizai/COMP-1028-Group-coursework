#include <stdlib.h>
#include <string.h>
#include "inverted_index.h"
void inverted_index_init(InvertedIndex *index)
{
    if (index == NULL) {
        return;
    }

    index->head = NULL;
}
int inverted_index_add_token(
    InvertedIndex *index,
    int document_id,
    const char *token
)
{
    IndexEntry *entry;
    Posting *posting;
    size_t token_length;

    if (index == NULL || token == NULL || token[0] == '\0') {
        return 0;
    }

    if (document_id < 0) {
        return 0;
    }

    token_length = strlen(token);

    if (token_length >= INDEX_TERM_SIZE) {
        return 0;
    }

    entry = index->head;

    while (entry != NULL && strcmp(entry->term, token) != 0) {
        entry = entry->next;
    }

    if (entry == NULL) {
        entry = malloc(sizeof(IndexEntry));

        if (entry == NULL) {
            return 0;
        }

        strcpy(entry->term, token);
        entry->postings = NULL;
        entry->next = index->head;
        index->head = entry;
    }

    posting = entry->postings;

    while (posting != NULL && posting->document_id != document_id) {
        posting = posting->next;
    }

    if (posting != NULL) {
        posting->term_frequency++;
        return 1;
    }

    posting = malloc(sizeof(Posting));

    if (posting == NULL) {
        return 0;
    }

    posting->document_id = document_id;
    posting->term_frequency = 1;
    posting->next = entry->postings;
    entry->postings = posting;

    return 1;
}
void inverted_index_free(InvertedIndex *index)
{
    IndexEntry *entry;

    if (index == NULL) {
        return;
    }

    entry = index->head;

    while (entry != NULL) {
        IndexEntry *next_entry = entry->next;
        Posting *posting = entry->postings;

        while (posting != NULL) {
            Posting *next_posting = posting->next;
            free(posting);
            posting = next_posting;
        }

        free(entry);
        entry = next_entry;
    }

    index->head = NULL;
}
