#ifndef INDEX_H
#define INDEX_H

#define MAX_TERM_LEN 128
#define HASH_SIZE 65536

typedef struct Posting {
    int doc_id;
    int freq;              //times this term appears in this document
    struct Posting *next;
} Posting;

typedef struct TermEntry {
    char *term;            //normalized term
    int doc_freq;          //number of documents that contain this term
    Posting *postings;     //posting list, doc_id in increasing order
    Posting *tail;         //last posting node, used for fast append
    struct TermEntry *next;        //insertion-order list
    struct TermEntry *bucket_next; //hash bucket chain
} TermEntry;

typedef struct Index {
    TermEntry *terms;      //head of the insertion-order list
    TermEntry *last;       //tail of the insertion-order list
    int num_terms;
    TermEntry **buckets;   //hash table with hash_size chains
} Index;

typedef struct Document {
    char *name;            //file name
    char *path;            //full path used to open the file
    int total_terms;       //total tokens in this document
    int unique_terms;      //distinct terms in this document
} Document;

void index_init(Index *index);
void index_rehash(Index *index);
int index_add_term(Index *index, const char *term, int doc_id);
const TermEntry *find_term(const Index *index, const char *term);
void free_index(Index *index);
int build_index(Document *docs, int num_docs, Index *index);

#endif
