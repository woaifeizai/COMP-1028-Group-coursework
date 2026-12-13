#include <stddef.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "tokenizer.h"

void tokenize_text(const char *text, TokenCallback callback, void *context) {
    char token[MAX_TERM_LEN + 1];
    int length = 0;
    int i = 0;
    for (;;) {
        unsigned char c = (unsigned char)text[i];
        if (isalnum(c)) {
            if (length < MAX_TERM_LEN) {
                token[length++] = (char)tolower(c);
            }
        } else if (length > 0) {
            token[length] = '\0';
            if (length >= 2) { //skip one-letter tokens such as the "t" in "don't"
                callback(token, context);
            }
            length = 0;
        }
        if (text[i] == '\0') {
            break;
        }
        i++;
    }
}
typedef struct {
    char **terms;
    int max_terms;
    int count;
    int failed;
} QueryContext;

static void query_token_cb(const char *token, void *context) {
    QueryContext *q = (QueryContext *)context;
    if (q->count >= q->max_terms) {
        return;
    }
    char *copy = malloc(strlen(token) + 1);
    if (copy == NULL) {
        q->failed = 1;
        return;
    }
    strcpy(copy, token);
    q->terms[q->count++] = copy;
}
int tokenize_query(char *line, char **terms, int max_terms) {
    QueryContext q;
    q.terms = terms;
    q.max_terms = max_terms;
    q.count = 0;
    q.failed = 0;
    tokenize_text(line, query_token_cb, &q);
    if (q.failed) {
        free_query_terms(terms, q.count);
        return -1;
    }
    return q.count;
}
void free_query_terms(char **terms, int num_terms) {
    int i;
    if (terms == NULL) {
        return;
    }
    for (i = 0; i < num_terms; i++) {
        free(terms[i]);
    }
}
