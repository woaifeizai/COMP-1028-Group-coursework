#include "menu.h"
#include "index.h"
#include "ranking.h"
#include "persist.h"
#include "tokenizer.h"
#include "docs.h"
#include "stats.h"
#include "report.h"
#include "search.h"
#include "error_handling.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

static Index g_index;
static Document *docs = NULL;
static int num_docs = 0;
static int collection_loaded = 0;
static int index_built = 0;
static SearchResult *last_results = NULL;
static int last_count = 0;
static ScoreMode score_mode = SCORE_BASIC_TF;
static char last_query[1024] = "";

static double elapsed_ms(clock_t start) {
    return (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
}
static int starts_with_word(const char *s, const char *word) {
    size_t i;
    for (i = 0; word[i] != '\0'; i++) {
        if (tolower((unsigned char)s[i]) != (unsigned char)word[i]) {
            return 0;
        }
    }
    return s[i] == ' ' || s[i] == '\0'; //the operator must end here: "anderson" is not "and"
}
static void parse_query(const char *src, char *dst, int *is_phrase, int *is_and, int *is_or) {
    *is_phrase = 0;
    *is_and = 0;
    *is_or = 0;
    size_t start = 0;
    while (src[start] == ' ' || src[start] == '\t') {
        start++;
    }
    size_t len = strlen(src);
    while (len > start && (src[len - 1] == ' ' || src[len - 1] == '\t')) {
        len--;
    }
    if (len - start >= 2 && src[start] == '"' && src[len - 1] == '"') {
        *is_phrase = 1;
        size_t inner = len - start - 2;
        memcpy(dst, src + start + 1, inner);
        dst[inner] = '\0';
        return;
    }
    size_t i = start;
    int di = 0;
    while (i < len) {
        if (starts_with_word(src + i, " and")) {
            *is_and = 1;
            i += 4;
        } else if (starts_with_word(src + i, " or")) {
            *is_or = 1;
            i += 3;
        } else {
            dst[di++] = src[i++];
        }
    }
    dst[di] = '\0';
    if (*is_and && *is_or) {
        printf("Warning: mixed AND/OR is treated as AND.\n");
    }
}
int run_menu(void) {
    int choice;
    for (;;) {
        printf("\nDocument Search System\n");
        printf("Scoring mode: %s\n", score_mode == SCORE_BASIC_TF ? "BASIC term frequency" : "TF-IDF");
        printf("1. Load Collection\n");
        printf("2. Build Index\n");
        printf("3. Show Statistics\n");
        printf("4. Search\n");
        printf("5. View Document\n");
        printf("6. Save Results/Report\n");
        printf("7. Save Index\n");
        printf("8. Load Index\n");
        printf("9. Toggle Scoring Mode\n");
        printf("10. Benchmark (index vs linear)\n");
        printf("0. Exit\n");

        int ok = read_int("Choose an option: ", 0, 10, &choice);
        if (ok == 0) {
            printf("\nGoodbye.\n");
            break;
        }
        if (choice == 0) {
            printf("Goodbye.\n");
            break;
        }
        switch (choice) {
        case 1: {
            char folder[512];
            printf("Enter collection folder: ");
            fflush(stdout);
            if (!read_line(folder, sizeof(folder))) {
                break;
            }
            if (folder[0] == '\0') {
                printf("Folder name cannot be empty.\n");
                break;
            }
            Document *new_docs = NULL;
            int new_count = 0;
            if (load_collection(folder, &new_docs, &new_count) != 0) {
                printf("Failed to load collection.\n");
            } else {
                if (docs != NULL) {
                    free_documents(docs, num_docs);
                }
                if (index_built) {
                    free_index(&g_index);
                    index_built = 0;
                }
                docs = new_docs;
                num_docs = new_count;
                collection_loaded = 1;
                if (last_results != NULL) {
                    free_results(last_results);
                    last_results = NULL;
                    last_count = 0;
                }
                last_query[0] = '\0';
                printf("Loaded %d documents.\n", num_docs);
            }
            break;
        }
        case 2:
            if (!collection_loaded) {
                printf("Load the collection first.\n");
                break;
            }
            if (index_built) {
                free_index(&g_index);
                index_built = 0;
            }
            {
                clock_t t0 = clock();
                if (build_index(docs, num_docs, &g_index) != 0) {
                    printf("Failed to build index.\n");
                } else {
                    index_built = 1;
                    printf("Index built in %.2f ms.\n", elapsed_ms(t0));
                }
            }
            break;
        case 3:
            if (!index_built) {
                printf("Build or load the index first.\n");
                break;
            }
            show_statistics(&g_index, docs, num_docs);
            break;
        case 4: {
            if (!index_built) {
                printf("Build or load the index first.\n");
                break;
            }
            char line[1024];
            printf("Enter query (quotes = phrase, AND/OR = boolean): ");
            fflush(stdout);
            if (!read_line(line, sizeof(line))) {
                break;
            }
            int is_phrase = 0;
            int is_and = 0;
            int is_or = 0;
            char cleaned[1024];
            parse_query(line, cleaned, &is_phrase, &is_and, &is_or);
            char *terms[MAX_QUERY_TERMS];
            int nt = tokenize_query(cleaned, terms, MAX_QUERY_TERMS);
            if (nt < 0) {
                printf("Query too long (out of memory).\n");
                break;
            }
            if (nt == 0) {
                printf("Empty query.\n");
                break;
            }
            if (is_phrase && nt < 2) {
                printf("Phrase search needs at least two words.\n");
                free_query_terms(terms, nt);
                break;
            }
            int k = 5;
            printf("How many top results (default 5)? ");
            fflush(stdout);
            char kbuf[32];
            if (!read_line(kbuf, sizeof(kbuf))) {
                free_query_terms(terms, nt);
                break;
            }
            if (kbuf[0] != '\0') {
                char *end = NULL;
                long kv = strtol(kbuf, &end, 10);
                if (end == kbuf || *end != '\0' || kv <= 0) {
                    k = 5;
                } else {
                    k = (int)kv;
                }
            }
            if (last_results != NULL) {
                free_results(last_results);
                last_results = NULL;
            }
            strcpy(last_query, line);
            clock_t t0 = clock();
            if (is_phrase) {
                last_count = phrase_search(&g_index, docs, num_docs, terms, nt, &last_results);
            } else {
                last_count = rank_documents(&g_index, terms, nt, num_docs, score_mode, &last_results);
            }
            if (last_count < 0) {
                printf("Search failed (out of memory).\n");
                last_results = NULL;
                last_count = 0;
                free_query_terms(terms, nt);
                break;
            }
            if (is_and) {
                int u = 0;
                int ti, tj;
                for (ti = 0; ti < nt; ti++) {
                    int dup = 0;
                    for (tj = 0; tj < ti; tj++) {
                        if (strcmp(terms[ti], terms[tj]) == 0) {
                            dup = 1;
                            break;
                        }
                    }
                    if (!dup) {
                        u++;
                    }
                }
                int kept = 0;
                for (ti = 0; ti < last_count; ti++) {
                    if (last_results[ti].matched_count >= u) {
                        last_results[kept++] = last_results[ti];
                    }
                }
                last_count = kept;
            }
            double ms = elapsed_ms(t0);
            display_top_k(last_results, last_count, k, terms, nt, docs);
            printf("Search time: %.3f ms.\n", ms);
            free_query_terms(terms, nt);
            break;
        }
        case 5: {
            if (!collection_loaded) {
                printf("Load the collection first.\n");
                break;
            }
            int id = -1;
            if (read_int("Enter document id (-1 to go back): ", -1, num_docs - 1, &id) == 0) {
                break;
            }
            if (id == -1) {
                break;
            }
            view_document(docs, num_docs, id);
            break;
        }
        case 6:
            if (last_results == NULL || last_count <= 0) {
                printf("Run a search first.\n");
                break;
            }
            if (save_report("report.csv", last_query, last_results, last_count, docs) != 0) {
                printf("Failed to save report.\n");
            } else {
                printf("Report appended to report.csv\n");
            }
            break;
        case 7: {
            if (!index_built) {
                printf("Build or load the index first.\n");
                break;
            }
            char path[512];
            printf("Enter index file (default index.bin): ");
            fflush(stdout);
            if (!read_line(path, sizeof(path))) {
                break;
            }
            if (path[0] == '\0') {
                strcpy(path, "index.bin");
            }
            if (save_index(path, &g_index, docs, num_docs) != 0) {
                printf("Failed to save index.\n");
            }
            break;
        }
        case 8: {
            char path[512];
            printf("Enter index file (default index.bin): ");
            fflush(stdout);
            if (!read_line(path, sizeof(path))) {
                break;
            }
            if (path[0] == '\0') {
                strcpy(path, "index.bin");
            }
            Document *new_docs = NULL;
            int new_count = 0;
            Index new_index;
            clock_t t0 = clock();
            if (load_index(path, &new_index, &new_docs, &new_count) != 0) {
                printf("Failed to load index.\n");
                break;
            }
            double ms = elapsed_ms(t0);
            if (docs != NULL) {
                free_documents(docs, num_docs);
            }
            if (index_built) {
                free_index(&g_index);
            }
            docs = new_docs;
            num_docs = new_count;
            g_index = new_index;
            collection_loaded = 1;
            index_built = 1;
            if (last_results != NULL) {
                free_results(last_results);
                last_results = NULL;
                last_count = 0;
            }
            last_query[0] = '\0';
            printf("Loaded index from %s (%d documents) in %.2f ms.\n", path, num_docs, ms);
            break;
        }
        case 9:
            if (score_mode == SCORE_BASIC_TF) {
                score_mode = SCORE_TFIDF;
                printf("Scoring mode: TF-IDF.\n");
            } else {
                score_mode = SCORE_BASIC_TF;
                printf("Scoring mode: BASIC term frequency.\n");
            }
            break;
        case 10: {
            if (!index_built || !collection_loaded) {
                printf("Load the collection and build the index first.\n");
                break;
            }
            char line[1024];
            printf("Enter query: ");
            fflush(stdout);
            if (!read_line(line, sizeof(line))) {
                break;
            }
            char *terms[MAX_QUERY_TERMS];
            int nt = tokenize_query(line, terms, MAX_QUERY_TERMS);
            if (nt < 0) {
                printf("Query too long (out of memory).\n");
                break;
            }
            if (nt == 0) {
                printf("Empty query.\n");
                break;
            }
            SearchResult *idx_results = NULL;
            SearchResult *lin_results = NULL;
            clock_t t0 = clock();
            int n_idx = rank_documents(&g_index, terms, nt, num_docs, SCORE_BASIC_TF, &idx_results);
            double ms_idx = elapsed_ms(t0);
            t0 = clock();
            int n_lin = linear_search(docs, num_docs, terms, nt, &lin_results);
            double ms_lin = elapsed_ms(t0);
            printf("Index search: %d matches, %.3f ms.\n", n_idx, ms_idx);
            printf("Linear scan:  %d matches, %.3f ms.\n", n_lin, ms_lin);
            int same = (n_idx >= 0 && n_lin >= 0 && n_idx == n_lin);
            if (same) {
                int i;
                for (i = 0; i < n_idx; i++) {
                    if (idx_results[i].doc_id != lin_results[i].doc_id || idx_results[i].score != lin_results[i].score) {
                        same = 0;
                        break;
                    }
                }
            }
            printf(same ? "Results match.\n" : "Results differ.\n");
            free_results(idx_results);
            free_results(lin_results);
            free_query_terms(terms, nt);
            break;
        }
        default:
            printf("Invalid choice.\n");
            break;
        }
    }
    if (last_results != NULL) {
        free_results(last_results);
    }
    if (index_built) {
        free_index(&g_index);
    }
    if (docs != NULL) {
        free_documents(docs, num_docs);
    }
    return 0;
}
