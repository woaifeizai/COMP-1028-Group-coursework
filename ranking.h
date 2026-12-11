#ifndef RANKING_H
#define RANKING_H

#define MAX_QUERY_TERMS 32
//Assumed index type
typedef struct Posting {
    int doc_id;
    int freq;                 //times this term appears in this document
    struct Posting *next;
} Posting;
typedef struct TermEntry {
    char *term;
    int doc_freq;             //number of documents that contain this term
    Posting *postings;
    struct TermEntry *next;
} TermEntry;
typedef struct Index {
    TermEntry *terms;         //head of the term linked list
} Index;
typedef struct Document {
    char *name;               //file name printed in the result table
} Document;
typedef struct {
    int doc_id;
    double score;
    int matched[MAX_QUERY_TERMS]; //matched[i] = 1 when query term i is in this document
    int matched_count;            //number of different query terms matched
} SearchResult;
typedef enum {
    SCORE_BASIC_TF = 0,
    SCORE_TFIDF = 1
} ScoreMode;
TermEntry *find_term(const Index *index, const char *term);
int rank_documents(const Index *index, char **query_terms, int num_terms, int num_docs, ScoreMode mode, SearchResult **out_results);
double term_weight(int freq, int doc_freq, int num_docs, ScoreMode mode);
int compare_results(const void *a, const void *b);
void sort_results(SearchResult *results, int count);
void display_top_k(const SearchResult *results, int count, int k, char **query_terms, int num_terms, const Document *docs);
void free_results(SearchResult *results);
#endif
