#include "ranking.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
double term_weight(int freq, int doc_freq, int num_docs, ScoreMode mode) {
    if (mode == SCORE_TFIDF) {
        if (doc_freq <= 0) {
            return 0.0;
        }
        return (double)freq * log((double)num_docs / (double)doc_freq);
    }
    return (double)freq; //the number of times the term appears
}
int rank_documents(const Index *index, char **query_terms, int num_terms, int num_docs, ScoreMode mode, SearchResult **out_results) {
    if (out_results == NULL) {
        return -1;
    }
    *out_results = NULL;
    if (index == NULL || query_terms == NULL || num_terms <= 0 || num_docs <= 0) {
        return 0;
    }
    if (num_terms > MAX_QUERY_TERMS) {
        printf("Warning: only the first %d query terms are used.\n", MAX_QUERY_TERMS);
        num_terms = MAX_QUERY_TERMS;
    }
    SearchResult *acc = calloc((size_t)num_docs, sizeof(SearchResult));
    if (acc == NULL) {
        return -1;
    }
    int i, k;
    for (i = 0; i < num_terms; i++) {
        int dup = 0;
        for (k = 0; k < i; k++) {
            if (strcmp(query_terms[i], query_terms[k]) == 0) {
                dup = 1;
                break;
            }
        }
        if (dup) {
            continue;//repeated query terms are counted only once
        }
        TermEntry *t = find_term(index, query_terms[i]);
        if (t== NULL) {
            continue;
        }
        Posting *p;
        for (p= t->postings; p!= NULL; p= p->next) {
            int id= p->doc_id;
            if (id < 0 || id >= num_docs) { //assume doc_id starts at 0
                continue;
            }
            acc[id].doc_id =id;
            acc[id].score+= term_weight(p->freq, t->doc_freq, num_docs, mode);
            if (!acc[id].matched[i]) {
                acc[id].matched[i] = 1;
                acc[id].matched_count++;
            }
        }
    }
    int count = 0;
    for (i = 0; i < num_docs; i++) {
        if (acc[i].matched_count > 0) {
            count++;
        }
    }
    if (count == 0) {
        free(acc);
        return 0;
    }
    SearchResult *results = malloc((size_t)count * sizeof(SearchResult));
    if (results == NULL) {
        free(acc);
        return -1;
    }
    int j = 0;
    for (i = 0; i < num_docs; i++) {
        if (acc[i].matched_count > 0) {
            results[j++] = acc[i];
        }
    }
    free(acc);
    sort_results(results, count);
    *out_results = results;
    return count;
}
int compare_results(const void *a, const void *b) {
    const SearchResult *ra = (const SearchResult *)a;
    const SearchResult *rb = (const SearchResult *)b;
    if (ra->score > rb->score) {
        return -1; //higher score first
    }
    if (ra->score < rb->score) {
        return 1;
    }
    return ra->doc_id - rb->doc_id; //smaller doc_id first
}
void sort_results(SearchResult *results, int count) {
    if (results == NULL || count <= 1) {
        return;
    }
    qsort(results, (size_t)count, sizeof(SearchResult), compare_results);
}
void free_results(SearchResult *results) {
    free(results);
}
void display_top_k(const SearchResult *results, int count, int k, char **query_terms, int num_terms, const Document *docs) {
    if (count <= 0) {
        printf("No documents matched.\n");
        return;
    }
    if (results == NULL || k <= 0) {
        return;
    }
    if (num_terms > MAX_QUERY_TERMS) {
        num_terms = MAX_QUERY_TERMS;
    }
    int n = (count < k) ? count : k;
    int i, j;
    printf("Top %d results:\n", n);
    printf("%-5s %-15s %7s  %s\n", "Rank", "File", "Score", "Matched Terms");
    for (i = 0; i < n; i++) {
        const SearchResult *r = &results[i];
        const char *name = (docs != NULL && docs[r->doc_id].name != NULL) ? docs[r->doc_id].name : "?";
        printf("%-5d %-15s %7.2f  ", i + 1, name, r->score);
        int printed = 0;
        for (j = 0; j < num_terms; j++) {
            if (r->matched[j]) {
                if (printed) {
                    printf(", ");
                }
                printf("%s", query_terms[j]);
                printed = 1;
            }
        }
        printf("\n");
    }
}
