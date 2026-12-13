#include "search.h"
#include "tokenizer.h"
#include "docs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char **terms;
    int *counts;
    int n;
    int total;
} ScanContext;

static void scan_token_cb(const char *token, void *context) {
    ScanContext *s = (ScanContext *)context;
    int i;
    for (i = 0; i < s->n; i++) {
        if (strcmp(token, s->terms[i]) == 0) {
            s->counts[i]++;
            s->total++;
            break;
        }
    }
}
static int unique_query_terms(char **terms, int num_terms, const char **out, int max_out) {
    int u = 0, i, k;
    for (i = 0; i < num_terms && u < max_out; i++) {
        int dup = 0;
        for (k = 0; k < u; k++) {
            if (strcmp(terms[i], out[k]) == 0) {
                dup = 1;
                break;
            }
        }
        if (!dup) {
            out[u++] = terms[i];
        }
    }
    return u;
}
int linear_search(const Document *docs, int num_docs, char **query_terms, int num_terms, SearchResult **out_results) {
    *out_results = NULL;
    if (num_docs <= 0 || num_terms <= 0) {
        return 0;
    }
    const char *uniq[MAX_QUERY_TERMS];
    int un = unique_query_terms(query_terms, num_terms, uniq, MAX_QUERY_TERMS);
    if (un == 0) {
        return 0;
    }
    SearchResult *acc = calloc(num_docs, sizeof(SearchResult));
    if (acc == NULL) {
        return -1;
    }
    int d;
    for (d = 0; d < num_docs; d++) {
        acc[d].doc_id = d;
        int counts[MAX_QUERY_TERMS] = {0};
        ScanContext ctx;
        ctx.terms = uniq;
        ctx.counts = counts;
        ctx.n = un;
        ctx.total = 0;
        char *text = read_file_text(docs[d].path);
        if (text == NULL) {
            continue;
        }
        tokenize_text(text, scan_token_cb, &ctx);
        free(text);
        if (ctx.total <= 0) {
            continue;
        }
        acc[d].score = 0.0;
        int i, u;
        for (u = 0; u < un; u++) {
            if (counts[u] > 0) {
                acc[d].score += (double)counts[u];
                for (i = 0; i < num_terms; i++) {
                    if (strcmp(query_terms[i], uniq[u]) == 0) {
                        acc[d].matched[i] = 1;
                        acc[d].matched_count++;
                        break; //mark only the first occurrence, like rank_documents
                    }
                }
            }
        }
    }
    int count = 0, i;
    for (i = 0; i < num_docs; i++) {
        if (acc[i].score > 0.0) {
            count++;
        }
    }
    if (count == 0) {
        free(acc);
        return 0;
    }
    SearchResult *res = malloc(count * sizeof(SearchResult));
    if (res == NULL) {
        free(acc);
        return -1;
    }
    int j = 0;
    for (i = 0; i < num_docs; i++) {
        if (acc[i].score > 0.0) {
            res[j++] = acc[i];
        }
    }
    free(acc);
    sort_results(res, count);
    *out_results = res;
    return count;
}
typedef struct {
    const char **phrase;
    int plen;
    char **ring;
    int pos;
    int filled;
    int count;
} PhraseContext;
static void phrase_token_cb(const char *token, void *context) {
    PhraseContext *p = (PhraseContext *)context;
    if (p->ring == NULL) {
        return;
    }
    free(p->ring[p->pos]);
    p->ring[p->pos] = malloc(strlen(token) + 1);
    if (p->ring[p->pos] != NULL) {
        strcpy(p->ring[p->pos], token);
    }
    p->pos = (p->pos + 1) % p->plen;
    if (p->filled < p->plen) {
        p->filled++;
    }
    if (p->filled == p->plen) {
        int ok = 1;
        int i;
        for (i = 0; i < p->plen; i++) {
            int idx = (p->pos + i) % p->plen;
            if (p->ring[idx] == NULL || strcmp(p->ring[idx], p->phrase[i]) != 0) {
                ok = 0;
                break;
            }
        }
        if (ok) {
            p->count++;
        }
    }
}
static int posting_has(const TermEntry *t, int doc_id) {
    Posting *p;
    for (p = t->postings; p != NULL; p = p->next) {
        if (p->doc_id == doc_id) {
            return 1;
        }
        if (p->doc_id > doc_id) {
            return 0;
        }
    }
    return 0;
}
int phrase_search(const Index *index, const Document *docs, int num_docs, char **phrase_terms, int num_terms, SearchResult **out_results) {
    *out_results = NULL;
    if (num_docs <= 0 || num_terms < 2) {
        return 0;
    }
    const TermEntry *first = find_term(index, phrase_terms[0]);
    if (first == NULL || first->doc_freq == 0) {
        return 0;
    }
    int *cands = malloc(first->doc_freq * sizeof(int));
    if (cands == NULL) {
        return -1;
    }
    int nc = 0;
    Posting *p;
    for (p = first->postings; p != NULL; p = p->next) {
        int ok = 1;
        int i;
        for (i = 1; i < num_terms; i++) {
            const TermEntry *t = find_term(index, phrase_terms[i]);
            if (t == NULL || !posting_has(t, p->doc_id)) {
                ok = 0;
                break;
            }
        }
        if (ok) {
            cands[nc++] = p->doc_id;
        }
    }
    if (nc == 0) {
        free(cands);
        return 0;
    }
    SearchResult *acc = calloc(num_docs, sizeof(SearchResult));
    if (acc == NULL) {
        free(cands);
        return -1;
    }
    int i;
    for (i = 0; i < nc; i++) {
        int c = cands[i];
        char *text = read_file_text(docs[c].path);
        if (text == NULL) {
            continue;
        }
        PhraseContext pc;
        pc.phrase = (const char **)phrase_terms;
        pc.plen = num_terms;
        pc.ring = calloc(num_terms, sizeof(char *));
        pc.pos = 0;
        pc.filled = 0;
        pc.count = 0;
        if (pc.ring != NULL) {
            tokenize_text(text, phrase_token_cb, &pc);
            int j;
            for (j = 0; j < num_terms; j++) {
                free(pc.ring[j]);
            }
            free(pc.ring);
        }
        free(text);
        if (pc.count > 0) {
            acc[c].doc_id = c;
            acc[c].score = (double)pc.count;
            int j;
            for (j = 0; j < num_terms; j++) {
                acc[c].matched[j] = 1;
            }
            acc[c].matched_count = num_terms;
        }
    }
    free(cands);
    int count = 0;
    for (i = 0; i < num_docs; i++) {
        if (acc[i].score > 0.0) {
            count++;
        }
    }
    if (count == 0) {
        free(acc);
        return 0;
    }
    SearchResult *res = malloc(count * sizeof(SearchResult));
    if (res == NULL) {
        free(acc);
        return -1;
    }
    int j = 0;
    for (i = 0; i < num_docs; i++) {
        if (acc[i].score > 0.0) {
            res[j++] = acc[i];
        }
    }
    free(acc);
    sort_results(res, count);
    *out_results = res;
    return count;
}
