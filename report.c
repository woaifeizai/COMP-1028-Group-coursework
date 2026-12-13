#include "report.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int save_report(const char *path, const char *query, const SearchResult *results, int count, const Document *docs) {
    if (count <= 0) {
        return -1;
    }
    FILE *fp = fopen(path, "a"); //append so repeated searches are kept
    if (fp == NULL) {
        return -1;
    }
    fseek(fp, 0, SEEK_END);
    long pos = ftell(fp);
    if (pos == 0) {
        fprintf(fp, "query,rank,doc_id,file,score,matched_count\n");
    }
    int i;
    for (i = 0; i < count; i++) {
        const SearchResult *r = &results[i];
        const char *name = (docs != NULL && r->doc_id >= 0) ? (docs[r->doc_id].name ? docs[r->doc_id].name : "?") : "?";
        fputc('"', fp);
        const char *c;
        for (c = query; *c != '\0'; c++) {
            if (*c == '"') {
                fputc('"', fp); //csv rule: a quote inside a quoted field is written twice
            }
            fputc(*c, fp);
        }
        fprintf(fp, "\",%d,%d,%s,%.2f,%d\n", i + 1, r->doc_id, name, r->score, r->matched_count);
    }
    fclose(fp);
    return 0;
}
