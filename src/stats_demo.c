/* Statistics module: read a document, count its lines and words,
   and write the numbers into report.txt. */

#include <stdio.h>
#include <ctype.h>

int main(void) {
    FILE *fp = fopen("docs/doc01.txt", "r");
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
            /* skip the spaces */
            while (line[i] != '\0' && isspace((unsigned char)line[i]))
                i++;
            /* a new word starts here */
            if (line[i] != '\0')
                totalWords++;
            /* skip the whole word */
            while (line[i] != '\0' && !isspace((unsigned char)line[i]))
                i++;
        }
    }
    fclose(fp);

    printf("Total lines: %d\n", totalLines);
    printf("Total words: %d\n", totalWords);

    /* save the numbers into report.txt */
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
