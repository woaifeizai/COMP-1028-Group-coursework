#include "persist.h"
#include <stdlib.h>
#include <string.h>
#include "error_handling.h"

int write_string(FILE *fp, const char *s) {
    if (fp == NULL || s == NULL) {
        return -1;
    }
    int len = (int)strlen(s);
    if (fwrite(&len, sizeof(int), 1, fp) != 1) {
        return -1;
    }
    if (fwrite(s, 1, (size_t)len, fp) != (size_t)len) {
        return -1;
    }
    return 0;
}
char *read_string(FILE *fp, int max_len) {
    int len;
    if (fread(&len, sizeof(int), 1, fp) != 1) {
        return NULL;
    }
    if (len <= 0 || len > max_len) {
        return NULL; //bad length means the file is corrupt
    }
    char *s = malloc((size_t)len + 1);
    if (s == NULL) {
        return NULL;
    }
    if (fread(s, 1, (size_t)len, fp) != (size_t)len) {
        free(s);
        return NULL;
    }
    s[len] = '\0';
    return s;
}
long get_file_size(FILE *fp) {
    if (fp == NULL) {
        return -1;
    }
    long cur = ftell(fp);
    if (cur < 0 || fseek(fp, 0, SEEK_END) != 0) {
        return -1;
    }
    long size = ftell(fp);
    fseek(fp, cur, SEEK_SET);
    return size;
}
int save_index(const char *path, const Index *index, const Document *docs, int num_docs) {
    if (index == NULL || docs == NULL || num_docs < 0) {
        return -1;
    }
    FILE *fp = fopen(path, "wb"); //binary mode is required on windows
    if (fp == NULL) {
        print_error("cannot open index file for writing", NULL);
        return -1;
    }
    if (fwrite(INDEX_MAGIC, 1, 4, fp) != 4) {
        goto fail;
    }
    int version = INDEX_VERSION;
    if (fwrite(&version, sizeof(int), 1, fp) != 1) {
        goto fail;
    }
    if (fwrite(&num_docs, sizeof(int), 1, fp) != 1) {
        goto fail;
    }
    long num_terms_pos = ftell(fp);
    int placeholder = 0;
    if (fwrite(&placeholder, sizeof(int), 1, fp) != 1) {
        goto fail;
    }
    int i;
    for (i = 0; i < num_docs; i++) {
        if (docs[i].name == NULL || docs[i].name[0] == '\0' || (int)strlen(docs[i].name) > MAX_NAME_LEN) {
            print_error("document name is empty or too long", NULL);
            goto fail;
        }
        if (docs[i].path == NULL || docs[i].path[0] == '\0' || (int)strlen(docs[i].path) > MAX_PATH_LEN) {
            print_error("document path is empty or too long", NULL);
            goto fail;
        }
        if (write_string(fp, docs[i].name) != 0) {
            goto fail;
        }
        if (write_string(fp, docs[i].path) != 0) {
            goto fail;
        }
        if (fwrite(&docs[i].total_terms, sizeof(int), 1, fp) != 1) {
            goto fail;
        }
        if (fwrite(&docs[i].unique_terms, sizeof(int), 1, fp) != 1) {
            goto fail;
        }
    }
    int term_count = 0;
    TermEntry *t;
    for (t = index->terms; t != NULL; t = t->next) {
        if (t->term == NULL || t->term[0] == '\0' || (int)strlen(t->term) > MAX_TERM_LEN) {
            print_error("term is empty or too long", NULL);
            goto fail;
        }
        if (write_string(fp, t->term) != 0) {
            goto fail;
        }
        int post_count = 0;
        Posting *p;
        for (p = t->postings; p != NULL; p = p->next) {
            post_count++;
        }
        if (fwrite(&post_count, sizeof(int), 1, fp) != 1) {
            goto fail;
        }
        for (p = t->postings; p != NULL; p = p->next) {
            if (fwrite(&p->doc_id, sizeof(int), 1, fp) != 1) {
                goto fail;
            }
            if (fwrite(&p->freq, sizeof(int), 1, fp) != 1) {
                goto fail;
            }
        }
        term_count++;
    }
    if (fseek(fp, num_terms_pos, SEEK_SET) != 0) {
        goto fail;
    }
    if (fwrite(&term_count, sizeof(int), 1, fp) != 1) {
        goto fail;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        goto fail;
    }
    long size = ftell(fp);
    fclose(fp);
    printf("Index saved (%ld bytes, %d terms).\n", size, term_count);
    return 0;

fail:
    fclose(fp);
    return -1;
}
int load_index(const char *path, Index *index, Document **docs, int *num_docs) {
    Document *d = NULL;
    int i;
    if (index == NULL || docs == NULL || num_docs == NULL) {
        return -1;
    }
    *docs = NULL;
    *num_docs = 0;
    FILE *fp = fopen(path, "rb"); //binary mode is required on windows
    if (fp == NULL) {
        print_error("index file not found, please build index first", NULL);
        return -1;
    }
    long file_size = get_file_size(fp);
    index_init(index);
    if (index->buckets == NULL) {
        fclose(fp);
        return -1;
    }
    char magic[4];
    if (fread(magic, 1, 4, fp) != 4 || memcmp(magic, INDEX_MAGIC, 4) != 0) {
        print_error("not an index file (bad magic number)", NULL);
        goto fail;
    }
    int version = 0;
    if (fread(&version, sizeof(int), 1, fp) != 1 || version != INDEX_VERSION) {
        print_error("unsupported index version", NULL);
        goto fail;
    }
    int n_docs = 0, n_terms = 0;
    if (fread(&n_docs, sizeof(int), 1, fp) != 1 || n_docs < 0) {
        print_error("index file is corrupt (document count)", NULL);
        goto fail;
    }
    if (fread(&n_terms, sizeof(int), 1, fp) != 1 || n_terms < 0) {
        print_error("index file is corrupt (term count)", NULL);
        goto fail;
    }
    if (n_docs > 0) {
        d = calloc((size_t)n_docs, sizeof(Document));
        if (d == NULL) {
            goto fail;
        }
    }
    for (i = 0; i < n_docs; i++) {
        d[i].name = read_string(fp, MAX_NAME_LEN);
        if (d[i].name == NULL) {
            print_error("index file is truncated or corrupt", NULL);
            goto fail;
        }
        d[i].path = read_string(fp, MAX_PATH_LEN);
        if (d[i].path == NULL) {
            print_error("index file is truncated or corrupt", NULL);
            goto fail;
        }
        if (fread(&d[i].total_terms, sizeof(int), 1, fp) != 1) {
            goto fail;
        }
        if (fread(&d[i].unique_terms, sizeof(int), 1, fp) != 1) {
            goto fail;
        }
    }
    TermEntry *term_tail = NULL;
    for (i = 0; i < n_terms; i++) {
        TermEntry *t = calloc(1, sizeof(TermEntry));
        if (t == NULL) {
            goto fail;
        }
        t->term = read_string(fp, MAX_TERM_LEN);
        if (t->term == NULL) {
            print_error("index file is truncated or corrupt", NULL);
            free(t);
            goto fail;
        }
        if (fread(&t->doc_freq, sizeof(int), 1, fp) != 1) {
            free(t->term);
            free(t);
            goto fail;
        }
        if (t->doc_freq < 0 || t->doc_freq > n_docs) {
            free(t->term);
            free(t);
            goto fail;
        }
        if (term_tail == NULL) {
            index->terms = t;
        } else {
            term_tail->next = t;
        }
        term_tail = t;
        Posting *post_tail = NULL;
        int j;
        for (j = 0; j < t->doc_freq; j++) {
            Posting *p = calloc(1, sizeof(Posting));
            if (p == NULL) {
                goto fail;
            }
            if (fread(&p->doc_id, sizeof(int), 1, fp) != 1) {
                free(p);
                goto fail;
            }
            if (fread(&p->freq, sizeof(int), 1, fp) != 1) {
                free(p);
                goto fail;
            }
            if (p->doc_id < 0 || p->doc_id >= n_docs || p->freq < 0) {
                free(p);
                goto fail;
            }
            if (post_tail == NULL) {
                t->postings = p;
            } else {
                post_tail->next = p;
            }
            post_tail = p;
        }
        t->tail = post_tail;
    }
    index->last = term_tail;
    index->num_terms = n_terms;
    index_rehash(index);
    fclose(fp);
    *docs = d;
    *num_docs = n_docs;
    printf("Index loaded (%d documents, %d terms, %ld bytes).\n", n_docs, n_terms, file_size);
    return 0;

fail:
    if (d != NULL) {
        for (i = 0; i < n_docs; i++) {
            free(d[i].name);
            free(d[i].path);
        }
    }
    free(d);
    free_index(index);
    fclose(fp);
    return -1;
}
