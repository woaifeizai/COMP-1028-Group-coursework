/* Relevance Ranking (功能 5)：
   把 (docID, score) 按分数降序排序，输出 Top K。
   写法依据：Lab 11 Q1 的 selectionSort（课件原题：数组传给
   selectionSort，排完打印）。只在课件算法上改了两处，见注释。 */

#include <stdio.h>

typedef struct {
    int    docID;
    double score;
} DocScore;

void selectionSort(DocScore a[], int n) {
    int i, j;
    for (i = 0; i < n - 1; i++) {
        int largest = i;   /* 改动 1：课件找 smallest 升序，这里找 largest 降序 */
        for (j = i + 1; j < n; j++) {
            if (a[j].score > a[largest].score)
                largest = j;
            /* 改动 2：分数相同时 docID 小的在前（任务书 ties 要求） */
            else if (a[j].score == a[largest].score && a[j].docID < a[largest].docID)
                largest = j;
        }
        DocScore temp = a[i];
        a[i] = a[largest];
        a[largest] = temp;
    }
}

int main(void) {
    DocScore results[6] = {
        {24, 12.50}, {71, 9.00}, {13, 6.50},
        {45, 9.00},  {8, 12.50}, {3, 2.00}
    };
    int n = 6;
    int K = 5;
    int i;

    printf("Before sorting:\n");
    for (i = 0; i < n; i++)
        printf("doc %d : %.2f\n", results[i].docID, results[i].score);

    selectionSort(results, n);

    printf("\nTop %d results:\n", K);
    for (i = 0; i < K && i < n; i++)
        printf("Rank %d: doc %d, score %.2f\n",
               i + 1, results[i].docID, results[i].score);

    return 0;
}
