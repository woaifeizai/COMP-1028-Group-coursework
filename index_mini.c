#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "error_handling.h"

#define MAX_TERM_LEN  64

//initiate structures
typedef struct Posting {   //the frequency of this word appears in document 
    int doc_id;
    int freq;
    struct Posting *next;     
} Posting;
typedef struct TermEntry
{
    char term[MAX_TERM_LEN + 1]; /* storage for all term entries */
    Posting *head;
    Posting *tail;             
    struct TermEntry *next;   // next word in the list (changed from array to linked list, no 1000 limit)
} TermEntry;

typedef struct {
    TermEntry *first;   // first word, NULL = empty
    int nterms;
} Index;

/* Add one word occurrence to the index */
int index_add_term(Index *idx, const char *term, int doc_id)
{
    if (idx == NULL || term == NULL || term[0] == '\0' || doc_id < 0)//Validate the input 
        return -1;//-1 invalid argument

    //Look for the word among the entries
    TermEntry *e = idx->first;
    while (e != NULL) {
        if (strcmp(e->term, term) == 0)//found it
            break;
        e = e->next;
    }
    

    if (e == NULL) {// e == NULL means not found 
        //create new (malloc now, no more "-2 full")
        e = malloc(sizeof(TermEntry));
        if (e == NULL)
            return -3;// malloc fail error
        strncpy(e->term, term, MAX_TERM_LEN); //Copy the word in
        e->term[MAX_TERM_LEN] = '\0';
        e->head = NULL;
        e->tail = NULL;//no postings yet
        e->next = idx->first;   // put it at the front of the list
        idx->first = e;
        idx->nterms++;
    }

    // Case 1: the last posting already belongs to this document,appeared again
    if (e->tail != NULL && e->tail->doc_id == doc_id) {
        e->tail->freq++;
        return 0;
    }

    //otherwise create a new posting
    Posting *p = malloc(sizeof(Posting));
    if (p == NULL)
        return -3;// malloc fail error
    p->doc_id = doc_id;
    p->freq = 1;
    p->next = NULL;

    if (e->tail == NULL)//connect
        e->head = p;        
    else
        e->tail->next = p;// Attach the new node at the end of the list
    e->tail = p;
    return 0;
}

/*search, printout, release,  */

const TermEntry *index_lookup(const Index *idx, const char *term)//Finds a word in the index.
{
    if (idx == NULL || term == NULL)
        return NULL;
    for (TermEntry *e = idx->first; e != NULL; e = e->next) {
        if (strcmp(e->term, term) == 0)
            return e;//address of the matching entry
    }
    return NULL;//  not found 
}

void index_print(const Index *idx)//Prints every word followed by its postings
{
    printf("unique terms: %d\n", idx->nterms);
    for (TermEntry *e = idx->first; e != NULL; e = e->next) {
        printf("%-12s", e->term);
        for (Posting *p = e->head; p != NULL; p = p->next)//start at head, follow next, until reach null
            printf(" -> (doc %d, freq %d)", p->doc_id, p->freq);
        printf("\n");
    }
}

void index_free(Index *idx)//Release memory
{
    if (idx == NULL)
        return;
    TermEntry *e = idx->first;
    while (e != NULL) {
        TermEntry *next_e = e->next;   // same idea, save next word first
        Posting *p = e->head;
        while (p != NULL) {
            Posting *next = p->next;   //save the next node before freeing p
            free(p);
            p = next;
        }
        free(e);   // the word itself is malloc'd now, so free it too
        e = next_e;
    }
    free(idx);
}

/*Read words from a file*/
int load_file(Index *idx, const char *path, int doc_id)
{
    if (!is_txt_file(path)) { // only .txt
        print_error("not a .txt file, skipped", path);
        return -1;
    }
    FILE *fp = fopen(path, "r");
    if (fp == NULL)
   {
        print_error("cannot open file (missing or no permission)", path);
        return -1;
    }
    char line[1024];
    char token[MAX_TERM_LEN + 1];
    int len = 0;//number of letters currently in token
    int count = 0;//number of words  added

    while (fgets(line, sizeof(line), fp) != NULL) {//reads the next line
        for (int i = 0;     ; i++) {
            unsigned char c = (unsigned char)line[i];//transfer to safer type
            if (isalpha(c)) 
            {
                if (len < MAX_TERM_LEN)           
                    token[len++] = (char)tolower(c);//lowercase it and append it to the current word
            } 
                
            else {                    //Not a letter
                if (len > 0) {
                    token[len] = '\0';
                        int rc = index_add_term(idx, token, doc_id);
                        if (rc == 0)
                                count++;
                        else if (rc == -3) {  // malloc failed
                            print_error("out of memory while reading", path);
                            fclose(fp);
                            return -2;
                        }
                        len = 0;
                }
                if (c == '\0')//until to the end point
                    break;
            }
        }
    }
    fclose(fp);

    if (count == 0)
        printf("[warning] %s is empty or has no words\n", path);
    return count;
}

/* search from the terminal (before, the words were written in main) */
void search_loop(const Index *idx)
{
    char line[256];
    char word[MAX_TERM_LEN + 1];

    while (1) {
        printf("\nword to search (enter to quit): ");
        if (read_line(line, sizeof(line)) == 0)
            break;
        if (line[0] == '\0')  // enter = quit
            break;
        if (is_blank_query(line)) {  // no letters
            printf("[error] please type a word\n");
            continue;
        }

        // same rule as load_file: letters only, lowercase
        int len = 0, i = 0;
        while (line[i] != '\0' && !isalpha((unsigned char)line[i]))
            i++;
        while (isalpha((unsigned char)line[i])) {
            if (len < MAX_TERM_LEN)
                word[len++] = (char)tolower((unsigned char)line[i]);
            i++;
        }
        word[len] = '\0';

        const TermEntry *e = index_lookup(idx, word);
        if (e == NULL) {
            printf("\"%s\": not found\n", word);
            continue;
        }
        printf("\"%s\":\n", word);
        for (Posting *p = e->head; p != NULL; p = p->next)
            printf("  doc %d: %d time(s)\n", p->doc_id, p->freq);
    }
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("usage: %s file1.txt [file2.txt ...]\n", argv[0]);
        return 1;
    }

    Index *idx = calloc(1, sizeof(Index));
    if (idx == NULL) {
        printf("[error] out of memory\n");
        return 1;
    }

    int next_id = 0;  // id only for files that loaded ok
    for (int i = 1; i < argc; i++) {
        int n = load_file(idx, argv[i], next_id);
        if (n > 0) {
            printf("doc %d (%s): %d words\n", next_id, argv[i], n);
            next_id++;
        }
        if (n == -2)
            break;   // no memory
    }
    if (next_id == 0) {
        print_error("no documents could be loaded", NULL);
        index_free(idx);
        return 1;
    }

    printf("\n");
    index_print(idx);

    search_loop(idx);

    index_free(idx);
    return 0;
}