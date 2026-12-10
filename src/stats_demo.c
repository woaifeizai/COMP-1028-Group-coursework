#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAXWORDS 5000
#define WORDLEN  32
#define MAXDOCS  100

typedef struct {
    char fileName[128];
    int  totalWords;
    int  uniqueTerms;
} DocStats;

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

int countDoc(const char *path, char words[][WORDLEN], int *uniqueTerms) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        printf("Error opening %s.\n", path);
        return -1;
    }

    char line[256];
    int totalWords = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        char docWords[MAXWORDS][WORDLEN];
        int numWords = 0;
        int w;

        extractWords(line, docWords, &numWords);
        for (w = 0; w < numWords; w++) {
            totalWords++;

            int found = 0;
            int u;
            for (u = 0; u < *uniqueTerms; u++) {
                if (strcmp(words[u], docWords[w]) == 0) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                strcpy(words[*uniqueTerms], docWords[w]);
                (*uniqueTerms)++;
            }
        }
    }
    fclose(fp);
    return totalWords;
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
    char words[MAXWORDS][WORDLEN];
    int postings[MAXWORDS];
    DocStats docs[MAXDOCS];
    int uniqueAll = 0;
    int totalAll = 0;
    int d, u;

    for (d = 0; d < numDocs; d++) {
        int before = uniqueAll;
        strcpy(docs[d].fileName, fileNames[d]);
        docs[d].totalWords = countDoc(fileNames[d], words, &uniqueAll);
        docs[d].uniqueTerms = uniqueAll - before;
        if (docs[d].totalWords >= 0)
            totalAll += docs[d].totalWords;
    }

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

        char line[256];
        while (fgets(line, sizeof(line), fp) != NULL) {
            char docWords[MAXWORDS][WORDLEN];
            int numWords = 0;
            int w;

            extractWords(line, docWords, &numWords);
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

    FILE *out = fopen("D:/Desktop/COMP-1028-Group-coursework/report.txt", "w");
    if (out == NULL) {
        printf("Error creating report.\n");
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
        printf("%s: %d words, %d new unique terms\n",
               docs[d].fileName, docs[d].totalWords, docs[d].uniqueTerms);
        fprintf(out, "%s: %d words, %d new unique terms\n",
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
