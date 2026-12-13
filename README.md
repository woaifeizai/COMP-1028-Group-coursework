# COMP1028 Document Search and Information Retrieval System

Group coursework for COMP1028: Programming and Algorithms.

A document search engine written in standard C. It loads `.txt` documents, builds a hash-table inverted index, and supports multi-term, phrase and boolean (`AND` / `OR`) queries, term-frequency or TF-IDF ranking, statistics, index persistence and benchmarking.

## Build

```
gcc -std=c99 -Wall -Wextra *.c -o search.exe -lm
```

## Run

```
search.exe
```

## Document collection

Place a folder that contains a `docs.txt` file with one `.txt` file name per line. In the menu choose `1. Load Collection` and enter that folder name.

Example corpus: BBC Sport news articles, documented in Greene and Cunningham, "Practical Solutions to the Problem of Diagonal Dominance in Kernel Document Clustering", ICML 2006.

## Modules

- `index.c` - hash-table inverted index
- `tokenizer.c` - tokenization and query parsing
- `ranking.c` - scoring, sorting and result display
- `persist.c` - save and load the index as a binary file
- `search.c` - linear-scan baseline and phrase search
- `stats.c` - collection and index statistics
- `docs.c` - document collection loading and viewing
- `menu.c` - menu-driven interface
- `report.c` - CSV report output
- `error_handling.c` - safe input and error reporting
