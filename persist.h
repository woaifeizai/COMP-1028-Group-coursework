#ifndef PERSIST_H
#define PERSIST_H

#include <stdio.h>
#include "index.h"

#define INDEX_MAGIC   "DSIX"
#define INDEX_VERSION 2
#define MAX_NAME_LEN  1024  //sanity limit when reading a document name
#define MAX_PATH_LEN  4096  //sanity limit when reading a document path

int save_index(const char *path, const Index *index, const Document *docs, int num_docs);
int load_index(const char *path, Index *index, Document **docs, int *num_docs);

int write_string(FILE *fp, const char *s);
char *read_string(FILE *fp, int max_len);
long get_file_size(FILE *fp);

#endif
