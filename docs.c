#include "docs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "error_handling.h"

char *read_file_text(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        return NULL;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    long size = ftell(fp);
    if (size < 0) {
        fclose(fp);
        return NULL;
    }
    rewind(fp);
    char *buf = malloc((size_t)size + 1);
    if (buf == NULL) {
        fclose(fp);
        return NULL;
    }
    if (fread(buf, 1, (size_t)size, fp) != (size_t)size) {
        free(buf);
        fclose(fp);
        return NULL;
    }
    buf[size] = '\0';
    fclose(fp);
    return buf;
}
static char *join_path(const char *folder, const char *name) {
    size_t fl = strlen(folder);
    size_t nl = strlen(name);
    char *p = malloc(fl + nl + 2);
    if (p == NULL) {
        return NULL;
    }
    strcpy(p, folder);
    if (fl > 0 && p[fl - 1] != '/' && p[fl - 1] != '\\') {
        p[fl++] = '/';
    }
    strcpy(p + fl, name);
    return p;
}
int load_collection(const char *folder, Document **docs, int *num_docs) {
    if (folder == NULL || docs == NULL || num_docs == NULL) {
        return -1;
    }
    *docs = NULL;
    *num_docs = 0;
    char list_path[4096];
    snprintf(list_path, sizeof(list_path), "%s/docs.txt", folder);
    FILE *fp = fopen(list_path, "r");
    if (fp == NULL) {
        print_error("cannot open document list", list_path);
        print_error("put one .txt file name per line in docs.txt", NULL);
        return -1;
    }
    int count = 0;
    char line[4096];
    while (fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] != '\0' && is_txt_file(line)) {
            count++;
        }
    }
    if (count == 0) {
        fclose(fp);
        print_error("document list is empty", NULL);
        return -1;
    }
    Document *d = calloc((size_t)count, sizeof(Document));
    if (d == NULL) {
        fclose(fp);
        return -1;
    }
    rewind(fp);
    int i = 0;
    while (fgets(line, sizeof(line), fp) != NULL && i < count) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }
        if (!is_txt_file(line)) {
            print_error("skipping non-txt entry in docs.txt", line);
            continue;
        }
        d[i].name = malloc(strlen(line) + 1);
        if (d[i].name == NULL) {
            goto fail;
        }
        strcpy(d[i].name, line);
        d[i].path = join_path(folder, line);
        if (d[i].path == NULL) {
            goto fail;
        }
        i++;
    }
    fclose(fp);
    *docs = d;
    *num_docs = count;
    return 0;

fail:
    fclose(fp);
    int j;
    for (j = 0; j <= i && j < count; j++) {
        free(d[j].name);
        free(d[j].path);
    }
    free(d);
    return -1;
}
void free_documents(Document *docs, int num_docs) {
    int i;
    if (docs == NULL) {
        return;
    }
    for (i = 0; i < num_docs; i++) {
        free(docs[i].name);
        free(docs[i].path);
    }
    free(docs);
}
void view_document(const Document *docs, int num_docs, int doc_id) {
    if (docs == NULL || doc_id < 0 || doc_id >= num_docs) {
        return;
    }
    FILE *fp = fopen(docs[doc_id].path, "r");
    if (fp == NULL) {
        print_error("cannot open document", docs[doc_id].name);
        return;
    }
    printf("---- %s ----\n", docs[doc_id].name);
    char line[1024];
    int lines = 0;
    while (lines < 20 && fgets(line, sizeof(line), fp) != NULL) {
        printf("%s", line);
        lines++;
    }
    if (lines == 0) {
        printf("(empty document)\n");
    }
    fclose(fp);
}
