# COMP1028 Group Coursework

Document Search and Information Retrieval System in C.

## My part

Relevance Ranking (Feature 5) and Statistics and Reporting (Feature 6).

## Files

- `src/search.c` - ranks documents for a query. The score of a document is the sum of the frequencies of the query terms in that document. Results are sorted by score in descending order, ties are broken by docID (smaller first), and the top K results are printed and saved to `search_results.txt`.
- `src/statistics.c` - collection statistics (number of documents, total words, unique terms), per-document statistics, and posting relationships (for each term, the number of documents it appears in). The report is saved to `report.txt`.
- `src/text_utils.c` / `src/text_utils.h` - shared helpers: tokenizing a line into lowercase words and reading the document list.

## Build

    gcc src\search.c src\text_utils.c -o search.exe
    gcc src\statistics.c src\text_utils.c -o statistics.exe

## Run

Put the text documents in `docs\`, list their paths in `doc_list.txt` (one per line), then run:

    search.exe
    statistics.exe
