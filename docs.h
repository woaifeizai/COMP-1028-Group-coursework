#ifndef DOCS_H
#define DOCS_H

#include "index.h"

int load_collection(const char *folder, Document **docs, int *num_docs);
void free_documents(Document *docs, int num_docs);
void view_document(const Document *docs, int num_docs, int doc_id);
char *read_file_text(const char *path);

#endif
