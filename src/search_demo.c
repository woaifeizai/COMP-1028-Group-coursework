#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAXWORDS 2000
#define WORDLEN  32
#define MAXDOCS  100
#define MAXTERMS 10

typedef struct {
    int    docID;
    double score;
    char   matched[128];
} DocScore;

void extractWords(char *line, char words[][WORDLEN], int *count) {
    char *p = line;
    while (*p != '\0') {
        char word[WORDLEN];
        int len = 0;

        while (*p != '\0' && isspace((unsigned char)*p))
            p++;
        while (*p != '\0' && !isspace((unsigned char)*p)) {
            if (len < WORDLEN - 1)
                word[len++] = *p;
            p++;
        }
        if (len > 0) {
            word[len] = '\0';
            int k;
            for (k = 0; word[k] != '\0'; k++)
                word[k] = tolower((unsigned char)word[k]);
            while (k > 0 && ispunct((unsigned char)word[k - 1])) {
                k--;
                word[k] = '\0';
            }
            if (k > 0) {
                strcpy(words[*count], word);
                (*count)++;
            }
        }
    }
}

int scoreDocument(const char *path, char terms[][WORDLEN], int numTerms, int counts[]) {
    FILE *fp = fopen(path, "r");
    int t;
    for (t = 0; t < numTerms; t++)
        counts[t] = 0;
    if (fp == NULL)
        return 0;

    char line[256];
    int total = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        char words[MAXWORDS][WORDLEN];
        int numWords = 0;
        int w;

        extractWords(line, words, &numWords);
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
    char fileNames[MAXDOCS][128] = {
        "D:/Desktop/COMP-1028-Group-coursework/docs/doc01.txt",
        "D:/Desktop/COMP-1028-Group-coursework/docs/doc02.txt",
        "D:/Desktop/COMP-1028-Group-coursework/docs/doc03.txt",
        "D:/Desktop/COMP-1028-Group-coursework/docs/doc04.txt",
        "D:/Desktop/COMP-1028-Group-coursework/docs/doc05.txt"
    };
    int numDocs = 5;
    int K = 5;
    char query[256];
    char terms[MAXTERMS][WORDLEN];
    int numTerms = 0;
    DocScore results[MAXDOCS];
    int counts[MAXTERMS];
    int d, i, t;

    printf("Enter search query: ");
    fgets(query, sizeof(query), stdin);
    extractWords(query, terms, &numTerms);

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

    FILE *out = fopen("D:/Desktop/COMP-1028-Group-coursework/search_results.txt", "w");
    if (out == NULL) {
        printf("Error creating file.\n");
        return 1;
    }

    int shown = 0;
    printf("\nTop %d results:\n", K);
    for (i = 0; i < numDocs && shown < K; i++) {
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
