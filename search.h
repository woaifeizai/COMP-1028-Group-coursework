#ifndef SEARCH_H
#define SEARCH_H

#include "ranking.h"

//baseline linear scan for benchmarking, not the main search path.
int linear_search(const Document *docs, int num_docs, char **query_terms, int num_terms, SearchResult **out_results);

//phrase search: documents must contain all terms consecutively in order.
int phrase_search(const Index *index, const Document *docs, int num_docs, char **phrase_terms, int num_terms, SearchResult **out_results);

#endif
