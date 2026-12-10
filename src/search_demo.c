/* Ranking module: score each document for a query by summing
   query-term frequencies, sort by score descending, show top K. */

#include <stdio.h>
#include <string.h>
#include "text_utils.h"

#define MAXWORDS   1024
#define MAXDOCS    100
#define MAXTERMS   10
#define MATCHLEN   (MAXTERMS * (WORDLEN + 2))

typedef struct {
    int    docID;
    double score;
    char   matched[MATCHLEN];
} DocScore;

/* count how often each query term appears in one document;
   counts[] holds per-term frequencies, return value is the score */
int scoreDocument(const char *path, char terms[][WORDLEN], int numTerms, int counts[]) {
    FILE *fp = fopen(path, "r");
    int t;
    for (t = 0; t < numTerms; t++)
        counts[t] = 0;
    if (fp == NULL) {
        printf("Warning: could not open %s.\n", path);
        return 0;
    }

    char line[2048];
    int total = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        char words[MAXWORDS][WORDLEN];
        int numWords = 0;
        int w;

        extractWords(line, words, &numWords, MAXWORDS);
        for (w = 0; w < numWords; w++) {
            for (t = 0; t < numTerms; t++) {
                if (strcmp(words[w], terms[t]) == 0) {
                    counts[t]++;
                    total++;
                    break;
                }
            }
        }
    }
    fclose(fp);
    return total;
}

/* selection sort, descending by score; ties: smaller docID first */
void selectionSort(DocScore a[], int n) {
    int i, j;
    for (i = 0; i < n - 1; i++) {
        int largest = i;
        for (j = i + 1; j < n; j++) {
            if (a[j].score > a[largest].score)
                largest = j;
            else if (a[j].score == a[largest].score && a[j].docID < a[largest].docID)
                largest = j;
        }
        DocScore temp = a[i];
        a[i] = a[largest];
        a[largest] = temp;
    }
}

int main(void) {
    char fileNames[MAXDOCS][128];
    char query[256];
    char terms[MAXTERMS][WORDLEN];
    int numTerms = 0;
    DocScore results[MAXDOCS];
    int counts[MAXTERMS];
    int d, i, t;

    int numDocs = loadDocList(fileNames);
    if (numDocs <= 0) {
        printf("No documents loaded.\n");
        return 1;
    }

    printf("Enter search query: ");
    fgets(query, sizeof(query), stdin);
    extractWords(query, terms, &numTerms, MAXTERMS);

    if (numTerms == 0) {
        printf("Empty query.\n");
        return 0;
    }

    for (d = 0; d < numDocs; d++) {
        results[d].docID = d + 1;
        results[d].score = (double)scoreDocument(fileNames[d], terms, numTerms, counts);
        results[d].matched[0] = '\0';
        for (t = 0; t < numTerms; t++) {
            if (counts[t] > 0) {
                if (results[d].matched[0] != '\0')
                    strcat(results[d].matched, ", ");
                strcat(results[d].matched, terms[t]);
            }
        }
    }

    selectionSort(results, numDocs);

    FILE *out = fopen("search_results.txt", "w");
    if (out == NULL) {
        printf("Error creating file.\n");
        return 1;
    }

    int shown = 0;
    printf("\nTop 5 results:\n");
    for (i = 0; i < numDocs && shown < 5; i++) {
        if (results[i].score > 0.0) {
            printf("Rank %d: %s, score %.1f, matched: %s\n",
                   shown + 1, fileNames[results[i].docID - 1],
                   results[i].score, results[i].matched);
            fprintf(out, "Rank %d: %s, score %.1f, matched: %s\n",
                    shown + 1, fileNames[results[i].docID - 1],
                    results[i].score, results[i].matched);
            shown++;
        }
    }
    if (shown == 0)
        printf("No documents match the query.\n");

    fclose(out);
    printf("Results saved to search_results.txt\n");
    return 0;
}
