/* Statistics and Reporting (功能 6)：
   读一个文档，数行数和词数，结果写入 report.txt。
   写法依据：Lecture 9 的 fopen 检查、fgets 循环、fprintf、fclose；
   Lecture 7 ctype.h 的 isspace 判断空白。 */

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
            while (line[i] != '\0' && isspace((unsigned char)line[i]))
                i++;              /* 跳过空白 */
            if (line[i] != '\0')
                totalWords++;     /* 遇到非空白，就是一个新词 */
            while (line[i] != '\0' && !isspace((unsigned char)line[i]))
                i++;              /* 跳过一个完整的词 */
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
