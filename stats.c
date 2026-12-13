#include "stats.h"
#include <stdio.h>
#include <stdlib.h>

static int compare_doc_freq(const void *a, const void *b) {
    const TermEntry *ta = *(const TermEntry *const *)a;
    const TermEntry *tb = *(const TermEntry *const *)b;
    return tb->doc_freq - ta->doc_freq; //descending by document frequency
}
void show_statistics(const Index *index, const Document *docs, int num_docs) {
    int total_terms = 0;
    int i;
    for (i = 0; i < num_docs; i++) {
        total_terms += docs[i].total_terms;
    }
    int total_postings = 0;
    TermEntry *t;
    for (t = index->terms; t != NULL; t = t->next) {
        total_postings += t->doc_freq;
    }
    printf("\nCollection statistics:\n");
    printf("Documents: %d\n", num_docs);
    printf("Total terms: %d\n", total_terms);
    printf("Unique terms: %d\n", index->num_terms);

    printf("\nPer-document statistics:\n");
    int show_docs = (num_docs < 20) ? num_docs : 20;
    for (i = 0; i < show_docs; i++) {
        printf("%-24s %8d terms, %6d unique\n", docs[i].name, docs[i].total_terms, docs[i].unique_terms);
    }
    if (num_docs > show_docs) {
        printf("... and %d more documents\n", num_docs - show_docs);
    }
    printf("\nIndex statistics:\n");
    printf("Unique terms: %d\n", index->num_terms);
    printf("Total postings: %d\n", total_postings);

    TermEntry **arr = malloc(index->num_terms * sizeof(TermEntry *));
    if (arr != NULL) {
        int n = 0;
        for (t = index->terms; t != NULL; t = t->next) {
            arr[n++] = t;
        }
        qsort(arr, n, sizeof(TermEntry *), compare_doc_freq);
        int show = (n < 20) ? n : 20;
        printf("\nTop %d terms by document frequency:\n", show);
        for (i = 0; i < show; i++) {
            printf("%-24s %4d documents\n", arr[i]->term, arr[i]->doc_freq);
        }
        free(arr);
    }
}
