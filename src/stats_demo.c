#include <stdio.h>
#include <ctype.h>

int main(void) {
    FILE *fp = fopen("D:/Desktop/COMP-1028-Group-coursework/docs/doc01.txt", "r");
    if (fp == NULL) {
        printf("Error opening file.\n");
        return 1;
    }

    char line[256];
    int totalWords = 0;
    int totalLines = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        int i = 0;
        totalLines++;
        while (line[i] != '\0') {
            while (line[i] != '\0' && isspace((unsigned char)line[i]))
                i++;
            if (line[i] != '\0')
                totalWords++;
            while (line[i] != '\0' && !isspace((unsigned char)line[i]))
                i++;
        }
    }
    fclose(fp);

    printf("Total lines: %d\n", totalLines);
    printf("Total words: %d\n", totalWords);

    FILE *out = fopen("report.txt", "w");
    if (out == NULL) {
        printf("Error creating report.\n");
        return 1;
    }
    fprintf(out, "Document: doc01.txt\n");
    fprintf(out, "Total lines: %d\n", totalLines);
    fprintf(out, "Total words: %d\n", totalWords);
    fclose(out);
    printf("Report saved to report.txt\n");

    return 0;
}
