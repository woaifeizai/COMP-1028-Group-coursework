#ifndef TOKENIZER_H
#define TOKENIZER_H

#include "index.h" //max_term_len

typedef void (*TokenCallback)(const char *token, void *context);

void tokenize_text(const char *text, TokenCallback callback, void *context);
int tokenize_query(char *line, char **terms, int max_terms);
void free_query_terms(char **terms, int num_terms);

#endif
