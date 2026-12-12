#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tokenizer.h"
#include "inverted_index.h"
#include "word_stats.h"

#define QUERY_SIZE 2048

typedef struct {
    InvertedIndex *index;
    WordStats *stats;
    int document_id;
    int success;
} BuildContext;

typedef struct {
    int document_id;
    long score;
} SearchResult;

typedef struct {
    const InvertedIndex *index;
    SearchResult *scores;
} QueryContext;

static void add_document_token(const char *token, void *context)
{
    BuildContext *build;

    build = (BuildContext *)context;
    if (build == NULL || !build->success) {
        return;
    }

    if (!inverted_index_add_token(build->index, build->document_id, token)) {
        build->success = 0;
        return;
    }

    word_stats_add_token(token, build->stats);
    if (build->stats->memory_error) {
        build->success = 0;
    }
}

static int load_document_file(
    InvertedIndex *index,
    WordStats *stats,
    int document_id,
    const char *filename
)
{
    FILE *file;
    long file_size;
    char *text;
    size_t bytes_read;
    BuildContext build;

    file = fopen(filename, "rb");
    if (file == NULL) {
        fprintf(stderr, "Cannot open document: %s\n", filename);
        return 0;
    }

    if (fseek(file, 0L, SEEK_END) != 0) {
        fclose(file);
        return 0;
    }

    file_size = ftell(file);
    if (file_size < 0 || fseek(file, 0L, SEEK_SET) != 0) {
        fclose(file);
        return 0;
    }

    text = (char *)malloc((size_t)file_size + 1);
    if (text == NULL) {
        fclose(file);
        return 0;
    }

    bytes_read = fread(text, 1, (size_t)file_size, file);
    if (bytes_read != (size_t)file_size || ferror(file)) {
        free(text);
        fclose(file);
        return 0;
    }

    text[bytes_read] = '\0';
    fclose(file);

    if (!inverted_index_add_document(index, document_id, filename)) {
        free(text);
        return 0;
    }

    build.index = index;
    build.stats = stats;
    build.document_id = document_id;
    build.success = 1;

    tokenize_text(text, add_document_token, &build);
    free(text);

    return build.success;
}

static int load_manifest(InvertedIndex *index, WordStats *stats)
{
    FILE *manifest;
    char filename[DOCUMENT_NAME_SIZE];
    int document_id;

    manifest = fopen("documents.txt", "r");
    if (manifest == NULL) {
        fprintf(stderr, "Cannot open documents.txt. Add one document path per line.\n");
        return 0;
    }

    document_id = 0;

    while (fgets(filename, sizeof(filename), manifest) != NULL) {
        size_t length;

        if (strchr(filename, '
') == NULL && !feof(manifest)) {
            int ch;
            while ((ch = fgetc(manifest)) != '
' && ch != EOF) {
            }
            fprintf(stderr, "A document path is too long for documents.txt.\n");
            fclose(manifest);
            return 0;
        }

        filename[strcspn(filename, "
\n")] = '\0';
        if (filename[0] == '\0') {
            continue;
        }

        length = strlen(filename);
        if (length >= DOCUMENT_NAME_SIZE) {
            fprintf(stderr, "Document path is too long: %s\n", filename);
            fclose(manifest);
            return 0;
        }

        if (!load_document_file(index, stats, document_id, filename)) {
            fprintf(stderr, "Failed while indexing: %s\n", filename);
            fclose(manifest);
            return 0;
        }

        document_id++;
    }

    if (ferror(manifest)) {
        fclose(manifest);
        return 0;
    }

    fclose(manifest);

    if (document_id == 0) {
        fprintf(stderr, "documents.txt contains no document paths.\n");
        return 0;
    }

    return 1;
}

static void score_query_token(const char *token, void *context)
{
    QueryContext *query;
    IndexEntry *entry;
    Posting *posting;

    query = (QueryContext *)context;
    if (query == NULL) {
        return;
    }

    entry = query->index->head;
    while (entry != NULL && strcmp(entry->term, token) != 0) {
        entry = entry->next;
    }

    if (entry == NULL) {
        return;
    }

    posting = entry->postings;
    while (posting != NULL) {
        if (posting->document_id >= 0 &&
            posting->document_id < query->index->document_count) {
            query->scores[posting->document_id].score +=
                (long)posting->term_frequency;
        }
        posting = posting->next;
    }
}

static int compare_results(const void *left, const void *right)
{
    const SearchResult *a;
    const SearchResult *b;

    a = (const SearchResult *)left;
    b = (const SearchResult *)right;

    if (a->score > b->score) {
        return -1;
    }
    if (a->score < b->score) {
        return 1;
    }
    if (a->document_id < b->document_id) {
        return -1;
    }
    if (a->document_id > b->document_id) {
        return 1;
    }
    return 0;
}

static int search_index(
    const InvertedIndex *index,
    const char *query_text,
    SearchResult *results
)
{
    QueryContext query;
    int i;
    int result_count;

    for (i = 0; i < index->document_count; i++) {
        results[i].document_id = i;
        results[i].score = 0;
    }

    query.index = index;
    query.scores = results;
    tokenize_text(query_text, score_query_token, &query);

    result_count = 0;
    for (i = 0; i < index->document_count; i++) {
        if (results[i].score > 0) {
            results[result_count] = results[i];
            result_count++;
        }
    }

    qsort(results, (size_t)result_count, sizeof(SearchResult), compare_results);
    return result_count;
}

static const char *document_name(
    const InvertedIndex *index,
    int document_id
)
{
    DocumentInfo *document;

    document = index->documents;
    while (document != NULL) {
        if (document->document_id == document_id) {
            return document->name;
        }
        document = document->next;
    }

    return "(unknown document)";
}

static void write_search_report(
    const char *query_text,
    const SearchResult *results,
    int result_count,
    int limit,
    const InvertedIndex *index
)
{
    FILE *report;
    int i;
    int count;

    report = fopen("search_report.txt", "w");
    if (report == NULL) {
        printf("Could not write search_report.txt.\n");
        return;
    }

    fprintf(report, "Query: %s\n", query_text);
    fprintf(report, "Score formula: sum document term frequency for each query-token occurrence.\n");
    fprintf(report, "Rank	Score	Document\n");

    count = result_count < limit ? result_count : limit;
    for (i = 0; i < count; i++) {
        fprintf(report, "%d	%ld	%s\n",
                i + 1,
                results[i].score,
                document_name(index, results[i].document_id));
    }

    fclose(report);
}

static void run_search(const InvertedIndex *index)
{
    char query_text[QUERY_SIZE];
    char input[64];
    char *end;
    long top_k;
    int result_count;
    int display_count;
    int i;
    SearchResult *results;

    printf("Enter query: ");
    if (fgets(query_text, sizeof(query_text), stdin) == NULL) {
        return;
    }

    query_text[strcspn(query_text, "
\n")] = '\0';
    if (query_text[0] == '\0') {
        printf("Query cannot be empty.\n");
        return;
    }

    results = (SearchResult *)malloc(
        sizeof(SearchResult) * (size_t)index->document_count
    );
    if (results == NULL) {
        printf("Not enough memory for search results.\n");
        return;
    }

    result_count = search_index(index, query_text, results);
    if (result_count == 0) {
        printf("No matching documents.\n");
        write_search_report(query_text, results, 0, 0, index);
        free(results);
        return;
    }

    printf("How many results (Top K)? ");
    if (fgets(input, sizeof(input), stdin) == NULL) {
        free(results);
        return;
    }

    top_k = strtol(input, &end, 10);
    if (end == input || top_k <= 0) {
        printf("Top K must be a positive number.\n");
        free(results);
        return;
    }

    display_count = result_count;
    if (top_k < display_count) {
        display_count = (int)top_k;
    }

    printf("
Rank  Score  Document
");
    for (i = 0; i < display_count; i++) {
        printf("%-5d %-6ld %s\n",
               i + 1,
               results[i].score,
               document_name(index, results[i].document_id));
    }

    write_search_report(query_text, results, result_count, display_count, index);
    printf("
Saved results to search_report.txt.
");
    free(results);
}

static int read_menu_choice(void)
{
    char input[64];
    char *end;
    long choice;

    if (fgets(input, sizeof(input), stdin) == NULL) {
        return -1;
    }

    choice = strtol(input, &end, 10);
    if (end == input) {
        return -1;
    }

    while (*end == ' ' || *end == '	' || *end == '
' || *end == '
') {
        end++;
    }

    if (*end != '\0' || choice < 0 || choice > 2) {
        return -1;
    }

    return (int)choice;
}

int main(void)
{
    InvertedIndex index;
    WordStats stats;
    int choice;

    inverted_index_init(&index);
    word_stats_init(&stats);

    if (!load_manifest(&index, &stats)) {
        inverted_index_free(&index);
        word_stats_free(&stats);
        return 1;
    }

    printf("Indexed %d documents.\n", index.document_count);

    for (;;) {
        printf("
Document Search
");
        printf("1. Search documents\n");
        printf("2. Show corpus statistics\n");
        printf("0. Exit\n");
        printf("Choice: ");

        choice = read_menu_choice();
        if (choice == 0) {
            break;
        }
        if (choice == 1) {
            run_search(&index);
        } else if (choice == 2) {
            printf("Documents: %d\n", index.document_count);
            printf("Total words: %lu\n", (unsigned long)stats.total_words);
            printf("Unique words: %lu\n", (unsigned long)stats.unique_count);
        } else {
            printf("Please enter 0, 1, or 2.\n");
        }
    }

    inverted_index_free(&index);
    word_stats_free(&stats);
    return 0;
}
