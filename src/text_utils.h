/* shared helpers for the search and statistics modules */

#define WORDLEN 32

/* split line into lowercase words (letters only) */
void extractWords(char *line, char words[][WORDLEN], int *count, int maxWords);

/* read doc_list.txt into fileNames, returns number of docs read */
int loadDocList(char fileNames[][128]);
