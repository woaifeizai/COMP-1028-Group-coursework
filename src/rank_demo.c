#include <stdio.h>

typedef struct {
    int    docID;
    double score;
} DocScore;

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
