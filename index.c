#include "index.h"
#include "tokenizer.h"
#include "docs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "error_handling.h"

static unsigned long hash_string(const char *s) {
    unsigned long h = 5381;
    int c;
    while ((c = (unsigned char)*s++) != 0) {
        h = ((h << 5) + h) + (unsigned long)c; //h * 33 + c
    }
    return h % HASH_SIZE;
}
void index_init(Index *index) {
    if (index == NULL) {
        return;
    }
    index->terms = NULL;
    index->last = NULL;
    index->num_terms = 0;
    index->buckets = calloc(HASH_SIZE, sizeof(TermEntry *));
}
void index_rehash(Index *index) {
    if (index == NULL) {
        return;
    }
    if (index->buckets == NULL) {
        index->buckets = calloc(HASH_SIZE, sizeof(TermEntry *));
        if (index->buckets == NULL) {
            return;
        }
    } else {
        memset(index->buckets, 0, HASH_SIZE * sizeof(TermEntry *));
    }
    TermEntry *t;
    for (t = index->terms; t != NULL; t = t->next) {
        unsigned long b = hash_string(t->term);
        t->bucket_next = index->buckets[b];
        index->buckets[b] = t;
    }
}
int index_add_term(Index *index, const char *term, int doc_id) {
    if (doc_id < 0) {
        return -1;
    }
    if (index->buckets == NULL) {
        index_init(index);
        if (index->buckets == NULL) {
            return -3;
        }
    }
    unsigned long b = hash_string(term);
    TermEntry *e;
    for (e = index->buckets[b]; e != NULL; e = e->bucket_next) {
        if (strcmp(e->term, term) == 0) {
            break;
        }
    }
    if (e == NULL) {
        e = calloc(1, sizeof(TermEntry));
        if (e == NULL) {
            return -3;
        }
        e->term = malloc(strlen(term) + 1);
        if (e->term == NULL) {
            free(e);
            return -3;
        }
        strcpy(e->term, term);
        if (index->last == NULL) {
            index->terms = e;
        } else {
            index->last->next = e;
        }
        index->last = e;
        index->num_terms++;
        e->bucket_next = index->buckets[b];
        index->buckets[b] = e;
    }
    if (e->tail != NULL && e->tail->doc_id == doc_id) {
        e->tail->freq++;
        return 0; //same term in the same document: increment frequency only
    }
    Posting *p = malloc(sizeof(Posting));
    if (p == NULL) {
        return -3;
    }
    p->doc_id = doc_id;
    p->freq = 1;
    p->next = NULL;
    if (e->tail == NULL) {
        e->postings = p;
    } else {
        e->tail->next = p;
    }
    e->tail = p;
    e->doc_freq++;
    return 1; //new posting created
}
const TermEntry *find_term(const Index *index, const char *term) {
    if (index->buckets != NULL) {
        unsigned long b = hash_string(term);
        TermEntry *e;
        for (e = index->buckets[b]; e != NULL; e = e->bucket_next) {
            if (strcmp(e->term, term) == 0) {
                return e;
            }
        }
        return NULL;
    }
    TermEntry *e;
    for (e = index->terms; e != NULL; e = e->next) {
        if (strcmp(e->term, term) == 0) {
            return e;
        }
    }
    return NULL;
}
void free_index(Index *index) {
    if (index == NULL) {
        return;
    }
    TermEntry *t = index->terms;
    while (t != NULL) {
        TermEntry *next_term = t->next;
        Posting *p = t->postings;
        while (p != NULL) {
            Posting *next_post = p->next;
            free(p);
            p = next_post;
        }
        free(t->term);
        free(t);
        t = next_term;
    }
    free(index->buckets);
    index->terms = NULL;
    index->last = NULL;
    index->num_terms = 0;
    index->buckets = NULL;
}
typedef struct {
    Index *index;
    Document *docs;
    int doc_id;
    int failed;
} BuildContext;

static void build_token_cb(const char *token, void *context) {
    BuildContext *ctx = (BuildContext *)context;
    ctx->docs[ctx->doc_id].total_terms++;
    int r = index_add_term(ctx->index, token, ctx->doc_id);
    if (r == 1) {
        ctx->docs[ctx->doc_id].unique_terms++;
    } else if (r < 0) {
        ctx->failed = 1;
    }
}
int build_index(Document *docs, int num_docs, Index *index) {
    if (index->buckets != NULL) {
        free_index(index);
    }
    index_init(index);
    if (index->buckets == NULL) {
        return -1;
    }
    BuildContext ctx;
    ctx.index = index;
    ctx.docs = docs;
    ctx.failed = 0;
    int d;
    for (d = 0; d < num_docs; d++) {
        docs[d].total_terms = 0;
        docs[d].unique_terms = 0;
        ctx.doc_id = d;
        char *text = read_file_text(docs[d].path);
        if (text == NULL) {
            print_error("cannot read document", docs[d].path);
            continue;
        }
        tokenize_text(text, build_token_cb, &ctx);
        free(text);
        if (ctx.failed) {
            free_index(index);
            return -1;
        }
    }
    return 0;
}
