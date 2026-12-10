#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "text_utils.h"

void getWords(char *line, char words[][WORDLEN], int *count, int maxWords) {
    char *p = line;
    while (*p != '\0' && *count < maxWords) {
        char word[WORDLEN];
        int len = 0;

        // skip anything that is not a letter
        while (*p != '\0' && !isalpha((unsigned char)*p))
            p++;
        while (*p != '\0' && isalpha((unsigned char)*p)) {
            if (len < WORDLEN - 1)
                word[len++] = tolower((unsigned char)*p);
            p++;
        }
        if (len > 0) {
            word[len] = '\0';
            strcpy(words[*count], word);
            (*count)++;
        }
    }
}

int readDocList(char fileNames[][128]) {
    FILE *fp = fopen("doc_list.txt", "r");
    char line[256];
    int numDocs = 0;

    if (fp == NULL) {
        printf("Can't open doc_list.txt\n");
        return -1;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        int len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[len - 1] = '\0';
            len--;
        }
        if (len > 0) {
            strcpy(fileNames[numDocs], line);
            numDocs++;
        }
    }
    fclose(fp);
    return numDocs;
}
