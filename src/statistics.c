#include <stdio.h>
#include <string.h>
#include "text_utils.h"

#define MAXWORDS   10000
#define MAXDOCS    100

typedef struct {
    char fileName[128];
    int  totalWords;
    int  uniqueTerms;
} DocStats;

// count one document; docUnique gets this document's own unique count,
// newTerms are merged into the collection-wide list
int countDoc(const char *path, char words[][WORDLEN], int *uniqueTerms, int *docUnique) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        printf("Can't open %s\n", path);
        return -1;
    }

    char line[2048];
    char docList[MAXWORDS][WORDLEN];
    int totalWords = 0;
    int localUnique = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        char docWords[MAXWORDS][WORDLEN];
        int numWords = 0;
        int w;

        getWords(line, docWords, &numWords, MAXWORDS);
        for (w = 0; w < numWords; w++) {
            totalWords++;

            int found = 0;
            int u;
            for (u = 0; u < localUnique; u++) {
                if (strcmp(docList[u], docWords[w]) == 0) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                strcpy(docList[localUnique], docWords[w]);
                localUnique++;
            }

            found = 0;
            for (u = 0; u < *uniqueTerms; u++) {
                if (strcmp(words[u], docWords[w]) == 0) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                if (*uniqueTerms < MAXWORDS) {
                    strcpy(words[*uniqueTerms], docWords[w]);
                    (*uniqueTerms)++;
                } else {
                    printf("Too many unique terms\n");
                }
            }
        }
    }
    fclose(fp);
    *docUnique = localUnique;
    return totalWords;
}

int main(void) {
    char fileNames[MAXDOCS][128];
    char words[MAXWORDS][WORDLEN];
    int postings[MAXWORDS];
    DocStats docs[MAXDOCS];
    int uniqueAll = 0;
    int totalAll = 0;
    int d, u;

    int numDocs = readDocList(fileNames);
    if (numDocs <= 0) {
        printf("No documents loaded.\n");
        return 1;
    }

    for (d = 0; d < numDocs; d++) {
        int docUnique = 0;
        strcpy(docs[d].fileName, fileNames[d]);
        docs[d].totalWords = countDoc(fileNames[d], words, &uniqueAll, &docUnique);
        docs[d].uniqueTerms = docUnique;
        if (docs[d].totalWords >= 0)
            totalAll += docs[d].totalWords;
    }

    // how many documents each term appears in
    for (u = 0; u < uniqueAll; u++)
        postings[u] = 0;

    for (d = 0; d < numDocs; d++) {
        FILE *fp = fopen(fileNames[d], "r");
        int seen[MAXWORDS];
        int u2;
        for (u2 = 0; u2 < uniqueAll; u2++)
            seen[u2] = 0;
        if (fp == NULL)
            continue;

        char line[2048];
        while (fgets(line, sizeof(line), fp) != NULL) {
            char docWords[MAXWORDS][WORDLEN];
            int numWords = 0;
            int w;

            getWords(line, docWords, &numWords, MAXWORDS);
            for (w = 0; w < numWords; w++) {
                for (u2 = 0; u2 < uniqueAll; u2++) {
                    if (seen[u2] == 0 && strcmp(words[u2], docWords[w]) == 0) {
                        seen[u2] = 1;
                        postings[u2]++;
                        break;
                    }
                }
            }
        }
        fclose(fp);
    }

    int totalPostings = 0;
    for (u = 0; u < uniqueAll; u++)
        totalPostings += postings[u];

    FILE *out = fopen("report.txt", "w");
    if (out == NULL) {
        printf("Can't create report.txt\n");
        return 1;
    }

    printf("Collection statistics:\n");
    printf("Documents: %d\n", numDocs);
    printf("Total words: %d\n", totalAll);
    printf("Unique terms: %d\n", uniqueAll);

    fprintf(out, "Collection statistics:\n");
    fprintf(out, "Documents: %d\n", numDocs);
    fprintf(out, "Total words: %d\n", totalAll);
    fprintf(out, "Unique terms: %d\n", uniqueAll);
    fprintf(out, "\nPer-document statistics:\n");

    for (d = 0; d < numDocs; d++) {
        printf("%s: %d words, %d unique terms\n",
               docs[d].fileName, docs[d].totalWords, docs[d].uniqueTerms);
        fprintf(out, "%s: %d words, %d unique terms\n",
                docs[d].fileName, docs[d].totalWords, docs[d].uniqueTerms);
    }

    printf("\nIndex statistics:\n");
    printf("Unique terms: %d\n", uniqueAll);
    printf("Total postings: %d\n", totalPostings);

    fprintf(out, "\nIndex statistics:\n");
    fprintf(out, "Unique terms: %d\n", uniqueAll);
    fprintf(out, "Total postings: %d\n", totalPostings);
    fprintf(out, "Posting relationships:\n");

    for (u = 0; u < uniqueAll; u++) {
        printf("%s: %d document(s)\n", words[u], postings[u]);
        fprintf(out, "%s: %d document(s)\n", words[u], postings[u]);
    }
    fclose(out);
    printf("Report saved.\n");
    return 0;
}
